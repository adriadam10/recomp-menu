#include "manifest.h"

#include <filesystem>
#include <fstream>
#include <iterator>

#include "json.h"

namespace rmenu {
namespace {

Manifest::Values ValuesOf(const Json &j) {
    Manifest::Values v;
    for (const auto &[key, value] : j.members) v.emplace_back(key, value.Str());
    return v;
}

}  // namespace

std::string Manifest::Setting::Default(const std::string &wanted) const {
    for (const auto &[k, v] : defaults)
        if (k == wanted) return v;
    return "";
}

bool ParseManifest(const std::string &text, Manifest *out, std::string *error) {
    Json j;
    if (!ParseJson(text, &j, error)) return false;
    *out = Manifest();
    out->name = j["name"].Str();
    for (const Json &i : j["inputs"].items) {
        Manifest::Input input{i["id"].Str(), i["label"].Str(), {}};
        for (const Json &format : i["formats"].items)
            for (const Json &e : format["extensions"].items) input.extensions.push_back(e.Str());
        out->inputs.push_back(std::move(input));
    }
    for (const Json &s : j["settings"].items) {
        Manifest::Setting set;
        set.id = s["id"].Str(), set.label = s["label"].Str(), set.help = s["help"].Str(), set.group = s["group"].Str();
        for (const Json &c : s["choices"].items) set.choices.push_back({c["label"].Str(), ValuesOf(c["set"])});
        if (const Json &slider = s["slider"]; slider.type == Json::Object) {
            set.key = slider["key"].Str();
            set.min = static_cast<float>(slider["min"].Num()), set.max = static_cast<float>(slider["max"].Num());
            set.step = static_cast<float>(slider["step"].Num(1));
        }
        set.defaults = ValuesOf(s["defaults"]);
        if (set.choices.empty() && set.key.empty()) continue;  // (a kind of setting this menu does not know)
        out->settings.push_back(std::move(set));
    }
    return true;
}

bool LoadManifest(const std::string &path, Manifest *out, std::string *error) {
    std::ifstream f(std::filesystem::path(std::u8string(path.begin(), path.end())), std::ios::binary);
    if (!f) {
        if (error) *error = path + " cannot be read";
        return false;
    }
    return ParseManifest(std::string(std::istreambuf_iterator<char>(f), {}), out, error);
}

}  // namespace rmenu
