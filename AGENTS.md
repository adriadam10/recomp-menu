# Guide for coding agents

Read this before changing recomp-menu with an AI agent. What it is and what each folder has: [README.md](README.md).

## Hard rules

- **Nothing of a game.** No names, pictures, texts or settings of any one game: a recomp gives them (`rmenu::Look`, its
  `recomplauncher.json`, `AddPhrases`). If only one recomp needs something, it goes in that recomp.
- **`kit/` and `menu/` are pure**: no SDL, no Vulkan, no windows. `host/` is the only part that knows SDL.
- **No internet.** Nothing here opens a connection. `host/updater.h` runs the `recomp-update` program that a recomp brings, and
  only when the recomp asks.
- **Licences.** Name the project, its licence and the commit of any code taken from it, in the file and in
  [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt). Only what MIT allows; from projects without a licence, ideas only.
- **Recomps pin a commit of this repository.** A change that makes them edit their code says so in its commit (`feat!:`).

## Testing

`cmake -S . -B build -G Ninja && ninja -C build && ctest --test-dir build --output-on-failure`. The tests draw on the CPU and
compare with the pictures in `tests/*/golden`, and play the launcher without a display (`tests/try/launcher.cmake`). After a
change of the look on purpose, `python3 tests/update_golden.py build`, and look at each changed picture before committing it.

It has to build with clang 15 (no `#embed`, no `std::format`) and for Windows: the CI does both.

## Conventions

- Everything in English: code, comments, docs, commits (Conventional Commits) and pull requests.
- Every text the player reads goes through `T()` and has its line in `menu/words.cpp`, in the five languages.
