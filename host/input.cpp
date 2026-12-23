#include "input.h"

#include <algorithm>

namespace rmenu {
using kit::Bit;
using kit::Pad;
namespace {

uint32_t KeyButton(SDL_Scancode key, bool typing) {
    switch (key) {
    case SDL_SCANCODE_UP: return Bit(Pad::Up);
    case SDL_SCANCODE_DOWN: return Bit(Pad::Down);
    case SDL_SCANCODE_LEFT: return Bit(Pad::Left);
    case SDL_SCANCODE_RIGHT: return Bit(Pad::Right);
    default: break;
    }
    if (typing) return 0;
    switch (key) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE: return Bit(Pad::Accept);
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE: return Bit(Pad::Back);
    default: return 0;
    }
}

float Axis(SDL_Gamepad *g, SDL_GamepadAxis axis) { return std::clamp(static_cast<float>(SDL_GetGamepadAxis(g, axis)) / 32767.0f, -1.0f, 1.0f); }

}  // namespace

InputMap::~InputMap() {
    for (SDL_Gamepad *g : pads_)
        if (g) SDL_CloseGamepad(g);
}

void InputMap::Pads() {
    for (SDL_Gamepad *&g : pads_)
        if (g) SDL_CloseGamepad(g), g = nullptr;
    int n = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&n);
    for (int i = 0; ids && i < n && i < kPads; i++) {
        pads_[i] = SDL_OpenGamepad(ids[i]);
        east_[i] = pads_[i] && SDL_GetGamepadButtonLabel(pads_[i], SDL_GAMEPAD_BUTTON_EAST) == SDL_GAMEPAD_BUTTON_LABEL_A;
    }
    SDL_free(ids);
}

void InputMap::Event(const SDL_Event &e, float x, float y) {
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
        // the kit's keyboard takes what a USB HID usage can say (kit_input.h, KeyPress), Backspace repeated too
        const uint32_t hid = static_cast<uint32_t>(e.key.scancode);
        const bool known = (hid >= 4 && hid <= 42) || hid == 44 || hid == 45 || (hid >= 88 && hid <= 98);
        if (typing_ && known && (!e.key.repeat || hid == 42)) keys_.push_back({hid, (e.key.mod & SDL_KMOD_SHIFT) != 0});
        const uint32_t b = KeyButton(e.key.scancode, typing_);
        if (!e.key.repeat) key_pressed_ |= b;  // (the kit repeats a held direction itself)
        key_held_ |= b;
        break;
    }
    case SDL_EVENT_KEY_UP: key_held_ &= ~KeyButton(e.key.scancode, false); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: key_held_ = 0; break;  // the key ups go to another window
    case SDL_EVENT_MOUSE_MOTION:
        if (finger_down_ || e.motion.which == SDL_TOUCH_MOUSEID) break;
        x_ = x, y_ = y, valid_ = true, touch_ = false;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (finger_down_ || e.button.which == SDL_TOUCH_MOUSEID) break;
        const bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        x_ = x, y_ = y, valid_ = true, touch_ = false;
        if (e.button.button == SDL_BUTTON_LEFT) {
            pressed_ |= down && !down_, released_ |= !down && down_;
            down_ = down;
        } else if (e.button.button == SDL_BUTTON_X1 && down) {
            back_ = true;
        }
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: wheel_ += e.wheel.y; break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        if (!down_ && !touch_) valid_ = false;
        break;
    case SDL_EVENT_FINGER_DOWN:
        if (finger_down_) break;  // one finger: the others are not the pointer
        finger_ = e.tfinger.fingerID, finger_down_ = true, gone_ = false;
        x_ = x, y_ = y, valid_ = true, touch_ = true;
        pressed_ |= !down_, down_ = true;
        break;
    case SDL_EVENT_FINGER_MOTION:
        if (finger_down_ && e.tfinger.fingerID == finger_) x_ = x, y_ = y;
        break;
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        if (!finger_down_ || e.tfinger.fingerID != finger_) break;
        x_ = x, y_ = y, finger_down_ = false;
        released_ |= down_, down_ = false, gone_ = true;
        break;
    default: break;
    }
}

