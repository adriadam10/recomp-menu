#include "json.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace rmenu {

const Json &Json::operator[](const std::string &key) const {
    static const Json none;
    for (const auto &[name, value] : members)
        if (name == key) return value;
    return none;
}

namespace {

void AppendUtf8(std::string &out, uint32_t c) {
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) out += {static_cast<char>(0xC0 | c >> 6), static_cast<char>(0x80 | (c & 0x3F))};
    else if (c < 0x10000)
        out += {static_cast<char>(0xE0 | c >> 12), static_cast<char>(0x80 | (c >> 6 & 0x3F)), static_cast<char>(0x80 | (c & 0x3F))};
    else
        out += {static_cast<char>(0xF0 | c >> 18), static_cast<char>(0x80 | (c >> 12 & 0x3F)), static_cast<char>(0x80 | (c >> 6 & 0x3F)),
                static_cast<char>(0x80 | (c & 0x3F))};
}

class Parser {
  public:
    explicit Parser(const std::string &text) : s_(text) {}

    bool Whole(Json *out) {
        if (!Value(out, 0)) return false;
        Space();
        return at_ == s_.size() || Fail("something after the end");
    }
    std::string error;

  private:
    bool Fail(const char *why) {
        if (error.empty()) error = "line " + std::to_string(1 + std::count(s_.begin(), s_.begin() + static_cast<long>(std::min(at_, s_.size())), '\n')) + ": " + why;
        return false;
    }
    void Space() {
        while (at_ < s_.size() && (s_[at_] == ' ' || s_[at_] == '\t' || s_[at_] == '\n' || s_[at_] == '\r')) at_++;
    }
    bool Take(char c) {
        Space();
        if (at_ >= s_.size() || s_[at_] != c) return false;
        at_++;
        return true;
    }
    bool Word(const char *w) {
        const std::string word(w);
        if (s_.compare(at_, word.size(), word)) return Fail("not a value");
        at_ += word.size();
        return true;
    }
    bool Hex(uint32_t *out) {
        if (at_ + 4 > s_.size()) return Fail("a \\u cut short");
        *out = 0;
        for (int i = 0; i < 4; i++) {
            const char c = s_[at_++];
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return Fail("a \\u that is not hexadecimal");
            *out = *out << 4 | static_cast<uint32_t>(d);
        }
        return true;
    }
    bool Text(std::string *out) {  // after the opening quote
        while (at_ < s_.size()) {
            const char c = s_[at_++];
            if (c == '"') return true;
            if (c != '\\') {
                *out += c;
                continue;
            }
            const char e = at_ < s_.size() ? s_[at_++] : 0;
            switch (e) {
            case '"': case '\\': case '/': *out += e; break;
            case 'b': *out += '\b'; break;
            case 'f': *out += '\f'; break;
            case 'n': *out += '\n'; break;
            case 'r': *out += '\r'; break;
            case 't': *out += '\t'; break;
            case 'u': {
                uint32_t u, low;
                if (!Hex(&u)) return false;
                if (u >= 0xD800 && u < 0xDC00 && s_.compare(at_, 2, "\\u") == 0) {
                    at_ += 2;
                    if (!Hex(&low)) return false;
                    u = 0x10000 + ((u - 0xD800) << 10) + (low - 0xDC00);
                }
                AppendUtf8(*out, u);
                break;
            }
            default: return Fail("an unknown escape");
            }
        }
        return Fail("a text without its end");
    }
    bool Value(Json *out, int depth) {
        if (depth > 64) return Fail("too deep");
        Space();
        if (at_ >= s_.size()) return Fail("the file ends too soon");
        const char c = s_[at_];
        if (c == '{') {
            at_++;
            out->type = Json::Object;
            if (Take('}')) return true;
            do {
                JsonMember m;
                if (!Take('"')) return Fail("a name was expected");
                if (!Text(&m.name)) return false;
                if (!Take(':')) return Fail("a : was expected");
                if (!Value(&m.value, depth + 1)) return false;
                out->members.push_back(std::move(m));
            } while (Take(','));
            return Take('}') || Fail("a , or } was expected");
        }
        if (c == '[') {
            at_++;
            out->type = Json::Array;
            if (Take(']')) return true;
            do {
                out->items.emplace_back();
                if (!Value(&out->items.back(), depth + 1)) return false;
            } while (Take(','));
            return Take(']') || Fail("a , or ] was expected");
        }
        if (c == '"') {
            at_++;
            out->type = Json::String;
            return Text(&out->string);
        }
        if (c == 't' || c == 'f') {
            out->type = Json::Bool, out->boolean = c == 't';
            return Word(c == 't' ? "true" : "false");
        }
        if (c == 'n') return Word("null");
        const char *from = s_.c_str() + at_;
        char *end = nullptr;
        out->type = Json::Number, out->number = std::strtod(from, &end);
        if (end == from) return Fail("not a value");
        at_ += static_cast<size_t>(end - from);
        return true;
    }

    const std::string &s_;
    size_t at_ = 0;
};

}  // namespace

bool ParseJson(const std::string &text, Json *out, std::string *error) {
    *out = Json();
    Parser p(text);
    if (p.Whole(out)) return true;
    if (error) *error = p.error;
    return false;
}

}  // namespace rmenu
