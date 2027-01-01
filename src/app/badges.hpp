// The badge in the corner of a card: the flag of a country or the emblem of a corps.
// What each one is, from when to when, and its source: docs/BADGES.md, with the same keys.
// The drawings are in data/ui/badges.png, painted by tools/badges.py in the order of this list.
#pragma once
#include <chrono>
#include <cstdint>
#include <string_view>
#include "../sim/data.hpp"
#include "../sim/formation.hpp"

namespace syl {

enum class Badge : std::uint8_t {
    kNone,
    // Madrid, November 1936
    kSpainRepublic, kSpainNational, kSpainNationalEagle, kGermanyCross, kGermanyTricolour, kItalyArms, kItalyPlain,
    kSovietUnion, kPortugal, kFrance, kMexico,
    kLegion, kRegulares, kIfni, kRequete, kFalange, kCntFai, kPoum, kPce, kPsoe, kInternational,
    kAsalto, kGuardiaCivil, kCarabineros, kEuzkadi, kCatalonia,
    // the other countries, and the bodies
    kMorocco, kMoroccoSpanish, kIreland, kUnitedKingdom, kUnitedStates, kCanada, kPoland, kCzechoslovakia, kBelgium, kNetherlands, kLuxembourg,
    kNorway, kDenmark, kSweden, kFinland, kSwitzerland, kAustria, kHungary, kYugoslavia, kBulgaria, kRomania, kGreece, kTurkey, kAlbania,
    kEstonia, kLatvia, kLithuania, kCuba, kArgentina, kChina, kPhilippines, kCostaRica, kAustralia, kNewZealand, kPanama, kJapan,
    kBolivia, kParaguay, kElSalvador, kVatican, kNonIntervention, kLeague, kRedCross,
    kBadges
};

using Day = std::chrono::year_month_day;

// One key and one day give one drawing, or none. The side only matters where a people fought under two flags
// (germany, italy), where the two sides flew their own (spain) or where a corps ended on two dates.
// A state by itself, like a German warship on patrol, is asked for as the side it helped.
Badge badge(std::string_view key, Side side, Day day);

// One badge for a card: its country if it came from abroad, or else its corps. An ordinary Spanish unit has none.
Badge badge_of(const Formation& f, Side side, Day day);

// Where a drawing is in the picture, its dark edge included. Small: 16 x 10 pixels, drawn one by one; middle: 32 x 20;
// large: 96 x 60, with the true proportions of the flag and its arms. Use the one nearest to the size on the screen.
enum class BadgeSize : std::uint8_t { kSmall, kMiddle, kLarge };
struct BadgeCell { int x = 0, y = 0, w = 0, h = 0; };
constexpr int kBadgeColumns = 7, kBadgeStepX = 138, kBadgeStepY = 64;
constexpr int kBadgeSheetW = kBadgeColumns * kBadgeStepX, kBadgeSheetH = (int(Badge::kBadges) - 1 + kBadgeColumns - 1) / kBadgeColumns * kBadgeStepY;
BadgeCell badge_cell(Badge b, BadgeSize s);

}  // namespace syl
