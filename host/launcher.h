// The window a recomp opens with: Play, the settings, the player's files, and the first set-up from the player's own copy, with
// its progress, all without a terminal. Launch() runs it until the player plays or leaves; the game then opens its own window.
//
// The set-up is a program that prints what RecompLauncher reads from one ("prepare" in recomplauncher.json):
//     progress <0-1> <text>         how far it is and what it does now: the texts become the steps on screen
//     wrong-input <id> <why>        that is not the copy it needs: the player is told why and chooses again
// Any other line is told to the player if it ends badly.
//
// For tests, RECOMP_MENU_SCRIPT="30:KEY_Down,40:SHOT_home.png,50:KEY_Return,60:DROP_/path/copy.3ds,90:QUIT": keys (SDL's names),
// pictures of the window, files dropped on it and its end, each at a frame of the launcher.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "../menu/manifest.h"
#include "../menu/menu.h"
#include "../menu/words.h"

struct SDL_Window;

namespace rmenu {

struct App {
    std::string id;                // the window's class and icon: the .desktop file's name
    Look look;
    std::string manifest;          // recomplauncher.json
    std::string settings;          // the recomp's settings file, key=value
    std::string game_folder, log_folder;
    bool fullscreen = false;
    std::function<void(SDL_Window *)> icon;  // sets the window's icon, if the program has none of its own

    std::function<bool()> ready;   // the game can be played
    std::function<bool()> kept;    // not ready, but it can be set up without the copy (after an update)
    // the set-up's command, for a copy or, with "", from the files already there; again: even if nothing seems to need it
    std::function<std::vector<std::string>(const std::string &copy, bool again)> prepare;

    std::function<void()> changed;   // a setting of the manifest has a new value in the file
    std::function<Lang()> language;  // asked every frame: a change of the game's language is seen at once
    std::function<std::string()> last_save;             // beside "Saves"; none: no such row
    std::function<std::vector<Row>(Menu &)> news;       // under Play: a newer version
    std::function<std::vector<Row>(Menu &)> more_settings;  // at the end of the settings
    std::function<Page(const std::string &, Menu &)> page;  // the recomp's own pages, "saves" among them
    std::function<bool()> tick;    // every frame; true: play now, if the game is ready
    bool play_when_ready = false;  // no home: only the set-up, if it is needed, and then the game (from another launcher)
};

enum class Leave { Play, Quit, Failed };  // Failed: there is no window (SDL_GetError)
Leave Launch(App &app);

// "Off"/"On", "Settings" and the labels of the manifest are translated with words.h: add the game's with AddPhrases.
}  // namespace rmenu
