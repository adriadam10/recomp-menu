// The player of a test: RECOMP_MENU_SCRIPT="30:KEY_Down,40:SHOT_home.png,60:DROP_/path/copy.3ds,90:QUIT" does each thing at a
// frame of the launcher. What it does goes through SDL's events, like a real player's.
//     KEY_name         a key (SDL's names)            CLICK_x/y    the left button, at a place of the window, as if it were 1280 x 720
//     PAD_button       a virtual gamepad's button (SDL's names: a, b, dpdown...); the gamepad comes with the first one
//     DROP_file, SHOT_file.png, QUIT                  done by the launcher
#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace rmenu {

// A gamepad that nobody holds: for a recomp's own tests of its pause menu too.
class VirtualPad {
  public:
    VirtualPad() = default;
    ~VirtualPad();
    VirtualPad(const VirtualPad &) = delete;
    VirtualPad &operator=(const VirtualPad &) = delete;

    void Press(const std::string &button);  // for some frames
    void Frame();                           // a frame has passed

  private:
    SDL_JoystickID id_ = 0;
    SDL_Joystick *stick_ = nullptr;
    int button_ = -1, left_ = 0;  // frames until it goes up
};

class Script {
  public:
    Script();
    std::vector<std::string> Frame(SDL_Window *window);  // a new frame: its input is sent, and the rest is given back

  private:
    struct Step {
        long frame;
        std::string what;
    };
    std::vector<Step> steps_;
    long frame_ = 0;
    VirtualPad pad_;
};

}  // namespace rmenu
