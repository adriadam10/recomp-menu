// The launcher in a real window with an example game that is set up in some seconds, to look at it or to drive it with
// RECOMP_MENU_SCRIPT (host/launcher.h). Usage: try_launcher MANIFEST FOLDER   (FOLDER: where it writes)
// It prints how it was left: play, quit or failed.
#include <cstdio>
#include <filesystem>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "host/launcher.h"

int main(int argc, char **argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: %s MANIFEST FOLDER\n", argv[0]);
        return 2;
    }
    const std::string folder = argv[2], ready = folder + "/ready";
    std::filesystem::create_directories(folder);
    rmenu::App app;
    app.look.title = "Example", app.look.subtitle = "Recompiled for PC", app.look.version = "example-recomp 1.1.0";
    app.icon = rmenu::AppIcon();
    app.manifest = argv[1], app.settings = folder + "/settings.ini";
    app.game_folder = app.log_folder = folder;
    app.ready = [&] { return std::filesystem::exists(ready); };
    app.prepare = [&](const std::string &copy, bool) {
        // (a copy with "wrong" in its name is refused)
        const std::string script = "case \"$1\" in *wrong*) echo 'wrong-input game It is another game.'; exit 1;; esac; "
                                   "for i in 0 1 2 3 4 5 6 7 8 9; do echo \"progress 0.$i Step $((i / 3 + 1))\"; sleep 0.3; done; touch \"$2\"";
        return std::vector<std::string>{"/bin/sh", "-c", script, "sh", copy, ready};
    };
    app.language = [] {
        const char *lang = SDL_getenv("LANG");
        return rmenu::LangFromCode(lang ? lang : "");
    };
    const rmenu::Leave left = rmenu::Launch(app);
    std::puts(left == rmenu::Leave::Play ? "play" : left == rmenu::Leave::Quit ? "quit" : SDL_GetError());
    return left == rmenu::Leave::Failed;
}
