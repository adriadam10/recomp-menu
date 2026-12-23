#include "ini.h"

#include <filesystem>
#include <fstream>

namespace rmenu {
namespace fs = std::filesystem;
namespace {

fs::path Utf8Path(const std::string &s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string Trim(const std::string &s) {
    const size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

std::string KeyOf(const std::string &line) {
    const size_t eq = line.find('=');
    return eq == std::string::npos || line[0] == '#' || line[0] == ';' ? "" : Trim(line.substr(0, eq));
}

}  // namespace

void Ini::Load() {
    lines_.clear();
    std::ifstream f(Utf8Path(path_));
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines_.push_back(line);
    }
}

const std::string *Ini::Find(const std::string &key) const {
    for (const std::string &line : lines_)
        if (KeyOf(line) == key) return &line;
    return nullptr;
}

std::string Ini::Get(const std::string &key, const std::string &otherwise) const {
    const std::string *line = Find(key);
    return line ? Trim(line->substr(line->find('=') + 1)) : otherwise;
}

bool Ini::Set(const std::string &key, const std::string &value) {
    Load();  // (something else may have written it since)
    const std::string line = key + "=" + value;
    if (const std::string *old = Find(key)) *const_cast<std::string *>(old) = line;
    else lines_.push_back(line);
    // whole beside it, then in its place: a full disk leaves the old one
    const fs::path to = Utf8Path(path_), part = Utf8Path(path_ + ".part");
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    {
        std::ofstream f(part, std::ios::binary);
        for (const std::string &l : lines_) f << l << "\n";
        if (!f.flush()) return false;
    }
    fs::rename(part, to, ec);
    return !ec;
}

}  // namespace rmenu
