// The recomp's own update, done by the recomp-update program (github.com/adriadam10/recomp-update) that its package brings: this
// runs it and reads its lines. Nothing here opens a connection. Used from the main thread; the work is done in others.
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "../menu/update_rows.h"

namespace rmenu {

class Updater {
  public:
    struct Config {
        std::string program;  // recomp-update's path
        std::string repo;     // "owner/name" on GitHub
        std::string package;  // how the name of this system's package ends: "-linux-x86_64.AppImage"
        std::string version;  // the one that runs
        std::string at;       // what an update replaces: the AppImage's file or the package's folder
        std::string name;     // the program's, for the hidden folder beside an AppImage
        std::string keep;     // the version kept to go back to ("": none is)
        std::string has;      // a file that the new package must have, "game.exe" ("": not looked at)
        std::function<void(const std::string &)> log;  // each line, from another thread (may be empty)
    };
    explicit Updater(Config config);
    ~Updater();  // stops what it is doing

    void Look();      // removes what the last update left, and looks for a newer version
    void Download();  // the version found
    bool Install();   // puts it in place, waiting for it: the recomp then starts it and ends. False: Now() says why
    UpdateState Now() const;

  private:
    struct Work;
    std::unique_ptr<Work> work_;
};

}  // namespace rmenu
