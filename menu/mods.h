// The player's mods: a folder for each one in the recomp's mods folder, which are on and in what order, and the pages to change it.
// What a mod has inside, and what is done with it, is the recomp's: it differs from console to console.
//
// The order is that of the pages: of two mods with the same file, the one above wins. It is kept in a file of its own, a line for
// each mod ("on NAME" or "off NAME"). A mod that is not in it yet is on, and goes last; one whose folder is gone keeps its line.
#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "menu.h"

namespace rmenu {

struct Mod {
    std::string name, path;
    bool on = true;
};

class ModList {
  public:
    // last_name_first: how mods with no line of their own are ordered, for a recomp in which the last name used to win
    ModList(std::string folder, std::string file, bool last_name_first = false);
    const std::vector<Mod> &All();        // as the folder is now (looked at again each second)
    std::vector<std::string> Paths();     // of the ones that are on: what the game reads, the first winning
    bool Turn(const std::string &name, bool on);  // false: it could not be written
    bool Raise(const std::string &name);  // above the one before it
    const std::string &Folder() const { return folder_; }

  private:
    void Read();
    bool Write();
    std::string folder_, file_;
    bool last_name_first_;
    std::vector<Mod> all_;  // those whose folder is there have a path
    std::vector<Mod> here_;
    std::chrono::steady_clock::time_point read_;
};

struct ModPages {
    std::string text;                                // what a mod's folder has to have, for this console
    std::function<std::string(const Mod &)> note;    // about one of them, at the foot while it has the focus (may be empty)
    std::function<void()> open_folder;
};
Row ModsLink(ModList &list);  // for the home list or the settings; it opens "mods"
// The pages "mods" and "mods:order". Changes are for the next start of the game.
bool IsModsPage(const std::string &id);
Page ModsPage(const std::string &id, ModList &list, Menu &menu, const ModPages &game);

}  // namespace rmenu
