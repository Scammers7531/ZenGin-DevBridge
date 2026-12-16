// ZenGin DevBridge — przenośny opis stanu ciała postaci (v0.5.0).
//
// Czysta logika bez nagłówków silnika. Identyfikatory odpowiadają stałym oCNpc::BS_*;
// zgodność jest wymuszana przez static_assert w adapterze (src/Diagnostics.ipp), więc
// kompilacja MSVC wykryje rozbieżność z nagłówkami Gothic API.

#pragma once

#include <string_view>
#include <vector>

namespace devbridge::gameplay {

constexpr int kBsStand = 0, kBsWalk = 1, kBsSneak = 2, kBsRun = 3, kBsSprint = 4, kBsSwim = 5, kBsCrawl = 6,
              kBsDive = 7, kBsJump = 8, kBsClimb = 9, kBsFall = 10, kBsSit = 11, kBsLie = 12,
              kBsInventory = 13, kBsItemInteract = 14, kBsMobInteract = 15, kBsMobInteractInterrupt = 16,
              kBsTakeItem = 17, kBsDropItem = 18, kBsThrowItem = 19, kBsPickPocket = 20, kBsStumble = 21,
              kBsUnconscious = 22, kBsDead = 23, kBsAimNear = 24, kBsAimFar = 25, kBsHit = 26, kBsParade = 27,
              kBsCasting = 28, kBsPetrified = 29, kBsControlling = 30, kBsMax = 31;
constexpr int kBsModHidden = 128, kBsModDrunk = 256, kBsModNuts = 512, kBsModBurning = 1024,
              kBsModControlled = 2048, kBsModTransformed = 4096, kBsModControlling = 8192;
constexpr int kBsFlagInterruptable = 32768, kBsFlagFreeHands = 65536;
constexpr int kBsOnlyState = kBsModHidden - 1;

struct BodyStateInfo {
    int rawId = 0;
    int baseId = 0;                    // rawId & kBsOnlyState
    std::string_view name;             // np. "sneak"; "unknown" poza zakresem
    std::string_view category;         // idle, locomotion, water, airborne, climb, interaction, aim, magic, incapacitated, other
    bool interruptable = false;
    bool freeHands = false;
    std::vector<std::string_view> modifiers;  // hidden, drunk, nuts, burning, controlled, transformed, controlling
};

BodyStateInfo describeBodyState(int rawId);

// Czy stan jest zgodny z oczekiwanym efektem żądania ruchu ("sneak", "jump", "swim", ...).
bool bodyStateMatchesExpectation(int rawId, std::string_view expectation);

}  // namespace devbridge::gameplay
