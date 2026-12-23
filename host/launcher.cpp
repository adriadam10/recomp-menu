#include "launcher.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <optional>

#include "../menu/settings_page.h"
#include "browse.h"
#include "host.h"
#include "setup.h"

namespace rmenu {
namespace {

struct Step {
    long frame;
    std::string what;
};

std::vector<Step> ReadScript() {
    std::vector<Step> out;
    const char *s = SDL_getenv("RECOMP_MENU_SCRIPT");
    for (std::string rest = s ? s : ""; !rest.empty();) {
        const size_t comma = rest.find(',');
        const std::string one = rest.substr(0, comma);
        rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
        if (const size_t colon = one.find(':'); colon != std::string::npos) out.push_back({std::atol(one.c_str()), one.substr(colon + 1)});
    }
    return out;
}

std::mutex g_answer_lock;
std::optional<std::string> g_answer;  // the file dialog's: the file, "" if none was chosen, "?" if it could not open

class Launcher {
  public:
    explicit Launcher(App &app) : app_(app), menu_(app.look, Menu::Mode::Home), ini_(app.settings), script_(ReadScript()) {
        std::string error;
        if (!LoadManifest(app.manifest, &manifest_, &error)) SDL_Log("menu: %s", error.c_str());
        std::vector<std::string> extensions;
        if (!manifest_.inputs.empty()) extensions = manifest_.inputs[0].extensions;
        browser_.emplace(extensions, [this](const std::string &path) { Begin(path); });
        menu_.pages = [this](const std::string &id) { return PageFor(id); };
        menu_.on_stop = [this] { Stop(); };
    }

    Leave Run() {
        if (!OpenWindow()) return Leave::Failed;
        if (!app_.ready() && app_.kept && app_.kept()) Begin("");
        while (!leave_) Frame();
        setup_.reset();
        host_.reset();
        SDL_DestroyRenderer(renderer_);
        SDL_DestroyWindow(window_);
        return *leave_;
    }

  private:
    bool OpenWindow() {
        if (!app_.id.empty()) SDL_SetHint(SDL_HINT_APP_ID, app_.id.c_str());
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) return false;
        SDL_InitSubSystem(SDL_INIT_GAMEPAD);  // (without it, the mouse and the keys still work)
        // 1280 x 720 at the display's scale, at most nine tenths of it
        const SDL_DisplayID display = SDL_GetPrimaryDisplay();
        float k = SDL_GetDisplayContentScale(display);
        if (!(k > 0)) k = 1;
        SDL_Rect room;
        if (SDL_GetDisplayUsableBounds(display, &room) && room.w > 0 && room.h > 0)
            k = std::min({k, 0.9f * static_cast<float>(room.w) / 1280, 0.9f * static_cast<float>(room.h) / 720});
        const SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN | (app_.fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
        window_ = SDL_CreateWindow(app_.look.title.c_str(), static_cast<int>(1280 * k), static_cast<int>(720 * k), flags);
        renderer_ = window_ ? SDL_CreateRenderer(window_, nullptr) : nullptr;
        if (!renderer_) return false;
        SDL_SetWindowMinimumSize(window_, 640, 400);
        SDL_SetRenderVSync(renderer_, 1);
        if (app_.icon) app_.icon(window_);
        host_.emplace(window_, renderer_, MakeTheme(app_.look.colours));
        return true;
    }

