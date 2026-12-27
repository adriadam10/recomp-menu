#include "mods.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "words.h"

namespace fs = std::filesystem;

namespace rmenu {
namespace {

fs::path PathOf(const std::string &utf8) { return fs::path(std::u8string(utf8.begin(), utf8.end())); }
std::string Utf8(const fs::path &path) {
    const std::u8string s = path.u8string();
    return {s.begin(), s.end()};
}

}  // namespace

ModList::ModList(std::string folder, std::string file, bool last_name_first)
    : folder_(std::move(folder)), file_(std::move(file)), last_name_first_(last_name_first) {
    Read();
}

void ModList::Read() {
    read_ = std::chrono::steady_clock::now();
    all_.clear(), here_.clear();
    std::ifstream file(PathOf(file_));
    for (std::string line; std::getline(file, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const bool on = line.starts_with("on ");
        if (on || line.starts_with("off ")) all_.push_back({line.substr(on ? 3 : 4), "", on});
    }
    std::vector<Mod> added;
    std::error_code error;
    for (fs::directory_iterator it(PathOf(folder_), error), end; !error && it != end; it.increment(error)) {
        std::error_code gone;
        const std::string name = Utf8(it->path().filename());
        if (!it->is_directory(gone) || name.starts_with('.') || name.find('\n') != std::string::npos) continue;
        const auto known = std::find_if(all_.begin(), all_.end(), [&](const Mod &m) { return m.name == name; });
        if (known != all_.end()) known->path = Utf8(it->path());
        else added.push_back({name, Utf8(it->path()), true});
    }
    std::sort(added.begin(), added.end(), [&](const Mod &a, const Mod &b) { return last_name_first_ ? a.name > b.name : a.name < b.name; });
    all_.insert(all_.end(), added.begin(), added.end());
    std::copy_if(all_.begin(), all_.end(), std::back_inserter(here_), [](const Mod &m) { return !m.path.empty(); });
}

bool ModList::Write() {
    const fs::path to = PathOf(file_), draft = PathOf(file_ + ".part");  // whole beside it, then in its place
    {
        std::ofstream file(draft, std::ios::binary);
        for (const Mod &m : all_) file << (m.on ? "on " : "off ") << m.name << "\n";
        if (!file.flush()) return false;
    }
    std::error_code error;
    fs::rename(draft, to, error);
    const bool written = !error;
    Read();
    return written;
}

const std::vector<Mod> &ModList::All() {
    if (std::chrono::steady_clock::now() - read_ > std::chrono::seconds(1)) Read();
    return here_;
}

std::vector<std::string> ModList::Paths() {
    Read();
    std::vector<std::string> paths;
    for (const Mod &m : here_)
        if (m.on) paths.push_back(m.path);
    return paths;
}

bool ModList::Turn(const std::string &name, bool on) {
    Read();
    const auto it = std::find_if(all_.begin(), all_.end(), [&](const Mod &m) { return m.name == name; });
    if (it == all_.end()) return false;
    it->on = on;
    return Write();
}

bool ModList::Raise(const std::string &name) {
    Read();
    const auto it = std::find_if(all_.begin(), all_.end(), [&](const Mod &m) { return m.name == name; });
    if (it == all_.end()) return false;
    // (past the lines of mods that are not there: the player does not see them)
    const auto above = std::find_if(std::make_reverse_iterator(it), all_.rend(), [](const Mod &m) { return !m.path.empty(); });
    if (above == all_.rend()) return true;
    std::rotate(above.base() - 1, it, it + 1);
    return Write();
}

Row ModsLink(ModList &list) {
    const std::vector<Mod> &mods = list.All();
    const auto on = std::count_if(mods.begin(), mods.end(), [](const Mod &m) { return m.on; });
    return Link("mods", T("Mods"), mods.empty() ? "" : std::to_string(on) + " / " + std::to_string(mods.size()));
}

bool IsModsPage(const std::string &id) { return id == "mods" || id == "mods:order"; }

Page ModsPage(const std::string &id, ModList &list, Menu &menu, const ModPages &game) {
    Page p;
    const std::vector<Mod> &mods = list.All();
    const auto said = [&menu](bool written) {
        if (!written) menu.Say(T("It could not be saved"));
    };
    if (id == "mods:order") {
        p.title = T("Order of the mods");
        p.text = T("If two mods change the same thing, the one above wins. Choose a mod to move it up.");
        for (size_t i = 0; i < mods.size(); i++) {
            Row row = Action("mod:" + mods[i].name, std::to_string(i + 1) + ". " + mods[i].name,
                             [&list, said, name = mods[i].name] { said(list.Raise(name)); });
            if (!mods[i].on) row.value = T("Off");
            p.rows.push_back(std::move(row));
        }
        return p;
    }
    p.title = T("Mods");
    p.text = game.text;
    p.status = T("Changes are for the next time the game starts.");
    for (const Mod &mod : mods)
        p.rows.push_back(Toggle("mod:" + mod.name, mod.name, mod.on, [&list, said, name = mod.name](int on) { said(list.Turn(name, on != 0)); },
                                game.note ? game.note(mod) : ""));
    if (mods.empty()) p.rows.push_back(Info("none", T("There are no mods yet"), ""));
    if (mods.size() > 1) p.rows.push_back(Link("mods:order", T("Order of the mods")));
    if (game.open_folder) p.rows.push_back(Action("folder", T("Open the mods folder"), game.open_folder));
    return p;
}

}  // namespace rmenu
