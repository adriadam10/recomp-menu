// A file chosen inside the menu's own window, with a controller, the mouse or the keys. Why: the system's dialog needs a
// desktop portal, which Steam's Gaming Mode does not have, and there a player with only a controller could not choose
// their copy of the game.
// After mkw-recomp's ui/launcher/launcher_browse.cpp (MIT).
#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "../menu/menu.h"

namespace rmenu {

class Browser {
  public:
    // extensions without the dot, any case; none: every file
    Browser(std::vector<std::string> extensions, std::function<void(const std::string &)> chosen);
    void Go(const std::filesystem::path &folder);  // a folder that is not there: the player's own
    Page AsPage(const std::string &title);

  private:
    struct Entry {
        std::filesystem::path path;
        std::string name;
        bool folder;
    };
    std::vector<std::string> extensions_;
    std::function<void(const std::string &)> chosen_;
    std::filesystem::path at_;
    std::vector<Entry> entries_;
    std::vector<std::pair<std::string, std::filesystem::path>> places_;
    bool readable_ = true;
};

std::string Utf8(const std::filesystem::path &p);
std::filesystem::path FromUtf8(const std::string &s);

}  // namespace rmenu
