#include "script.h"

#include <cstdlib>

namespace rmenu {

Script::Script() {
    const char *s = SDL_getenv("RECOMP_MENU_SCRIPT");
    for (std::string rest = s ? s : ""; !rest.empty();) {
        const size_t comma = rest.find(',');
        const std::string one = rest.substr(0, comma);
        rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
        if (const size_t colon = one.find(':'); colon != std::string::npos) steps_.push_back({std::atol(one.c_str()), one.substr(colon + 1)});
    }
}

Script::~Script() {
    if (stick_) SDL_CloseJoystick(stick_);
    if (pad_) SDL_DetachVirtualJoystick(pad_);
}

void Script::Press(const std::string &button) {
    if (!pad_) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD, desc.naxes = SDL_GAMEPAD_AXIS_COUNT, desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        pad_ = SDL_AttachVirtualJoystick(&desc);
        stick_ = pad_ ? SDL_OpenJoystick(pad_) : nullptr;
        if (!stick_) SDL_Log("menu: no virtual gamepad: %s", SDL_GetError());
    }
    button_ = SDL_GetGamepadButtonFromString(button.c_str());
    if (!stick_ || button_ < 0) return;
    SDL_SetJoystickVirtualButton(stick_, button_, true);
    release_ = frame_ + 3;  // (the first press comes with the gamepad itself, which takes a frame to be opened)
}

std::vector<std::string> Script::Frame(SDL_Window *window) {
    std::vector<std::string> rest;
    if (steps_.empty()) return rest;
    frame_++;
    if (release_ == frame_) SDL_SetJoystickVirtualButton(stick_, button_, false);
    for (const Step &s : steps_) {
        if (s.frame != frame_) continue;
        SDL_Event e{};
        if (s.what.starts_with("KEY_")) {
            e.type = SDL_EVENT_KEY_DOWN, e.key.down = true, e.key.scancode = SDL_GetScancodeFromName(s.what.c_str() + 4);
            SDL_PushEvent(&e);
            e.type = SDL_EVENT_KEY_UP, e.key.down = false;
            SDL_PushEvent(&e);
        } else if (s.what.starts_with("CLICK_")) {
            char *end = nullptr;
            int w = 1280, h = 720;
            SDL_GetWindowSize(window, &w, &h);
            const float x = std::strtof(s.what.c_str() + 6, &end) * static_cast<float>(w) / 1280;
            const float y = (*end ? std::strtof(end + 1, nullptr) : 0) * static_cast<float>(h) / 720;
            const SDL_WindowID id = SDL_GetWindowID(window);
            e.type = SDL_EVENT_MOUSE_MOTION, e.motion.windowID = id, e.motion.x = x, e.motion.y = y;
            SDL_PushEvent(&e);
            for (const bool down : {true, false}) {
                e = {};
                e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
                e.button.windowID = id, e.button.button = SDL_BUTTON_LEFT, e.button.down = down, e.button.x = x, e.button.y = y;
                SDL_PushEvent(&e);
            }
        } else if (s.what.starts_with("PAD_")) {
            Press(s.what.substr(4));
        } else {
            rest.push_back(s.what);
        }
    }
    return rest;
}

}  // namespace rmenu
