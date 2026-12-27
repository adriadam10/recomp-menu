// A newer version of the recomp, as rows: what there is to do about it, under Play or in the pause menu, and the switch that stops
// looking for it. What is behind them is the recomp's: host/updater.h, or its own.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "menu.h"

namespace rmenu {

struct UpdateState {
    enum class Step { None, Available, Downloading, Ready, Failed };
    Step step = Step::None;
    std::string version;      // the newer one, "1.2.0"
    float done = 0;           // Downloading: 0-1
    std::string error;        // Failed: why
    bool installable = false;  // the program's place can be written to
};

struct UpdateActions {
    std::function<void()> download, install;
    std::function<void()> open_page;  // the releases' page, for a program that cannot update itself
    std::string before;               // what the player is told before it is installed; "": that it restarts and the saves stay
};
std::vector<Row> UpdateRows(Menu &menu, const UpdateState &state, const UpdateActions &actions);
Row UpdateSwitch(bool on, std::function<void(int)> pick);

}  // namespace rmenu
