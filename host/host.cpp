#include "host.h"

#include <cmath>

#include "imgui_impl_sdlrenderer3.h"

namespace rmenu {
namespace {

// ImGui keeps one current context: the caller's, if it has one, comes back after each use of ours
struct Current {
    explicit Current(ImGuiContext *c) : before(ImGui::GetCurrentContext()) { ImGui::SetCurrentContext(c); }
    ~Current() { ImGui::SetCurrentContext(before); }
    ImGuiContext *before;
};

}  // namespace

Host::Host(SDL_Window *window, SDL_Renderer *renderer, const kit::Theme &theme) : window_(window), renderer_(renderer) {
    ImGuiContext *before = ImGui::GetCurrentContext();
    context_ = ImGui::CreateContext();
    ImGui::SetCurrentContext(context_);
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().LogFilename = nullptr;
    ImGui_ImplSDLRenderer3_Init(renderer);
    ui_.theme = theme;
    ImGui::SetCurrentContext(before);
}

Host::~Host() {
    ImGuiContext *before = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(context_);
    ImGui_ImplSDLRenderer3_Shutdown();
    kit::FreeFonts(fonts_);
    ImGui::DestroyContext(context_);
    ImGui::SetCurrentContext(before == context_ ? nullptr : before);
}

void Host::Event(const SDL_Event &e) {
    if (e.type == SDL_EVENT_GAMEPAD_ADDED || e.type == SDL_EVENT_GAMEPAD_REMOVED) input_.Pads();
    float x = 0, y = 0;
    const float density = SDL_GetWindowPixelDensity(window_);
    if (e.type == SDL_EVENT_MOUSE_MOTION) x = e.motion.x * density, y = e.motion.y * density;
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) x = e.button.x * density, y = e.button.y * density;
    if (e.type >= SDL_EVENT_FINGER_DOWN && e.type <= SDL_EVENT_FINGER_CANCELED) {
        int w = 0, h = 0;
        SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
        x = e.tfinger.x * static_cast<float>(w), y = e.tfinger.y * static_cast<float>(h);
    }
    input_.Event(e, x, y);
}

// The text baked at this scale. The bakes a smaller atlas needs are drawn enlarged where the renderer takes no bigger texture.
bool Host::Fonts(float scale) {
    const Sint64 limit = SDL_GetNumberProperty(SDL_GetRendererProperties(renderer_), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 8192);
    ImGuiIO &io = ImGui::GetIO();
    for (float most = 1.5f; most > 0.3f; most /= 1.5f) {
        io.Fonts->Clear();
        kit::FreeFonts(fonts_);
        kit::FontSpec spec;
        spec.scale = scale, spec.max_bake_scale = most, spec.atlas = io.Fonts;
        fonts_ = kit::BuildFonts(spec);
        if (!fonts_ || !io.Fonts->Build() || io.Fonts->TexWidth > limit || io.Fonts->TexHeight > limit) continue;
        ImGui_ImplSDLRenderer3_DestroyFontsTexture();
        if (!ImGui_ImplSDLRenderer3_CreateFontsTexture()) continue;
        ui_.SetFonts(fonts_);
        font_scale_ = scale;
        return true;
    }
    SDL_Log("menu: the text cannot be drawn: %s", SDL_GetError());
    return false;
}

void Host::Frame(const std::function<void(kit::Ui &)> &draw) {
    int w = 0, h = 0;
    if (!SDL_GetCurrentRenderOutputSize(renderer_, &w, &h) || w <= 0 || h <= 0) return;
    const Current current(context_);
    // a window being dragged to another size keeps its text, stretched, until the size has held for a moment
    const float scale = kit::FitStage(static_cast<float>(w), static_cast<float>(h), ui_.theme.m).scale;
    const uint64_t now = SDL_GetTicks();
    if (scale != want_scale_) want_scale_ = scale, want_since_ = now;
    if ((font_scale_ == 0 || (std::fabs(scale - font_scale_) > 0.005f * font_scale_ && now - want_since_ >= 200)) && !Fonts(scale)) return;

    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(w), static_cast<float>(h));
    io.DeltaTime = 1 / 60.0f;  // (nothing of ImGui's own moves: the kit has its clock)
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui::NewFrame();
    ui_.SetPadFamily(input_.Family(), input_.Layout());
    ui_.BeginFrame(ImGui::GetBackgroundDrawList(), static_cast<float>(w), static_cast<float>(h), input_.Take(ui_.KeyboardOpen()));
    draw(ui_);
    ui_.EndFrame();
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
}

}  // namespace rmenu
