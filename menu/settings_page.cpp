#include "settings_page.h"

#include <cmath>
#include <cstdlib>

#include "words.h"

namespace rmenu {

Page SettingsPage(const Manifest &manifest, Ini &ini, const std::function<void()> &changed) {
    Page page;
    page.title = T("Settings");
    std::string group;
    for (const Manifest::Setting &s : manifest.settings) {
        if (s.group != group) {
            group = s.group;
            if (!group.empty()) page.rows.push_back(Section(T(group)));
        }
        const auto now = [&](const std::string &key) { return ini.Get(key, s.Default(key)); };
        const std::string note = s.help.empty() ? "" : T(s.help);
        if (!s.key.empty()) {
            const std::string key = s.key;
            page.rows.push_back(Range(s.id, T(s.label), std::strtof(now(key).c_str(), nullptr), s.min, s.max, s.step, [&ini, key, changed](float v) {
                ini.Set(key, std::to_string(std::lround(v)));
                if (changed) changed();
            }, note));
            continue;
        }
        int at = -1;
        std::vector<std::string> labels;
        for (size_t i = 0; i < s.choices.size(); i++) {
            labels.push_back(T(s.choices[i].label));
            bool same = true;
            for (const auto &[key, value] : s.choices[i].set) same = same && now(key) == value;
            if (same && at < 0) at = static_cast<int>(i);
        }
        if (at < 0 && !s.choices.empty() && !s.choices[0].set.empty()) {  // written by hand, or by another version: shown as it is
            at = static_cast<int>(labels.size());
            labels.push_back(now(s.choices[0].set[0].first));
        }
        const auto pick = [&ini, choices = s.choices, changed](int i) {
            if (i < 0 || static_cast<size_t>(i) >= choices.size()) return;
            for (const auto &[key, value] : choices[static_cast<size_t>(i)].set) ini.Set(key, value);
            if (changed) changed();
        };
        const bool on_off = s.choices.size() == 2 && s.choices[0].label == "Off" && s.choices[1].label == "On";
        page.rows.push_back(on_off ? Toggle(s.id, T(s.label), at == 1, pick, note) : Choice(s.id, T(s.label), labels, at, pick, note));
    }
    return page;
}

}  // namespace rmenu
