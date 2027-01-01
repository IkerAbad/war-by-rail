// The game is written in English; every text shown goes through tr() or "..."_t, which
// return the Spanish one when that language is chosen. Translations: data/es.txt, which may
// be behind: a text without Spanish is shown in English (tools/i18n.py names them).
// A "^word" at the end of a text tells apart two texts that read the same in English and not
// in Spanish; it is never shown.
#pragma once
#include <string>
#include <string_view>

namespace syl {
enum class Language { kSpanish, kEnglish };
Language language();
void set_language(Language l);                             // also rewrites the names in the data tables
std::string tr(std::string_view text);
std::string game_title();
std::string nth_division(int n);                           // as it is kept: always in English
// Names of units and designs are kept in English, as written in the code or typed by the player,
// so that a game reads in either language. name_of says a kept name in the chosen one;
// kept_name goes the other way, for games saved when names were kept in Spanish.
std::string name_of(std::string_view kept);
std::string kept_name(std::string_view spanish);
inline std::string operator""_t(const char* s, std::size_t n) { return tr({s, n}); }
inline std::string operator""_k(const char* s, std::size_t n) { return {s, n}; }   // translated when shown, not when written
}  // namespace syl
