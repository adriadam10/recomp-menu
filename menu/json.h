// A JSON reader for the one file the menu reads (manifest.h): values as a tree, numbers as doubles.
#pragma once

#include <string>
#include <vector>

namespace rmenu {

struct JsonMember;

struct Json {
    enum Type { Null, Bool, Number, String, Array, Object } type = Null;
    bool boolean = false;
    double number = 0;
    std::string string;
    std::vector<Json> items;                             // Array
    std::vector<JsonMember> members;                     // Object, in the file's order

    const Json &operator[](const std::string &key) const;  // a Null one when it is not there
    std::string Str(const std::string &otherwise = "") const { return type == String ? string : otherwise; }
    double Num(double otherwise = 0) const { return type == Number ? number : otherwise; }
};

struct JsonMember {
    std::string name;
    Json value;
};

// false, with the reason and its line in `error`
bool ParseJson(const std::string &text, Json *out, std::string *error);

}  // namespace rmenu
