// The settings of recomplauncher.json as a page: the rows, their groups and their options come from the file, the values
// from the recomp's settings file, so a setting is described once for RecompLauncher and for the recomp's own menu.
#pragma once

#include <functional>

#include "ini.h"
#include "manifest.h"
#include "menu.h"

namespace rmenu {

// changed: called after a new value is in the file (the running game applies it).
Page SettingsPage(const Manifest &manifest, Ini &ini, const std::function<void()> &changed = {});

}  // namespace rmenu
