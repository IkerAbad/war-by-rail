// The badges of docs/BADGES.md: each key and day gives its drawing, and the picture holds them all.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../src/app/badges.hpp"

using namespace syl; using namespace std::chrono_literals;
static int failures = 0;
static void check(bool ok, const char* what) { if (!ok) ++failures, std::printf("FAILED: %s\n", what); }

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    const Day madrid = 1936y / 11 / 7;
    struct Case { const char* key; Side side; Day day; Badge want; };
    const Case cases[] = {
        {"spain", kNational, 1936y / 8 / 28, Badge::kNone}, {"spain", kNational, 1936y / 8 / 29, Badge::kSpainNational},
        {"spain", kNational, 1938y / 2 / 1, Badge::kSpainNational}, {"spain", kNational, 1938y / 2 / 2, Badge::kSpainNationalEagle},
        {"spain", kRepublic, 1936y / 7 / 17, Badge::kSpainRepublic}, {"spain", kRepublic, 1939y / 4 / 1, Badge::kSpainRepublic},
        {"germany", kNational, madrid, Badge::kGermanyCross}, {"germany", kRepublic, madrid, Badge::kGermanyTricolour},
        {"italy", kNational, madrid, Badge::kItalyArms}, {"italy", kRepublic, madrid, Badge::kItalyPlain},
        {"soviet_union", kRepublic, madrid, Badge::kSovietUnion}, {"soviet_union", kNational, madrid, Badge::kNone},
        {"international", kRepublic, 1936y / 9 / 30, Badge::kNone}, {"international", kRepublic, madrid, Badge::kInternational}, {"international", kRepublic, 1938y / 9 / 22, Badge::kNone},
        {"asalto", kRepublic, 1936y / 12 / 27, Badge::kAsalto}, {"asalto", kRepublic, 1936y / 12 / 28, Badge::kNone}, {"asalto", kNational, 1939y / 4 / 1, Badge::kAsalto},
        {"guardia_civil", kRepublic, 1936y / 8 / 29, Badge::kGuardiaCivil}, {"guardia_civil", kRepublic, 1936y / 8 / 30, Badge::kNone}, {"guardia_civil", kNational, madrid, Badge::kGuardiaCivil},
        {"euzkadi", kRepublic, 1936y / 10 / 20, Badge::kNone}, {"euzkadi", kRepublic, 1936y / 10 / 21, Badge::kEuzkadi},
        {"requete", kNational, 1939y / 4 / 1, Badge::kRequete}, {"falange", kNational, 1939y / 4 / 1, Badge::kFalange},
        {"morocco_spanish", kNational, 1937y / 1 / 6, Badge::kNone}, {"morocco_spanish", kNational, 1937y / 1 / 7, Badge::kMoroccoSpanish}, {"non_intervention", kRepublic, 1937y / 4 / 19, Badge::kNone},
        {"", kRepublic, madrid, Badge::kNone}, {"none", kRepublic, madrid, Badge::kNone}, {"nowhere", kRepublic, madrid, Badge::kNone},
    };
    for (const Case& c : cases) check(badge(c.key, c.side, c.day) == c.want, c.key);

    // one badge a card: the country of who came from abroad, or else the corps
    const auto unit = [](const char* country, const char* corps) { Formation f; f.country = country; f.corps = corps; return f; };
    check(badge_of(unit("spain", "none"), kRepublic, madrid) == Badge::kNone, "an ordinary unit has none");
    check(badge_of(unit("", ""), kNational, madrid) == Badge::kNone, "what is pending has none");
    check(badge_of(unit("spain", "legion"), kNational, madrid) == Badge::kLegion, "a Spanish corps shows its emblem");
    check(badge_of(unit("france", "international"), kRepublic, madrid) == Badge::kFrance, "a battalion of one nation shows its country");
    check(badge_of(unit("", "international"), kRepublic, madrid) == Badge::kInternational, "one of many nations shows the star");
    check(badge_of(unit("soviet_union", "requete"), kNational, madrid) == Badge::kRequete, "White Russians show their unit");

    // every key of the list has a drawing on some day, but for those nobody has found
    std::ifstream list(root + "/docs/BADGES.md"); const std::string text{std::istreambuf_iterator<char>(list), {}};
    const std::string bare = " mehal_la estat_catala ugt jsu izquierda_republicana guardia_republicana nicaragua guatemala "; int keys = 0; std::vector<bool> used(std::size_t(Badge::kBadges));
    for (const char* head : {"- **Country:** `", "- **Corps:** `", "- **Bodies:** `"}) {
        const auto a = text.find(head); check(a != text.npos, head); if (a == text.npos) continue;
        const auto from = a + std::string(head).size(); std::string word;
        for (char c : text.substr(from, text.find('`', from) - from) + " ") {
            if (c != ' ') { word += c; continue; }
            bool any = false;
            for (Side s : {kRepublic, kNational}) for (Day d : {1936y / 7 / 17, madrid, 1937y / 6 / 1, 1938y / 12 / 1}) { const Badge b = badge(word, s, d); any |= b != Badge::kNone; used[std::size_t(b)] = true; }
            check(any == (bare.find(" " + word + " ") == bare.npos), word.c_str()); word.clear(); ++keys;
        }
    }
    check(keys == 74, "74 keys in docs/BADGES.md");
    for (std::size_t i = 1; i < used.size(); ++i) check(used[i], "a drawing that no key uses");

    std::ifstream png(root + "/data/ui/badges.png", std::ios::binary); unsigned char h[24] = {}; png.read(reinterpret_cast<char*>(h), 24);
    const auto be = [&](int i) { return h[i] << 24 | h[i + 1] << 16 | h[i + 2] << 8 | h[i + 3]; };
    check(be(16) == kBadgeSheetW && be(20) == kBadgeSheetH, "data/ui/badges.png is as big as the list asks: run tools/badges.py");
    const BadgeCell last = badge_cell(Badge(int(Badge::kBadges) - 1), BadgeSize::kLarge); check(last.x + last.w <= kBadgeSheetW && last.y + last.h <= kBadgeSheetH, "the last one is inside");
    std::printf("badges: %d keys, %d drawings, %d failures\n", keys, int(Badge::kBadges) - 1, failures);
    return failures != 0;
}
