// The kit on an SDL renderer: its fonts at the window's size, its input from the window's events, and a frame drawn over
// whatever the renderer already has. The launcher uses it in its own window (launcher.h), and a recomp whose game is
// shown with SDL's renderer uses it for the pause menu, over the game's picture.
#pragma once

#include <SDL3/SDL.h>

#include <functional>

#include "../kit/kit.h"
#include "input.h"

struct ImGuiContext;

namespace rmenu {

class Host {
  public:
    Host(SDL_Window *window, SDL_Renderer *renderer, const kit::Theme &theme);
    ~Host();
    Host(const Host &) = delete;
    Host &operator=(const Host &) = delete;

    void Event(const SDL_Event &e);  // every event while the menu is open; gamepads coming and going, always
    void Opened() { input_.Forget(); }
    // draws between BeginFrame and EndFrame; the renderer's logical presentation must be off
    void Frame(const std::function<void(kit::Ui &)> &draw);
    kit::Ui &ui() { return ui_; }

  private:
    bool Fonts(float scale);

    SDL_Window *window_;
    SDL_Renderer *renderer_;
    ImGuiContext *context_;
    kit::Ui ui_;
    kit::FontSet *fonts_ = nullptr;
    InputMap input_;
    float font_scale_ = 0, want_scale_ = 0;
    uint64_t want_since_ = 0;
};

}  // namespace rmenu
