#include "badges.hpp"
#include <algorithm>

namespace syl {
namespace {
using namespace std::chrono_literals;
constexpr Day kAlways = 1900y / 1 / 1, kNever = 2000y / 1 / 1;
enum Who : std::uint8_t { kRed, kBlue, kBoth };             // as in Side, and one more
struct Row { std::string_view key; Badge badge; Who who = kBoth; Day first = kAlways, after = kNever; };   // from the first day to the one before `after`

// The dates of docs/BADGES.md. A key that is there and not here has no drawing, because nobody has found what it was like:
// mehal_la, estat_catala, ugt, jsu, izquierda_republicana, guardia_republicana, nicaragua, guatemala.
// The badge of a militia goes when its unit gets a number in the army, a day of each unit: the unit then stops carrying the key.
constexpr Row kRows[] = {
    {"spain", Badge::kSpainRepublic, kRed},
    {"spain", Badge::kSpainNational, kBlue, 1936y / 8 / 29, 1938y / 2 / 2},        // no common flag before
    {"spain", Badge::kSpainNationalEagle, kBlue, 1938y / 2 / 2},
    {"germany", Badge::kGermanyTricolour, kRed}, {"germany", Badge::kGermanyCross, kBlue},
    {"italy", Badge::kItalyPlain, kRed}, {"italy", Badge::kItalyArms, kBlue},
    {"soviet_union", Badge::kSovietUnion, kRed},                                   // never for the White Russians of the other side
    {"portugal", Badge::kPortugal}, {"france", Badge::kFrance}, {"mexico", Badge::kMexico},
    {"legion", Badge::kLegion}, {"regulares", Badge::kRegulares}, {"ifni", Badge::kIfni},
    {"requete", Badge::kRequete}, {"falange", Badge::kFalange},
    {"cnt_fai", Badge::kCntFai}, {"poum", Badge::kPoum}, {"pce", Badge::kPce}, {"psoe", Badge::kPsoe},
    {"international", Badge::kInternational, kBoth, 1936y / 10 / 1, 1938y / 9 / 22},
    {"asalto", Badge::kAsalto, kRed, kAlways, 1936y / 12 / 28}, {"asalto", Badge::kAsalto, kBlue},
    {"guardia_civil", Badge::kGuardiaCivil, kRed, kAlways, 1936y / 8 / 30}, {"guardia_civil", Badge::kGuardiaCivil, kBlue},
    {"carabineros", Badge::kCarabineros},
    {"euzkadi", Badge::kEuzkadi, kBoth, 1936y / 10 / 21}, {"catalonia", Badge::kCatalonia},
    {"morocco", Badge::kMorocco}, {"tangier", Badge::kMorocco}, {"morocco_spanish", Badge::kMoroccoSpanish, kBoth, 1937y / 1 / 7},
    {"ireland", Badge::kIreland}, {"united_kingdom", Badge::kUnitedKingdom}, {"united_states", Badge::kUnitedStates}, {"canada", Badge::kCanada},
    {"poland", Badge::kPoland}, {"czechoslovakia", Badge::kCzechoslovakia}, {"belgium", Badge::kBelgium}, {"netherlands", Badge::kNetherlands},
    {"luxembourg", Badge::kLuxembourg}, {"norway", Badge::kNorway}, {"denmark", Badge::kDenmark}, {"sweden", Badge::kSweden},
    {"finland", Badge::kFinland}, {"switzerland", Badge::kSwitzerland}, {"austria", Badge::kAustria}, {"hungary", Badge::kHungary},
    {"yugoslavia", Badge::kYugoslavia}, {"bulgaria", Badge::kBulgaria}, {"romania", Badge::kRomania}, {"greece", Badge::kGreece},
    {"turkey", Badge::kTurkey}, {"albania", Badge::kAlbania}, {"estonia", Badge::kEstonia}, {"latvia", Badge::kLatvia},
    {"lithuania", Badge::kLithuania}, {"cuba", Badge::kCuba}, {"argentina", Badge::kArgentina}, {"china", Badge::kChina},
    {"philippines", Badge::kPhilippines}, {"costa_rica", Badge::kCostaRica}, {"australia", Badge::kAustralia}, {"new_zealand", Badge::kNewZealand},
    {"panama", Badge::kPanama}, {"japan", Badge::kJapan}, {"bolivia", Badge::kBolivia}, {"paraguay", Badge::kParaguay},
    {"el_salvador", Badge::kElSalvador}, {"vatican", Badge::kVatican}, {"non_intervention", Badge::kNonIntervention, kBoth, 1937y / 4 / 20},
    {"league", Badge::kLeague}, {"red_cross", Badge::kRedCross},
};
}  // namespace

Badge badge(std::string_view key, Side side, Day day) {
    const auto r = std::find_if(std::begin(kRows), std::end(kRows), [&](const Row& q) { return q.key == key && (q.who == kBoth || int(q.who) == int(side)) && day >= q.first && day < q.after; });
    return r == std::end(kRows) ? Badge::kNone : r->badge;
}

Badge badge_of(const Formation& f, Side side, Day day) {
    const Badge abroad = f.country == "spain" ? Badge::kNone : badge(f.country, side, day);
    return abroad != Badge::kNone ? abroad : badge(f.corps, side, day);
}

BadgeCell badge_cell(Badge b, BadgeSize s) {
    if (b == Badge::kNone || b >= Badge::kBadges) return {};
    const int i = int(b) - 1, x = i % kBadgeColumns * kBadgeStepX + 1, y = i / kBadgeColumns * kBadgeStepY + 1;
    switch (s) { case BadgeSize::kLarge: return {x, y, 98, 62}; case BadgeSize::kMiddle: return {x + 100, y, 34, 22}; default: return {x + 100, y + 24, 18, 12}; }
}
}  // namespace syl
