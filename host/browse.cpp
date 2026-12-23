#include "browse.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <tuple>

#include "../menu/words.h"

namespace rmenu {
namespace fs = std::filesystem;
namespace {

constexpr size_t kMost = 2000;  // entries of a folder that are listed

std::string Lower(std::string s) {
    for (char &c : s) c = static_cast<char>(SDL_tolower(static_cast<unsigned char>(c)));
    return s;
}

// where a copy may be besides the player's folder: cards and drives, as Linux desktops and SteamOS mount them
std::vector<std::pair<std::string, fs::path>> Places() {
    std::vector<std::pair<std::string, fs::path>> out;
    if (const char *home = SDL_GetUserFolder(SDL_FOLDER_HOME)) out.emplace_back(Utf8(FromUtf8(home).parent_path().filename()), FromUtf8(home));
    std::error_code ec;
#ifdef _WIN32
    for (char d = 'A'; d <= 'Z'; d++)
        if (const fs::path drive = std::string(1, d) + ":\\"; fs::exists(drive, ec)) out.emplace_back(Utf8(drive), drive);
#else
    for (const char *root : {"/run/media", "/media"})
        for (fs::directory_iterator user(root, ec), end; !ec && user != end; user.increment(ec)) {
            std::error_code in;
            for (fs::directory_iterator drive(user->path(), in); !in && drive != end; drive.increment(in))
                if (drive->is_directory(in)) out.emplace_back(Utf8(drive->path().filename()), drive->path());
        }
    out.emplace_back("/", "/");
#endif
    return out;
}

}  // namespace

std::string Utf8(const fs::path &p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}
fs::path FromUtf8(const std::string &s) { return fs::path(std::u8string(s.begin(), s.end())); }

Browser::Browser(std::vector<std::string> extensions, std::function<void(const std::string &)> chosen)
    : extensions_(std::move(extensions)), chosen_(std::move(chosen)) {
    for (std::string &e : extensions_) e = "." + Lower(e);
}

void Browser::Go(const fs::path &folder) {
    std::error_code ec;
    if (places_.empty()) places_ = Places();
    at_ = fs::is_directory(folder, ec) ? folder : places_.front().second;
    entries_.clear();
    fs::directory_iterator it(at_, fs::directory_options::skip_permission_denied, ec);
    readable_ = !ec;
    for (; !ec && it != fs::directory_iterator() && entries_.size() < kMost; it.increment(ec)) {
        std::error_code own;
        const std::string name = Utf8(it->path().filename());
        const bool is_folder = it->is_directory(own);
        if (name.empty() || name[0] == '.') continue;
        if (!is_folder && !extensions_.empty() &&
            std::find(extensions_.begin(), extensions_.end(), Lower(Utf8(it->path().extension()))) == extensions_.end())
            continue;
        entries_.push_back({it->path(), name, is_folder});
    }
    std::sort(entries_.begin(), entries_.end(), [](const Entry &a, const Entry &b) {
        return std::make_tuple(!a.folder, Lower(a.name)) < std::make_tuple(!b.folder, Lower(b.name));
    });
}

Page Browser::AsPage(const std::string &title) {
    Page p;
    p.title = title, p.text = Utf8(at_);
    if (at_.has_relative_path()) p.rows.push_back(Action("up:" + p.text, T("Up one folder"), [this, up = at_.parent_path()] { Go(up); }));
    for (const Entry &e : entries_) {
        const std::string path = Utf8(e.path);
        Row r = Action(path, e.name, [this, folder = e.folder, path] {
            if (folder) Go(FromUtf8(path));
            else chosen_(path);
        });
        if (e.folder) r.value = "/";
        else r.news = true;
        p.rows.push_back(std::move(r));
    }
    if (entries_.empty()) p.status = T(readable_ ? "Nothing here that can be chosen" : "This folder cannot be read");
    if (places_.size() > 1) p.rows.push_back(Section(""));
    for (const auto &[name, path] : places_)
        if (path != at_) p.rows.push_back(Action("place:" + Utf8(path), name, [this, to = path] { Go(to); }));
    return p;
}

}  // namespace rmenu