uint32_t InputMap::HeldOnPads(kit::Input *in) {
    uint32_t held = 0;
    for (int i = 0; i < kPads; i++) {
        SDL_Gamepad *g = pads_[i];
        if (!g) continue;
        in->pad_present = true;
        uint32_t own = 0;
        const auto on = [&](SDL_GamepadButton b, Pad as) { own |= SDL_GetGamepadButton(g, b) ? Bit(as) : 0; };
        on(SDL_GAMEPAD_BUTTON_DPAD_UP, Pad::Up), on(SDL_GAMEPAD_BUTTON_DPAD_DOWN, Pad::Down);
        on(SDL_GAMEPAD_BUTTON_DPAD_LEFT, Pad::Left), on(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Pad::Right);
        on(east_[i] ? SDL_GAMEPAD_BUTTON_EAST : SDL_GAMEPAD_BUTTON_SOUTH, Pad::Accept);
        on(east_[i] ? SDL_GAMEPAD_BUTTON_SOUTH : SDL_GAMEPAD_BUTTON_EAST, Pad::Back);
        if (own & ~pad_held_) last_pad_ = i;
        held |= own;
        const float x = Axis(g, SDL_GAMEPAD_AXIS_LEFTX), y = -Axis(g, SDL_GAMEPAD_AXIS_LEFTY), r = -Axis(g, SDL_GAMEPAD_AXIS_RIGHTY);
        if (x * x + y * y > in->stick_x * in->stick_x + in->stick_y * in->stick_y) in->stick_x = x, in->stick_y = y;
        if (r * r > 0.04f && r * r > in->scroll_y * in->scroll_y) in->scroll_y = r;  // (a stick at rest is not at 0)
    }
    return held;
}

void InputMap::Forget() {
    kit::Input unused;
    pad_held_ = HeldOnPads(&unused);
    key_held_ = key_pressed_ = 0, keys_.clear();
    down_ = pressed_ = released_ = back_ = finger_down_ = gone_ = false, wheel_ = 0, last_ms_ = 0;
}

kit::Input InputMap::Take(bool typing) {
    kit::Input in;
    in.now_ms = SDL_GetTicks();
    if (last_ms_ && in.now_ms > last_ms_) in.dt = std::min(0.1f, static_cast<float>(in.now_ms - last_ms_) / 1000.0f);
    last_ms_ = in.now_ms;
    const uint32_t held = HeldOnPads(&in), pressed = held & ~pad_held_;
    pad_held_ = held;
    in.pressed = pressed | key_pressed_, in.held = held | key_held_;
    in.from_keyboard = key_pressed_ != 0 && pressed == 0;
    in.keys.swap(keys_);
    in.pointer_valid = valid_, in.pointer_x = x_, in.pointer_y = y_;
    in.pointer_down = down_, in.pointer_pressed = pressed_, in.pointer_released = released_;
    in.pointer_touch = touch_, in.pointer_back = back_, in.wheel = wheel_;

    key_pressed_ = 0, pressed_ = released_ = back_ = false, wheel_ = 0;
    if (gone_) valid_ = gone_ = false;  // this frame had the finger's release
    if (typing != typing_) key_held_ = 0;
    typing_ = typing;
    return in;
}

int InputMap::Last() const {
    if (last_pad_ >= 0 && pads_[last_pad_]) return last_pad_;
    for (int i = 0; i < kPads; i++)
        if (pads_[i]) return i;
    return -1;
}
kit::PadFamily InputMap::Family() const {
    const int i = Last();
    return i < 0 ? kit::PadFamily::Generic : kit::PadFamilyFromSdlType(static_cast<int>(SDL_GetGamepadType(pads_[i])));
}
kit::FaceLayout InputMap::Layout() const {
    const int i = Last();
    return i >= 0 && east_[i] ? kit::FaceLayout::EastAccepts : kit::FaceLayout::SouthAccepts;
}

}  // namespace rmenu
