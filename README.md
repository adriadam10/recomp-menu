# recomp-menu

The launcher and the pause menu for native ports of console games (static recompilations), so that each one does not have to
write its own: a home with a big Play, a short list of text, and the same look over the paused game.

<p align="center">
  <img src="tests/menu/golden/home.png" width="49%" alt="The home screen of an example game, in Spanish">
  <img src="tests/menu/golden/paused.png" width="49%" alt="The pause menu of an example game, in Spanish">
</p>

- **First set-up without a terminal**: the player chooses or drops their own copy of the game and sees the progress.
- **Settings from the recomp's `recomplauncher.json`**, the file that already describes them to
  [RecompLauncher](https://recomplauncher.com): each one is written once.
- **A newer version**, offered under Play and in the pause menu, with [recomp-update](https://github.com/adriadam10/recomp-update).
- **The player's mods**: which are on and in what order, the same for every console ([menu/mods.h](menu/mods.h)).
- **Controller, keyboard, mouse and touch**, with the buttons drawn as on the player's controller.
- **English, Spanish, French, German and Italian.** A recomp adds the words of its game.
- C++20, Dear ImGui as the drawing layer only, and SDL 3 for the launcher's window. Linux and Windows.

It carries nothing of any game and opens no connection by itself.

## Using it

Pin it as a submodule and link with it:

```cmake
add_subdirectory(third_party/recomp-menu)
target_link_libraries(my-recomp PRIVATE recomp-menu)
recomp_menu_icon(my-recomp packaging/icon.png)   # the app's icon: the launcher shows this file, not a drawing like it
```

The launcher is one call, before the game's own window ([host/launcher.h](host/launcher.h)):

```cpp
rmenu::App app;
app.look.title = "My Game", app.icon = rmenu::AppIcon();
app.manifest = "recomplauncher.json", app.settings = data + "/settings.ini";
app.ready = [&] { return std::filesystem::exists(data + "/ready"); };
app.prepare = [&](const std::string &copy, bool again) { return std::vector<std::string>{"my-setup", copy}; };
if (rmenu::Launch(app) != rmenu::Leave::Play) return 0;
```

The set-up is any program that prints `progress <0-1> <text>` and, for a copy that is not the right one,
`wrong-input <id> <why>`: what RecompLauncher already reads from it.

A newer version is found, downloaded and put in place by the `recomp-update` program in the package: `rmenu::Updater`
([host/updater.h](host/updater.h)) runs it, and `rmenu::UpdateRows` ([menu/update_rows.h](menu/update_rows.h)) shows it, given as
`app.news`.

The pause menu is an `rmenu::Menu` that the recomp draws each frame with its own renderer: it gives a function that builds each
page and passes the input ([menu/menu.h](menu/menu.h)). `-DRECOMP_MENU_HOST=OFF` leaves SDL out.

[layton-recomp](https://github.com/adriadam10/layton-recomp) uses both: `runtime/launcher.cpp` and `runtime/menu.cpp`.

## Folders

| Folder | What it has |
|---|---|
| `kit/` | The widgets: theme, fonts, icons, focus and navigation. No SDL, files or settings |
| `menu/` | The screens, the words, `recomplauncher.json` and the settings file |
| `host/` | The launcher's window, input, file dialog and set-up process, with SDL 3 |
| `tests/` | Pictures drawn on the CPU and compared, and `try_launcher`, the launcher with an example game |

## Building the tests

With SDL 3, CMake and Ninja: `cmake -S . -B build -G Ninja && ninja -C build && ctest --test-dir build --output-on-failure`

## Licence and credits

[MIT](LICENSE). The look and most of `kit/` come from [MKWMP](https://github.com/anarqz/mkwmp), by anarqz, who released those parts
under MIT. What else it carries, and what a recomp has to pass on: [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
