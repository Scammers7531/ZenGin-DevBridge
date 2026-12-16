#include "BodyState.hpp"

namespace devbridge::gameplay {

namespace {
struct Entry { int id; std::string_view name; std::string_view category; };
constexpr Entry kEntries[] = {
    {kBsStand, "stand", "idle"}, {kBsWalk, "walk", "locomotion"}, {kBsSneak, "sneak", "locomotion"},
    {kBsRun, "run", "locomotion"}, {kBsSprint, "sprint", "locomotion"}, {kBsSwim, "swim", "water"},
    {kBsCrawl, "crawl", "locomotion"}, {kBsDive, "dive", "water"}, {kBsJump, "jump", "airborne"},
    {kBsClimb, "climb", "climb"}, {kBsFall, "fall", "airborne"}, {kBsSit, "sit", "idle"},
    {kBsLie, "lie", "idle"}, {kBsInventory, "inventory", "interaction"},
    {kBsItemInteract, "item_interact", "interaction"}, {kBsMobInteract, "mob_interact", "interaction"},
    {kBsMobInteractInterrupt, "mob_interact_interrupt", "interaction"}, {kBsTakeItem, "take_item", "interaction"},
    {kBsDropItem, "drop_item", "interaction"}, {kBsThrowItem, "throw_item", "interaction"},
    {kBsPickPocket, "pick_pocket", "interaction"}, {kBsStumble, "stumble", "other"},
    {kBsUnconscious, "unconscious", "incapacitated"}, {kBsDead, "dead", "incapacitated"},
    {kBsAimNear, "aim_near", "aim"}, {kBsAimFar, "aim_far", "aim"}, {kBsHit, "hit", "other"},
    {kBsParade, "parade", "other"}, {kBsCasting, "casting", "magic"}, {kBsPetrified, "petrified", "incapacitated"},
    {kBsControlling, "controlling", "magic"},
};
}  // namespace

BodyStateInfo describeBodyState(int rawId) {
    BodyStateInfo info;
    info.rawId = rawId;
    info.baseId = rawId & kBsOnlyState;
    info.name = "unknown";
    info.category = "other";
    for (const Entry& entry : kEntries) {
        if (entry.id == info.baseId) {
            info.name = entry.name;
            info.category = entry.category;
            break;
        }
    }
    info.interruptable = (rawId & kBsFlagInterruptable) != 0;
    info.freeHands = (rawId & kBsFlagFreeHands) != 0;
    if (rawId & kBsModHidden) info.modifiers.push_back("hidden");
    if (rawId & kBsModDrunk) info.modifiers.push_back("drunk");
    if (rawId & kBsModNuts) info.modifiers.push_back("nuts");
    if (rawId & kBsModBurning) info.modifiers.push_back("burning");
    if (rawId & kBsModControlled) info.modifiers.push_back("controlled");
    if (rawId & kBsModTransformed) info.modifiers.push_back("transformed");
    if (rawId & kBsModControlling) info.modifiers.push_back("controlling");
    return info;
}

bool bodyStateMatchesExpectation(int rawId, std::string_view expectation) {
    return describeBodyState(rawId).name == expectation;
}

}  // namespace devbridge::gameplay
