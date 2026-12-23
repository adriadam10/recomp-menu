// SDL's events and gamepads turned into the kit's input of each frame. Every gamepad drives the menu, each by its own
// labels: one that calls its east button A confirms with it, any other with the south one. The keys are fixed, and the
// mouse and one finger are the pointer.
// From mkw-recomp's ui/shell/host/shell_input.cpp (MIT), without its settings.
#pragma once

#include <SDL3/SDL.h>

#include <vector>

#include "../kit/kit_input.h"
#include "../kit/kit_pads.h"

namespace rmenu {

class InputMap {
  public:
    InputMap() { Pads(); }
    ~InputMap();
    InputMap(const InputMap &) = delete;
    InputMap &operator=(const InputMap &) = delete;

    void Event(const SDL_Event &e, float x, float y);  // x, y: the pointer's place in the target's pixels, if it has one
    void Pads();                                       // gamepads came or went
    void Forget();                                     // what is held now is not a press: the menu has just opened
    kit::Input Take(bool typing);                      // the frame's input; typing: the kit's keyboard is up
    kit::PadFamily Family() const;
    kit::FaceLayout Layout() const;

  private:
    enum { kPads = 8 };
    int Last() const;
    uint32_t HeldOnPads(kit::Input *in);

    SDL_Gamepad *pads_[kPads] = {};
    bool east_[kPads] = {};
    int last_pad_ = -1;
    uint32_t pad_held_ = 0, key_held_ = 0, key_pressed_ = 0;
    std::vector<kit::KeyPress> keys_;
    bool typing_ = false;
    bool valid_ = false, down_ = false, pressed_ = false, released_ = false, touch_ = false, back_ = false, gone_ = false;
    float x_ = 0, y_ = 0, wheel_ = 0;
    SDL_FingerID finger_ = 0;
    bool finger_down_ = false;
    uint64_t last_ms_ = 0;
};

}  // namespace rmenu
