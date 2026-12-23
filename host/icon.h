// The app's icon, the one file its package, its .exe and its page have: the launcher's mark and the icon of every window are
// this picture, never a drawing like it. A recomp puts its PNG (square, 256 pixels or more) in the program with
// recomp_menu_icon(TARGET FILE.png) in its CMakeLists.txt, and gives rmenu::AppIcon() to rmenu::App and to its own windows.
#pragma once

#include <SDL3/SDL.h>

#include <cstddef>

#include "../kit/kit.h"

extern const unsigned char recomp_menu_app_icon[];  // written by recomp_menu_icon()
extern const size_t recomp_menu_app_icon_size;

namespace rmenu {

struct Png {
    const unsigned char *data = nullptr;
    size_t size = 0;
};
inline Png AppIcon() { return {recomp_menu_app_icon, recomp_menu_app_icon_size}; }

bool SetWindowIcon(SDL_Window *window, const Png &png);

// The icon among the kit's drawings, on a renderer: scaled down once for the size it is drawn at, so it is as sharp as the text.
class Icon {
  public:
    Icon(SDL_Renderer *renderer, const Png &png);
    ~Icon();
    Icon(const Icon &) = delete;
    Icon &operator=(const Icon &) = delete;

    void Draw(kit::Ui &ui, float x, float y, float size);  // stage units

  private:
    SDL_Renderer *renderer_;
    SDL_Surface *full_;
    SDL_Texture *texture_ = nullptr;
    int pixels_ = 0;
};

}  // namespace rmenu
