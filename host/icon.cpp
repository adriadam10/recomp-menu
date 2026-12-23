#include "icon.h"

#include <cmath>

namespace rmenu {
namespace {

SDL_Surface *Load(const Png &png) {
    SDL_Surface *s = png.data ? SDL_LoadPNG_IO(SDL_IOFromConstMem(png.data, png.size), true) : nullptr;
    if (!s) SDL_Log("menu: the app's icon: %s", png.data ? SDL_GetError() : "there is none");
    return s;
}

}  // namespace

bool SetWindowIcon(SDL_Window *window, const Png &png) {
    SDL_Surface *s = Load(png);
    const bool ok = s && SDL_SetWindowIcon(window, s);
    SDL_DestroySurface(s);
    return ok;
}

Icon::Icon(SDL_Renderer *renderer, const Png &png) : renderer_(renderer), full_(Load(png)) {}

Icon::~Icon() {
    SDL_DestroyTexture(texture_);
    SDL_DestroySurface(full_);
}

void Icon::Draw(kit::Ui &ui, float x, float y, float size) {
    const int pixels = static_cast<int>(std::lround(size * ui.Scale()));
    if (!full_ || pixels <= 0) return;
    if (pixels != pixels_) {
        // by halves first: one step from a big picture to a small one skips most of its pixels
        SDL_Surface *s = SDL_DuplicateSurface(full_);
        while (s && s->w != pixels) {
            const int to = s->w >= 2 * pixels ? s->w / 2 : pixels;
            SDL_Surface *next = SDL_ScaleSurface(s, to, to, SDL_SCALEMODE_LINEAR);
            SDL_DestroySurface(s);
            s = next;
        }
        SDL_DestroyTexture(texture_);
        texture_ = s ? SDL_CreateTextureFromSurface(renderer_, s) : nullptr;
        SDL_DestroySurface(s);
        pixels_ = pixels;
    }
    if (!texture_) return;
    const ImVec2 p = ui.P(x, y), at(std::round(p.x), std::round(p.y));
    const float side = static_cast<float>(pixels);
    ui.DrawList()->AddImage(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture_)), at, ImVec2(at.x + side, at.y + side));
}

}  // namespace rmenu
