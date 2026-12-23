// What the menu takes from the recomp's recomplauncher.json (https://recomplauncher.com/schema/recomplauncher.json), the file
// that already describes it to RecompLauncher: the player's copy it asks for and the settings, with their options.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace rmenu {

struct Manifest {
    struct Input {
        std::string id, label;
        std::vector<std::string> extensions;  // without the dot
    };
    using Values = std::vector<std::pair<std::string, std::string>>;  // the settings file's keys
    struct Choice {
        std::string label;
        Values set;
    };
    struct Setting {
        std::string id, label, help, group;
        std::vector<Choice> choices;  // or a slider:
        std::string key;
        float min = 0, max = 0, step = 1;
        Values defaults;
        std::string Default(const std::string &key) const;
    };
    std::string name;
    std::vector<Input> inputs;
    std::vector<Setting> settings;
};

bool ParseManifest(const std::string &text, Manifest *out, std::string *error);
bool LoadManifest(const std::string &path, Manifest *out, std::string *error);

}  // namespace rmenu