    void Frame() {
        const Uint64 start = SDL_GetTicksNS();
        frame_++;
        for (const Step &s : script_)
            if (s.frame == frame_) Play(s.what);
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) leave_ = Leave::Quit;
            else if (e.type == SDL_EVENT_DROP_FILE && e.drop.data && !setup_) Begin(e.drop.data);
            else if (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_F11 && !e.key.repeat)
                SDL_SetWindowFullscreen(window_, !(SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN));
            else host_->Event(e);
        }
        Answers();
        Watch();
        if (app_.tick && app_.tick() && app_.ready() && !setup_) leave_ = Leave::Play;
        if (app_.play_when_ready && app_.ready() && !setup_) leave_ = Leave::Play;
        if (leave_) return;
        if (app_.language) SetLang(app_.language());
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
        SDL_RenderClear(renderer_);
        host_->Frame([this](kit::Ui &ui) { menu_.Draw(ui); });
        if (!shot_.empty()) {
            SDL_Surface *s = SDL_RenderReadPixels(renderer_, nullptr);
            if (!s || !SDL_SavePNG(s, shot_.c_str())) SDL_Log("menu: %s: %s", shot_.c_str(), SDL_GetError());
            SDL_DestroySurface(s);
            shot_.clear();
        }
        SDL_RenderPresent(renderer_);
        if (frame_ == 1) SDL_ShowWindow(window_);  // with its first picture already in it
        // where presenting does not wait for the display (a hidden window, a driver without it), some 120 frames a second
        if (const Uint64 took = SDL_GetTicksNS() - start; took < 8000000) SDL_DelayNS(8000000 - took);
    }

    void Play(const std::string &what) {
        SDL_Event e{};
        if (what.starts_with("KEY_")) {
            e.type = SDL_EVENT_KEY_DOWN, e.key.down = true, e.key.scancode = SDL_GetScancodeFromName(what.c_str() + 4);
            SDL_PushEvent(&e);
            e.type = SDL_EVENT_KEY_UP, e.key.down = false;
            SDL_PushEvent(&e);
        } else if (what.starts_with("DROP_") && !setup_) {
            Begin(what.substr(5));
        } else if (what.starts_with("SHOT_")) {
            shot_ = what.substr(5);
        } else if (what == "QUIT") {
            leave_ = Leave::Quit;
        }
    }

    // ---- the set-up
    void Begin(const std::string &copy, bool again = false) {
        copy_ = copy, wrong_.clear();
        first_ = !(app_.kept && app_.kept()) || !copy.empty();
        menu_.Home();
        setup_ = std::make_unique<Setup>(app_.prepare(copy, again));
    }
    void Stop() {
        setup_.reset();
        menu_.progress.reset();
        if (app_.play_when_ready) leave_ = Leave::Quit;
    }
    void Watch() {
        if (!setup_) return;
        const Setup::State s = setup_->Now();
        if (!s.over) {
            Progress p;
            p.title = T("Getting the game ready");
            p.text = T(first_ ? "A few minutes, only the first time. It is done on your PC, from your copy."
                              : "A few minutes, only after an update. Your saves stay as they are.");
            p.foot = T("You can leave it working");
            p.done = s.done;
            for (const std::string &step : s.steps) p.steps.push_back(T(step));
            menu_.progress = p;
            return;
        }
        setup_.reset();
        menu_.progress.reset();
        if (s.ok) SDL_FlashWindow(window_, SDL_FLASH_UNTIL_FOCUSED);
        else wrong_ = s.said.empty() ? T("The game could not be set up") : T(s.said), wrong_copy_ = s.wrong_copy;
    }

    // ---- the copy: the system's dialog, or the browser where that one cannot open
    void Choose() {
        const char *deck = SDL_getenv("SteamGamepadUI");
        if ((deck && SDL_strcmp(deck, "1") == 0) || SDL_getenv("RECOMP_MENU_BROWSER")) return Browse();
        static std::string name, pattern;  // SDL reads them until the dialog answers
        static SDL_DialogFileFilter filter;
        name = app_.look.title, pattern.clear();
        for (const std::string &e : manifest_.inputs.empty() ? std::vector<std::string>{} : manifest_.inputs[0].extensions)
            pattern += (pattern.empty() ? "" : ";") + e;
        filter = {name.c_str(), pattern.empty() ? "*" : pattern.c_str()};
        SDL_ShowOpenFileDialog(Chosen, nullptr, window_, &filter, 1, nullptr, false);
    }
    static void SDLCALL Chosen(void *, const char *const *files, int) {  // (on any thread, even after the window has gone)
        std::lock_guard<std::mutex> hold(g_answer_lock);
        g_answer = files ? std::string(*files ? *files : "") : std::string("?");
    }
    void Answers() {
        std::optional<std::string> answer;
        {
            std::lock_guard<std::mutex> hold(g_answer_lock);
            answer.swap(g_answer);
        }
        if (!answer || answer->empty() || setup_) return;
        if (*answer == "?") Browse();
        else Begin(*answer);
    }
    void Browse() {
        browser_->Go(copy_.empty() ? std::filesystem::path() : FromUtf8(copy_).parent_path());
        menu_.Open("browse");
    }

