// The menu's words in the player's language. The English text is its own key: T("Settings") gives "Ajustes" in Spanish, and
// the English itself where a language has no translation. A recomp adds the words of its game (the labels of its
// recomplauncher.json, its own rows) with AddPhrases.
#pragma once

#include <cstddef>
#include <string>

namespace rmenu {

enum class Lang { En, Es, Fr, De, It };
constexpr int kLangs = 5;

struct Phrase {
    const char *text[kLangs];  // by Lang
};

void AddPhrases(const Phrase *phrases, size_t count);  // kept by reference: a static table
template <size_t N> void AddPhrases(const Phrase (&phrases)[N]) { AddPhrases(phrases, N); }
void SetLang(Lang lang);
Lang CurrentLang();
Lang LangFromCode(const std::string &code);  // "es", "es_ES"...; English for one there is no translation to
std::string T(const std::string &english);
// T with {} replaced: T("Update to {}", "1.1.0")
std::string T(const std::string &english, const std::string &value);
// "today, 18:42", "yesterday, 9:05" or "27/10/2026, 19:04" for a time (seconds since 1970) seen from another
std::string When(long long time, long long now);

}  // namespace rmenu
