// host/updater.h with a recomp-update that only prints. Usage: test_updater FAKE_UPDATE FOLDER
#include <cstdio>

#include <SDL3/SDL.h>

#include "host/updater.h"

using Step = rmenu::UpdateState::Step;

static bool Reaches(const rmenu::Updater &u, Step step) {
    for (int i = 0; i < 500 && u.Now().step != step; i++) SDL_Delay(10);
    return u.Now().step == step;
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    int fails = 0;
    const auto check = [&fails](bool ok, const char *what) {
        if (!ok) std::printf("FAIL %s\n", what), fails++;
    };
    rmenu::Updater::Config config;
    config.program = argv[1], config.repo = "owner/name", config.package = ".AppImage", config.version = "1.0.0", config.name = "example";
    config.at = std::string(argv[2]) + "/a game", config.keep = "1.0.0";
    {
        rmenu::Updater u(config);
        u.Download();
        check(u.Now().step == Step::None && !u.Install(), "nothing is done before there is news");
        u.Look();
        check(Reaches(u, Step::Available) && u.Now().version == "1.2.0" && u.Now().installable, "a newer one is found");
        u.Download();
        check(Reaches(u, Step::Ready) && u.Now().done == 0.5f, "it is downloaded");
        check(u.Install(), "it is put in place");
    }
    config.at += " gone";
    {
        rmenu::Updater u(config);
        u.Look();
        Reaches(u, Step::Available);
        u.Download();
        check(Reaches(u, Step::Failed) && u.Now().error == "it came damaged", "the player is told why it failed");
        u.Download();
        check(Reaches(u, Step::Failed), "and can try again");
    }
    config.program = "/not/there";
    {
        rmenu::Updater u(config);
        u.Look();
        SDL_Delay(200);
        check(u.Now().step == Step::None, "a package without the program has no news");
    }
    return fails != 0;
}
