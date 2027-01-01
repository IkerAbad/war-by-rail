// What a unit is, as data and never read from its name: size, number, where it comes from and its
// corps. Shared by the rules of the Madrid front (src/sim) and the engine (src/engine).
// What no source says stays pending, and the counter shows no mark for it.
#pragma once
#include <cstdint>
#include <string>

namespace syl {

// From smallest to largest. Saved as a number: only add at the end.
enum class Echelon : std::uint8_t { kPending, kCompany, kBattalion, kRegiment, kBrigade, kDivision, kCorps, kArmy, kEchelons };

constexpr std::int32_t kNoNumber = -1;                     // it is known to have none; 0 is not knowing

struct Formation {
    Echelon size = Echelon::kPending;
    std::int32_t number = 0;                               // 0: pending; kNoNumber: it has none
    bool roman = false;                                    // written XI, not 11
    std::string country{}, corps{};                        // keys of open lists ([a-z0-9_-]); empty: pending. corps "none": an ordinary unit
    bool valid() const;
    template <class A> void fields(A& a) { a(size, number, roman, country, corps); }
};

std::string numeral(const Formation& f);                   // "11", "XI" or nothing
Formation formation_from_name(const std::string& name);    // only for games saved before units kept this

}  // namespace syl
