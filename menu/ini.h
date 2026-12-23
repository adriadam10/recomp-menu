// The recomp's settings file, key=value lines: what the menu does not know in it (comments, other keys, their order)
// stays as it was.
#pragma once

#include <string>
#include <vector>

namespace rmenu {

class Ini {
  public:
    explicit Ini(std::string path) : path_(std::move(path)) { Load(); }
    void Load();  // again, after something else wrote it
    std::string Get(const std::string &key, const std::string &otherwise = "") const;
    bool Has(const std::string &key) const { return Find(key) != nullptr; }
    bool Set(const std::string &key, const std::string &value);  // written at once; false: it could not be
    const std::string &Path() const { return path_; }

  private:
    const std::string *Find(const std::string &key) const;
    std::string path_;
    std::vector<std::string> lines_;
};

}  // namespace rmenu
