#include "text.hpp"
#include "data.hpp"
#include <unordered_map>

namespace syl {
namespace {
struct Pair { std::string_view es, en; };
constexpr Pair kEnglish[] = {
#include "english.inc"
};
Language current = Language::kSpanish;

std::string_view find(std::string_view s) {
    static const std::unordered_map<std::string_view, std::string_view> table = [] { std::unordered_map<std::string_view, std::string_view> t; for (const Pair& p : kEnglish) t.emplace(p.es, p.en); return t; }();
    const auto it = current == Language::kEnglish ? table.find(s) : table.end();
    return it == table.end() ? s : it->second;
}
}  // namespace

Language language() { return current; }
std::string tr(std::string_view s) { return std::string(find(s)); }
std::string game_title() { return current == Language::kEnglish ? "Rear Echelon" : "Retaguardia"; }
std::string nth_division(int n) {
    if (current == Language::kSpanish) return std::to_string(n) + ".ª División";
    const int t = n % 100, u = n % 10; const char* end = t >= 11 && t <= 13 ? "th" : u == 1 ? "st" : u == 2 ? "nd" : u == 3 ? "rd" : "th";
    return std::to_string(n) + end + " Division";
}
void set_language(Language l) {
    static std::unordered_map<std::string_view*, std::string_view> spanish;  // what each table entry said at first
    current = l;
    each_table_text([](std::string_view& s) { s = find(spanish.emplace(&s, s).first->second); });
}
}  // namespace syl
