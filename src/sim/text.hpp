// The game is written in Spanish; every text shown goes through tr() or "..."_t, which
// return the English one when that language is chosen. Translations: data/en.txt.
#pragma once
#include <string>
#include <string_view>

namespace syl {
enum class Language { kSpanish, kEnglish };
Language language();
void set_language(Language l);                             // also rewrites the names in the data tables
std::string tr(std::string_view spanish);
std::string game_title();
std::string nth_division(int n);
inline std::string operator""_t(const char* s, std::size_t n) { return tr({s, n}); }
}  // namespace syl
