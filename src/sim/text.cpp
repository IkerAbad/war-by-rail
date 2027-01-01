#include "text.hpp"
#include "data.hpp"
#include <charconv>
#include <unordered_map>

namespace syl {
namespace {
struct Row { std::string_view key, en, es; };              // only texts that are not shown as written
constexpr Row kTexts[] = {
#include "texts.inc"
};
Language current = Language::kEnglish;

std::string_view find(std::string_view s) {
    static const std::unordered_map<std::string_view, const Row*> table = [] { std::unordered_map<std::string_view, const Row*> t; for (const Row& r : kTexts) t.emplace(r.key, &r); return t; }();
    const auto it = table.find(s);
    return it == table.end() ? s : current == Language::kSpanish ? it->second->es : it->second->en;
}
const char* ending(int n) { const int t = n % 100, u = n % 10; return t >= 11 && t <= 13 ? "th" : u == 1 ? "st" : u == 2 ? "nd" : u == 3 ? "rd" : "th"; }
// The number of "3rd Division" or "3.ª División": a number, what follows it, and nothing else.
int number_before(std::string_view s, std::string_view (*rest)(int)) {
    int n = 0; const auto r = std::from_chars(s.data(), s.data() + s.size(), n);
    return r.ec == std::errc{} && n > 0 && s.substr(std::size_t(r.ptr - s.data())) == rest(n) ? n : 0;
}
std::string_view english_rest(int n) { static constexpr std::string_view r[] = {"th Division", "st Division", "nd Division", "rd Division"}; const std::string_view e = ending(n); return r[e == "st" ? 1 : e == "nd" ? 2 : e == "rd" ? 3 : 0]; }
std::string_view spanish_rest(int) { return ".ª División"; }
// A raised division is its name and the town that gave most of its men: "3rd Division «Vallecas»".
std::size_t town_at(std::string_view s) { const auto p = s.find(" «"); return p == std::string_view::npos ? s.size() : p; }
}  // namespace

Language language() { return current; }
std::string tr(std::string_view s) { return std::string(find(s)); }
std::string game_title() { return "War by Rail"; }
std::string nth_division(int n) { return std::to_string(n) + ending(n) + " Division"; }
std::string name_of(std::string_view kept) {
    const std::string_view head = kept.substr(0, town_at(kept)), town = kept.substr(head.size());
    if (const int n = current == Language::kSpanish ? number_before(head, english_rest) : 0) return std::to_string(n) + ".ª División" + std::string(town);
    return tr(head) + std::string(town);
}
std::string kept_name(std::string_view spanish) {
    const std::string_view head = spanish.substr(0, town_at(spanish)), town = spanish.substr(head.size());
    if (const int n = number_before(head, spanish_rest)) return nth_division(n) + std::string(town);
    for (const Row& r : kTexts) if (r.es == head) return std::string(r.en) + std::string(town);
    return std::string(spanish);
}
void set_language(Language l) {
    static std::unordered_map<std::string_view*, std::string_view> original;  // what each table entry said at first
    current = l;
    each_table_text([](std::string_view& s) { s = find(original.emplace(&s, s).first->second); });
}
}  // namespace syl