    // ---- the pages
    Row ChooseRow(const char *label) {
        return Action("choose", T(label), [this] { Choose(); }, T("You can also drop the file on this window."));
    }
    Page Home() {
        Page p;
        const kit::Palette &pal = host_->ui().theme.pal;
        const bool ready = app_.ready();
        const std::string needs = manifest_.inputs.empty() ? "" : T(manifest_.inputs[0].label);
        if (!wrong_.empty()) {
            p.text = wrong_;
            p.status = T("The game could not be set up"), p.status_dot = pal.bad;
            const bool again = !wrong_copy_;
            if (again) p.rows.push_back(Action("again", T("Try again"), [this] { Begin(copy_); }));
            p.rows.push_back(ChooseRow("Choose another copy"));
            if (again) p.rows.push_back(Action("logs", T("Open the log folder"), [this] { Open(app_.log_folder); }));
            if (ready) p.rows.push_back(Action("play", T("Play"), [this] { leave_ = Leave::Play; }));
        } else if (ready) {
            p.rows.push_back(Action("play", T("Play"), [this] { leave_ = Leave::Play; }));
            p.status = T("The game is ready"), p.status_dot = pal.good;
        } else {
            p.text = needs;
            p.rows.push_back(ChooseRow("Choose your copy of the game"));
            p.status = T("The game is not set up yet"), p.status_dot = pal.accent;
        }
        if (app_.news)
            for (Row &r : app_.news(menu_)) p.rows.push_back(std::move(r));
        if (!manifest_.settings.empty()) p.rows.push_back(Link("settings", T("Settings")));
        if (app_.last_save) p.rows.push_back(Link("saves", T("Saves"), app_.last_save()));
        if (ready) p.rows.push_back(Link("files", T("Game files")));
        p.rows.push_back(Apart(Action("quit", T("Quit"), [this] { leave_ = Leave::Quit; })));
        return p;
    }
    Page Files() {
        Page p;
        p.title = T("Game files");
        p.rows.push_back(Action("folder", T("Open the folder"), [this] { Open(app_.game_folder); }));
        p.rows.push_back(Action("logs", T("Open the log folder"), [this] { Open(app_.log_folder); }));
        p.rows.push_back(Action("again", T("Set the game up again"), [this] { Begin("", true); }, T("From the files already copied. Your saves stay as they are.")));
        p.rows.push_back(ChooseRow("Choose another copy"));
        return p;
    }
    Page PageFor(const std::string &id) {
        if (id.empty()) return Home();
        if (id == "browse") return browser_->AsPage(T("Choose your copy of the game"));
        if (id == "files") return Files();
        if (id == "settings") {
            Page p = SettingsPage(manifest_, ini_, app_.changed);
            if (app_.more_settings)
                for (Row &r : app_.more_settings(menu_)) p.rows.push_back(std::move(r));
            return p;
        }
        return app_.page ? app_.page(id, menu_) : Page();
    }
    void Open(const std::string &folder) {
        std::string url = folder;
        std::replace(url.begin(), url.end(), '\\', '/');
        if (!SDL_OpenURL(("file://" + std::string(url.starts_with("/") ? "" : "/") + url).c_str())) menu_.Say(folder);
    }

    App &app_;
    Menu menu_;
    Ini ini_;
    Manifest manifest_;
    std::vector<Step> script_;
    std::optional<Browser> browser_;
    SDL_Window *window_ = nullptr;
    SDL_Renderer *renderer_ = nullptr;
    std::optional<Host> host_;
    std::optional<Leave> leave_;
    std::unique_ptr<Setup> setup_;
    std::string copy_, wrong_, shot_;
    bool wrong_copy_ = false, first_ = true;
    long frame_ = 0;
};

}  // namespace

Leave Launch(App &app) {
    Launcher launcher(app);
    return launcher.Run();
}

}  // namespace rmenu
