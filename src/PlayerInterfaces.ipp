// v1.1.0: the windows a player opens, and the single actions that used to need a keyboard.
//
// Every state change here follows the engine's own key handler, and its response is sent only
// after the effect was observed. The engine functions and their order were read from the handlers
// of Gothic II: Night of the Raven 2.6 (the only supported executable):
//   oCAIHuman::StandActions -> oCNpc::OpenDeadNpc, oCNpcContainer::HandleEvent,
//   oCItemContainer::HandleEvent, oCDocumentManager::HandleEvent, oCAIHuman::CheckActiveSpells,
//   oCAIHuman::FightMelee.

// ---------------------------------------------------------------------------------------------
// Confirmed operations: one request, answered when its effect is visible or its time is over.

struct PendingConfirmation {
    bool active = false;
    std::string id;
    std::string command;
    std::uint64_t requestDeadlineMs = 0;
    std::uint64_t startedMs = 0;
    std::uint64_t limitMs = 0;
    zCWorld* world = nullptr;
    // Fills the result and returns true when the outcome is final.
    std::function<bool(json&)> poll;
};
PendingConfirmation pendingConfirmation;

void beginConfirmation(std::uint64_t limitMs, std::function<bool(json&)> poll) {
    PendingConfirmation operation;
    operation.active = true;
    operation.id = requestState.id;
    operation.command = requestState.command;
    operation.requestDeadlineMs = requestState.deadlineMs;
    operation.startedMs = unixTimeMs();
    operation.limitMs = limitMs;
    operation.world = currentWorld();
    operation.poll = std::move(poll);
    pendingConfirmation = std::move(operation);
}

void finishConfirmation(json result) {
    const PendingConfirmation finished = std::move(pendingConfirmation);
    pendingConfirmation = PendingConfirmation{};
    result["elapsed_ms"] = unixTimeMs() - finished.startedMs;
    json event = result;
    event["command"] = finished.command;
    event["request_id"] = finished.id;
    event.erase("items");
    event.erase("documents");
    appendRuntimeEvent(result.value("ok", false) ? "interface.confirmed" : "interface.unconfirmed", std::move(event));
    queueResponse(std::move(result), finished.id, finished.command);
}

void processPendingConfirmation() {
    if (!pendingConfirmation.active) return;
    json result = json::object();
    try {
        if (currentWorld() != pendingConfirmation.world) {
            finishConfirmation({{"ok", false}, {"error_code", "world_changed"}, {"result_confirmed", false},
                {"error", "the world changed before the effect was confirmed"}});
            return;
        }
        if (pendingConfirmation.poll(result)) {
            if (!result.contains("ok")) result["ok"] = true;
            finishConfirmation(std::move(result));
            return;
        }
        checkRequestControl(pendingConfirmation.id, pendingConfirmation.requestDeadlineMs);
    } catch (const BridgeError& error) {
        // The engine has already received the action. The caller must read the state again.
        result["ok"] = false;
        result["error_code"] = error.code;
        result["error"] = error.what();
        result["action_submitted"] = true;
        result["result_confirmed"] = false;
        finishConfirmation(std::move(result));
        return;
    }
    if (unixTimeMs() - pendingConfirmation.startedMs < pendingConfirmation.limitMs) return;
    result["ok"] = false;
    result["error_code"] = "operation_unconfirmed";
    result["error"] = "the engine accepted the action, but its effect was not observed in time";
    result["action_submitted"] = true;
    result["result_confirmed"] = false;
    finishConfirmation(std::move(result));
}

// ---------------------------------------------------------------------------------------------
// Shared checks

void requireNoPlayerOperation() {
    if (pendingPlayerControl.active || pendingDialogueAdvance.active || pendingNpcInteraction.active ||
        pendingVobInteraction.active || pendingCombatController.active || pendingCombatAction.active ||
        pendingMonitor.active || pendingConfirmation.active)
        fail("operation_busy", "another player action, interaction or controller is active");
}

// A living hero in a running world. Open windows and documents are allowed here, because the
// commands of this file are the way out of them.
void requirePresentPlayer(oCNpc*& player, zCWorld*& world) {
    world = currentWorld();
    player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (!gameMan || !gameMan->IsGameRunning() || !world || !player)
        fail("game_state_blocked", "this command requires an active game, world, and player");
    if (player->IsDead() || player->IsUnconscious()) fail("player_unavailable", "player is dead or unconscious");
    if (ogame->inLoadSaveGame || ogame->inLevelChange || ogame->IsOnPause() || ogame->pause_screen || activeMenu())
        fail("game_state_blocked", "close the menu or wait for the transition to end");
}

// The engine allows interactions only from its standing animation without a drawn weapon.
void requireStandingPlayer(oCNpc* player) {
    requireSheathedWeapon(player);
    oCAniCtrl_Human* controller = player->GetAnictrl();
    if (!controller || !controller->IsStanding())
        fail("player_busy", "the hero is not standing still");
}

const char* walkModeName(int mode) {
    switch (mode) {
    case ANI_WALKMODE_RUN: return "run";
    case ANI_WALKMODE_WALK: return "walk";
    case ANI_WALKMODE_SNEAK: return "sneak";
    case ANI_WALKMODE_WATER: return "water";
    case ANI_WALKMODE_SWIM: return "swim";
    case ANI_WALKMODE_DIVE: return "dive";
    default: return "unknown";
    }
}

struct ContainerView {
    std::string kind;
    oCItemContainer* container = nullptr;
    oCNpc* owner = nullptr;            // a body, or the victim of an open theft window
    oCMobContainer* chest = nullptr;
};

// The window that oCNpc::OpenDeadNpc creates and oCNpc::CloseDeadNpc destroys. The pinned
// headers name only the neighbouring static oCNpc::stealcontainer (0x00AB27DC).
oCNpcContainer* corpseContainer() {
    return *reinterpret_cast<oCNpcContainer**>(0x00AB27E0);
}

ContainerView activeContainer(oCNpc* player) {
    ContainerView view;
    if (!player) return view;
    if (oCNpcContainer* body = corpseContainer(); body && body->IsOpen() && body->GetOwner()) {
        view.container = body;
        view.owner = body->GetOwner();
        view.kind = view.owner->IsDead() ? "corpse" : "unconscious";
        return view;
    }
    if (oCNpc::stealcontainer && oCNpc::stealcontainer->IsOpen() && oCNpc::stealcontainer->GetOwner()) {
        view.container = oCNpc::stealcontainer;
        view.owner = oCNpc::stealcontainer->GetOwner();
        view.kind = "steal";
        return view;
    }
    oCMobInter* mob = player->GetInteractMob();
    if (mob && classIsOrDerives(mob, oCMobContainer::classDef)) {
        auto* chest = static_cast<oCMobContainer*>(mob);
        if (chest->items && chest->items->IsOpen()) {
            view.container = chest->items;
            view.chest = chest;
            view.kind = "chest";
            return view;
        }
    }
    if (player->inventory2.IsOpen()) {
        view.container = &player->inventory2;
        view.kind = "inventory";
    }
    return view;
}

oCItem* findContainerItem(const ContainerView& view, int instanceId, const std::string& nameId) {
    zCListSort<oCItem>* node = view.container ? view.container->GetContents() : nullptr;
    for (int count = 0; node && count < 4096; ++count, node = node->next)
        if (node->data && node->data->instanz == instanceId &&
            (nameId.empty() || transcode(node->data->nameID.ToChar(), 1250, CP_UTF8) == nameId)) return node->data;
    return nullptr;
}

// The key handlers end an interaction by asking the object for the previous state.
void stepBackFromMob(oCMobInter* mob, oCNpc* player) {
    zCEventManager* events = mob ? mob->GetEM() : nullptr;
    if (!events) return;
    auto* message = zNEW(oCMobMsg(oCMobMsg::EV_STARTSTATECHANGE, player));
    message->from = mob->GetState();
    message->to = message->from - 1;
    events->OnMessage(message, player);
}

bool playerControlAvailable(oCNpc* player) {
    return player && !player->IsMovLock() && player->GetBodyState() != BS_INVENTORY;
}

// ---------------------------------------------------------------------------------------------
// Items

std::string daedalusSymbolName(int index) {
    if (!parser || index <= 0 || index >= parser->symtab.GetNumInList()) return {};
    zCPar_Symbol* symbol = parser->GetSymbol(index);
    return symbol ? transcode(symbol->name.ToChar(), 1250, CP_UTF8) : std::string{};
}

const char* itemCategoryName(int mainFlag) {
    if (mainFlag & ITM_CAT_NF) return "melee_weapon";
    if (mainFlag & ITM_CAT_FF) return "ranged_weapon";
    if (mainFlag & ITM_CAT_MUN) return "ammunition";
    if (mainFlag & ITM_CAT_ARMOR) return "armor";
    if (mainFlag & ITM_CAT_FOOD) return "food";
    if (mainFlag & ITM_CAT_DOCS) return "document";
    if (mainFlag & ITM_CAT_POTION) return "potion";
    if (mainFlag & ITM_CAT_LIGHT) return "light";
    if (mainFlag & ITM_CAT_RUNE) return "rune_or_scroll";
    if (mainFlag & ITM_CAT_MAGIC) return "magic";
    return "other";
}

const std::pair<const char*, int>* damageTypes(std::size_t& count) {
    static const std::pair<const char*, int> types[] = {
        {"barrier", oEDamageIndex_Barrier}, {"blunt", oEDamageIndex_Blunt}, {"edge", oEDamageIndex_Edge},
        {"fire", oEDamageIndex_Fire}, {"fly", oEDamageIndex_Fly}, {"magic", oEDamageIndex_Magic},
        {"point", oEDamageIndex_Point}, {"fall", oEDamageIndex_Fall}};
    count = std::size(types);
    return types;
}

json damageTable(const int* values) {
    std::size_t count = 0;
    const auto* types = damageTypes(count);
    json table = json::object();
    for (std::size_t i = 0; i < count; ++i) table[types[i].first] = values[types[i].second];
    return table;
}

std::string attributeName(int id) {
    static const char* names[] = {"hitpoints", "hitpoints_max", "mana", "mana_max", "strength", "dexterity",
        "regenerate_hp", "regenerate_mana"};
    return id >= 0 && id < static_cast<int>(std::size(names)) ? names[id] : "attribute_" + std::to_string(id);
}

// Runes and scrolls are "equipped" by a place in the spell book instead of the item flag alone.
int itemSpellSlot(oCNpc* owner, oCItem* item) {
    oCMag_Book* book = owner ? owner->GetSpellBook() : nullptr;
    if (!book || !item || item->spell <= 0) return -1;
    int index = -1;
    return book->GetSpell(item, index) && index >= 0 ? index : -1;
}

json itemRow(oCItem* item, oCNpc* owner) {
    const zSTRING display = item->GetName(0);
    const int slot = itemSpellSlot(owner, item);
    json row = {{"instance_id", item->instanz},
        {"instance", transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8)},
        {"name_id", transcode(item->nameID.ToChar(), 1250, CP_UTF8)},
        {"name", transcode(display.ToChar(), 1250, CP_UTF8)},
        {"amount", item->amount}, {"value", item->GetValue()}, {"category_name", itemCategoryName(item->mainflag)},
        {"equipped", item->HasFlag(ITM_FLAG_ACTIVE) != 0 || slot >= 0}};
    row["spell_slot"] = slot >= 0 ? json(slot) : json(nullptr);
    return row;
}

json itemProperties(oCItem* item, oCNpc* player) {
    json result = itemRow(item, nullptr);
    result["description"] = transcode(item->description.ToChar(), 1250, CP_UTF8);
    json lines = json::array();
    for (int i = 0; i < ITM_TEXT_MAX; ++i) {
        const std::string text = transcode(item->text[i].ToChar(), 1250, CP_UTF8);
        if (!text.empty() || item->count[i] != 0) lines.push_back({{"text", text}, {"count", item->count[i]}});
    }
    result["description_lines"] = std::move(lines);
    json requirements = json::array(), changes = json::array();
    for (int i = 0; i < ITM_COND_MAX; ++i) {
        if (item->cond_value[i] != 0) requirements.push_back({{"attribute", attributeName(item->cond_atr[i])},
            {"value", item->cond_value[i]},
            {"met", player ? json(player->GetAttribute(item->cond_atr[i]) >= item->cond_value[i]) : json(nullptr)}});
        if (item->change_value[i] != 0) changes.push_back({{"attribute", attributeName(item->change_atr[i])},
            {"value", item->change_value[i]}});
    }
    result["requirements"] = std::move(requirements);
    result["attribute_changes"] = std::move(changes);
    json types = json::array();
    std::size_t count = 0;
    const auto* table = damageTypes(count);
    for (std::size_t i = 0; i < count; ++i)
        if (item->HasDamageType(static_cast<oETypeDamage>(1 << table[i].second))) types.push_back(table[i].first);
    result["damage"] = {{"total", item->damageTotal}, {"types", std::move(types)}, {"by_type", damageTable(item->damage)}};
    result["protection"] = damageTable(item->protection);
    result["main_flag"] = item->mainflag;
    result["flags"] = item->flags;
    json kinds = json::array();
    static const std::pair<const char*, int> flagNames[] = {
        {"dagger", ITM_FLAG_DAG}, {"sword", ITM_FLAG_SWD}, {"axe", ITM_FLAG_AXE}, {"two_handed_sword", ITM_FLAG_2HD_SWD},
        {"two_handed_axe", ITM_FLAG_2HD_AXE}, {"shield", ITM_FLAG_SHIELD}, {"bow", ITM_FLAG_BOW},
        {"crossbow", ITM_FLAG_CROSSBOW}, {"ring", ITM_FLAG_RING}, {"amulet", ITM_FLAG_AMULET}, {"belt", ITM_FLAG_BELT},
        {"mission", ITM_FLAG_MI}, {"stackable", ITM_FLAG_MULTI}, {"torch", ITM_FLAG_TORCH}};
    for (const auto& entry : flagNames) if (item->HasFlag(entry.second)) kinds.push_back(entry.first);
    result["kinds"] = std::move(kinds);
    result["range"] = item->range;
    result["weight"] = item->weight;
    result["nutrition"] = item->nutrition;
    result["magic_circle"] = item->mag_circle;
    result["spell_id"] = item->spell > 0 ? json(item->spell) : json(nullptr);
    const std::string ammunition = daedalusSymbolName(item->munition);
    result["ammunition"] = ammunition.empty() ? json(nullptr) : json(ammunition);
    result["scheme"] = transcode(item->GetSchemeName().ToChar(), 1250, CP_UTF8);
    result["visual"] = transcode(item->file.ToChar(), 1250, CP_UTF8);
    json functions = {{"on_equip", daedalusSymbolName(item->on_equip)}, {"on_unequip", daedalusSymbolName(item->on_unequip)}};
    json states = json::array();
    for (int i = 0; i < ITM_STATE_MAX; ++i) states.push_back(daedalusSymbolName(item->onState[i]));
    functions["on_state"] = std::move(states);
    result["script_functions"] = std::move(functions);
    const std::string owner = daedalusSymbolName(item->owner);
    result["owner"] = owner.empty() ? json(nullptr) : json(owner);
    result["owner_guild"] = item->ownerGuild;
    result["usable_by_player"] = player ? json(player->CanUse(item) != 0) : json(nullptr);
    return result;
}

oCItem* findInventoryItem(oCNpc* owner, int instanceId, const std::string& nameId, bool requireUnequipped, int* matches = nullptr) {
    if (!owner) return nullptr;
    if (owner->inventory2.GetNumItemsInPackString() > 0) owner->inventory2.UnpackAllItems();
    oCItem* found = nullptr;
    zCListSort<oCItem>* node = &owner->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item || item->instanz != instanceId) continue;
        if (!nameId.empty() && transcode(item->nameID.ToChar(), 1250, CP_UTF8) != nameId) continue;
        if (matches) ++*matches;
        if (requireUnequipped && (item->HasFlag(ITM_FLAG_ACTIVE) || itemSpellSlot(owner, item) >= 0)) continue;
        if (!found) found = item;
    }
    return found;
}

json itemInspectResponse(const json& request, zCWorld* world) {
    const int selectors = static_cast<int>(request.contains("vob_id")) + static_cast<int>(request.contains("instance_id")) +
        static_cast<int>(request.contains("instance"));
    if (selectors != 1) fail("invalid_request", "item_inspect requires exactly one of vob_id, instance_id, or instance");
    if (!world) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (request.contains("vob_id")) {
        zCVob* vob = requireVobHandle(request, world);
        if (!classIsOrDerives(vob, oCItem::classDef)) fail("invalid_target", "vob_id does not identify a game item");
        json result = itemProperties(static_cast<oCItem*>(vob), player);
        result["ok"] = true;
        result["source"] = "world";
        result["vob_id"] = request["vob_id"];
        result["position"] = vec(vobPosition(vob));
        return result;
    }
    if (request.contains("instance_id")) {
        if (!request["instance_id"].is_number_integer()) fail("invalid_request", "instance_id must be an integer");
        const int instanceId = request["instance_id"].get<int>();
        oCItem* item = findInventoryItem(player, instanceId, request.value("name_id", std::string{}), false);
        const ContainerView view = activeContainer(player);
        if (!item && view.container) item = findContainerItem(view, instanceId, request.value("name_id", std::string{}));
        if (!item) fail("inventory_item_not_found", "the item is neither in the inventory nor in the open container");
        json result = itemProperties(item, player);
        result["ok"] = true;
        result["source"] = "inventory";
        const json row = itemRow(item, player);
        result["equipped"] = row["equipped"];
        result["spell_slot"] = row["spell_slot"];
        return result;
    }
    if (!request["instance"].is_string()) fail("invalid_request", "instance must be a Daedalus item name");
    const std::string instance = request["instance"].get<std::string>();
    testSetupItemSymbol(instance);
    // The item constructor of the script fills a temporary object. It never enters the world.
    zSTRING name(instance.c_str());
    oCItem* item = zNEW(oCItem(name, 1));
    if (!item) fail("item_creation_failed", "the engine did not create the item definition");
    json result;
    try {
        result = itemProperties(item, player);
    } catch (...) {
        item->Release();
        throw;
    }
    item->Release();
    result["ok"] = true;
    result["source"] = "script_definition";
    result["equipped"] = nullptr;
    return result;
}

// ---------------------------------------------------------------------------------------------
// Containers: chests, corpses and unconscious characters

std::string openContainerKey;
std::uint64_t openContainerSerial = 0;

std::string containerId(const ContainerView& view) {
    if (!view.container) {
        openContainerKey.clear();
        return {};
    }
    const zCVob* owner = view.chest ? static_cast<const zCVob*>(view.chest) : static_cast<const zCVob*>(view.owner);
    const std::string key = view.kind + ":" + vobHandle(const_cast<zCVob*>(owner));
    if (key != openContainerKey) {
        openContainerKey = key;
        ++openContainerSerial;
    }
    return "c" + std::to_string(openContainerSerial);
}

json containerRows(const ContainerView& view) {
    json rows = json::array();
    zCListSort<oCItem>* node = view.container->GetContents();
    for (int count = 0; node && count < 4096 && rows.size() < 256; ++count, node = node->next)
        if (node->data) rows.push_back(itemRow(node->data, view.owner));
    return rows;
}

json containerStateJson(oCNpc* player) {
    const ContainerView view = activeContainer(player);
    json result = {{"ok", true}, {"open", view.container != nullptr}};
    if (!view.container) {
        containerId(view);
        result["items"] = json::array();
        return result;
    }
    result["container_id"] = containerId(view);
    result["kind"] = view.kind;
    zCVob* owner = view.chest ? static_cast<zCVob*>(view.chest) : static_cast<zCVob*>(view.owner);
    result["owner_vob_id"] = owner ? json(vobHandle(owner)) : json(nullptr);
    result["owner_name"] = owner ? json(vobNameUtf8(owner)) : json(nullptr);
    result["items"] = containerRows(view);
    result["empty"] = result["items"].empty();
    return result;
}

json containerStateResponse() {
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (!currentWorld() || !player) fail("player_unavailable", "container_state requires a loaded world and player");
    json result = containerStateJson(player);
    if (result.value("kind", std::string{}) == "inventory") result["items"] = json::array();
    result["control_available"] = playerControlAvailable(player);
    return result;
}

void npcLoot(const json& request, zCWorld* world) {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(player, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* vob = requireVobHandle(request, world);
    if (!classIsOrDerives(vob, oCNpc::classDef) || vob == player) fail("invalid_target", "vob_id does not identify another character");
    auto* target = static_cast<oCNpc*>(vob);
    if (!target->IsDead() && !target->IsUnconscious())
        fail("target_not_lootable", "only a dead or unconscious character can be searched");
    const float distance = player->GetDistanceToVob(*target);
    if (!std::isfinite(distance) || distance > 300.0f) fail("target_too_far", "the body is outside the normal interaction distance");
    requireStandingPlayer(player);
    checkRequestControl(requestState.id, requestState.deadlineMs);
    // OpenDeadNpc reads the focus. The engine selects it again in the next frame.
    player->SetFocusVob(target);
    player->OpenDeadNpc();
    const std::string targetId = request["vob_id"].get<std::string>();
    if (!activeContainer(player).container) {
        // The engine opens no window when the body has nothing to take.
        appendRuntimeEvent("world.body_searched", {{"vob_id", targetId}, {"empty", true}});
        queueResponse({{"ok", true}, {"status", "empty"}, {"open", false}, {"result_confirmed", true}, {"items", json::array()},
            {"owner_vob_id", targetId}, {"distance", distance}}, requestState.id, requestState.command);
        return;
    }
    beginConfirmation(2000, [targetId, distance](json& result) {
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        result = containerStateJson(hero);
        result["distance"] = distance;
        const std::string kind = result.value("kind", std::string{});
        if (kind != "corpse" && kind != "unconscious") return false;
        if (result["owner_vob_id"] != json(targetId)) return false;
        result["status"] = "opened";
        result["result_confirmed"] = true;
        return true;
    });
}

int containerItemAmount(const ContainerView& view, int instanceId) {
    int amount = 0;
    zCListSort<oCItem>* node = view.container ? view.container->GetContents() : nullptr;
    for (int count = 0; node && count < 4096; ++count, node = node->next)
        if (node->data && node->data->instanz == instanceId) amount += std::max(0, node->data->amount);
    return amount;
}

// One stack from the open container to the hero, in the order of the engine's key handlers.
int takeFromContainer(const ContainerView& view, oCNpc* player, oCItem* item, int amount) {
    if (view.owner && item->HasFlag(ITM_FLAG_ACTIVE)) view.owner->UnequipItem(item);
    if (!player->CanCarry(item)) fail("inventory_full", "the hero cannot carry this item");
    const int stack = std::max(1, item->amount);
    amount = std::min(amount, stack);
    // The body's own inventory shares the item with the window, so a whole stack leaves both lists.
    if (view.owner && amount >= stack) view.owner->inventory2.RemoveByPtr(item, amount);
    oCItem* taken = view.container->RemoveByPtr(item, amount);
    if (!taken) fail("container_transfer_rejected", "the engine did not remove the item from the container");
    player->PutInInv(taken);
    return amount;
}

// The engine closes the window of an emptied body by itself.
bool closeEmptiedBody(const ContainerView& view, oCNpc* player) {
    if (!view.owner || view.chest || !view.container->IsEmpty()) return false;
    if (zinput) zinput->ClearKeyBuffer();
    player->CloseDeadNpc();
    return true;
}

json containerTransferResponse(const json& request) {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requirePresentPlayer(player, world);
    const ContainerView view = activeContainer(player);
    if (!view.container || (!view.chest && !view.owner))
        fail("container_not_open", "open a chest with vob_interact or a body with npc_loot first");
    const std::string id = containerId(view);
    if (request.contains("container_id") && (!request["container_id"].is_string() || request["container_id"].get<std::string>() != id))
        fail("stale_container", "another container is open now; read container_state again");
    const std::string direction = request.value("direction", std::string("take"));
    if (direction != "take" && direction != "put") fail("invalid_request", "direction must be take or put");
    if (request.contains("all") && !request["all"].is_boolean()) fail("invalid_request", "all must be a boolean");
    const bool all = request.value("all", false);
    if (all && (direction != "take" || request.contains("instance_id") || request.contains("amount")))
        fail("invalid_request", "all:true takes every item and accepts neither put, instance_id, nor amount");
    if (player->inventory2.GetNumItemsInPackString() > 0) player->inventory2.UnpackAllItems();

    json moved = json::array();
    bool closed = false;
    checkRequestControl(requestState.id, requestState.deadlineMs);
    const auto record = [&](int instanceId, const std::string& instance, int amount, int heroBefore, int boxBefore) {
        const int heroAfter = inventoryItemAmount(player, instanceId, std::string{});
        const int boxAfter = closed ? 0 : containerItemAmount(view, instanceId);
        const int sign = direction == "take" ? 1 : -1;
        const bool confirmed = heroAfter - heroBefore == sign * amount && boxBefore - boxAfter == sign * amount;
        moved.push_back({{"instance_id", instanceId}, {"instance", instance}, {"amount", amount}, {"confirmed", confirmed},
            {"player_amount_before", heroBefore}, {"player_amount_after", heroAfter},
            {"container_amount_before", boxBefore}, {"container_amount_after", boxAfter}});
        return confirmed;
    };
    bool confirmed = true;
    if (all) {
        for (int guard = 0; guard < 512; ++guard) {
            oCItem* next = nullptr;
            zCListSort<oCItem>* node = view.container->GetContents();
            for (int count = 0; node && count < 4096 && !next; ++count, node = node->next) next = node->data;
            if (!next) break;
            const int instanceId = next->instanz;
            const std::string instance = transcode(next->GetInstanceName().ToChar(), 1250, CP_UTF8);
            const int heroBefore = inventoryItemAmount(player, instanceId, std::string{});
            const int boxBefore = containerItemAmount(view, instanceId);
            const int amount = takeFromContainer(view, player, next, std::max(1, next->amount));
            confirmed = record(instanceId, instance, amount, heroBefore, boxBefore) && confirmed;
            if (!confirmed) break;
        }
        closed = closeEmptiedBody(view, player);
    } else {
        if (!request.contains("instance_id") || !request["instance_id"].is_number_integer())
            fail("invalid_request", "container_transfer requires integer instance_id, or all:true");
        const int instanceId = request["instance_id"].get<int>();
        const std::string nameId = request.value("name_id", std::string{});
        const int requested = boundedRequestInt(request, "amount", 1, 1, 32767);
        const int heroBefore = inventoryItemAmount(player, instanceId, std::string{});
        const int boxBefore = containerItemAmount(view, instanceId);
        int amount = requested;
        std::string instance;
        if (direction == "take") {
            oCItem* item = findContainerItem(view, instanceId, nameId);
            if (!item) fail("stale_container_item", "the item is not in the open container");
            if (requested > item->amount) fail("insufficient_items", "the stack in the container is smaller than amount");
            instance = transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8);
            amount = takeFromContainer(view, player, item, requested);
            closed = closeEmptiedBody(view, player);
        } else {
            int matches = 0;
            oCItem* item = findInventoryItem(player, instanceId, nameId, true, &matches);
            if (!item) fail(matches ? "item_equipped" : "inventory_item_not_found",
                matches ? "take the item off before putting it into the container" : "the item is not in the hero's inventory");
            if (requested > item->amount) fail("insufficient_items", "the hero's stack is smaller than amount");
            instance = transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8);
            oCItem* part = player->RemoveFromInv(item, requested);
            if (!part) fail("container_transfer_rejected", "the engine did not remove the item from the inventory");
            view.container->Insert(part);
        }
        confirmed = record(instanceId, instance, amount, heroBefore, boxBefore);
    }
    if (closed) containerId(ContainerView{});
    json result = {{"ok", confirmed}, {"status", confirmed ? "completed" : "unconfirmed"}, {"direction", direction},
        {"container_id", id}, {"moved", std::move(moved)}, {"result_confirmed", confirmed}, {"open", !closed}};
    if (!confirmed) {
        result["error_code"] = "container_transfer_unconfirmed";
        result["error"] = "the amounts after the transfer do not match the request; read both inventories";
    }
    json event = result;
    event["kind"] = view.kind;
    appendRuntimeEvent(confirmed ? "world.container_transfer" : "world.container_transfer_unconfirmed", std::move(event));
    return result;
}

bool closedInterfacePoll(json& result) {
    oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    const bool windowOpen = activeContainer(hero).container != nullptr;
    const bool interacting = hero && hero->GetInteractMob() != nullptr;
    result = {{"open", windowOpen}, {"player_in_interaction", interacting}, {"control_available", playerControlAvailable(hero)}};
    if (windowOpen || interacting || !playerControlAvailable(hero)) return false;
    containerId(ContainerView{});
    result["status"] = "closed";
    result["result_confirmed"] = true;
    return true;
}

void containerClose() {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requirePresentPlayer(player, world);
    const ContainerView view = activeContainer(player);
    if (!view.container) fail("container_not_open", "no container or inventory window is open");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    if (view.chest) {
        view.container->Close();
        player->CloseInventory();
        stepBackFromMob(view.chest, player);
    } else if (view.kind == "steal") {
        view.container->Close();
        player->CloseSteal();
    } else if (view.owner) {
        view.container->Close();
        player->CloseDeadNpc();
    } else {
        player->CloseInventory();
    }
    beginConfirmation(6000, closedInterfacePoll);
}

// ---------------------------------------------------------------------------------------------
// Documents: maps, letters, books, book stands and stone tablets

bool documentIsMap(oCViewDocument* document) {
    // oCViewDocumentMap has no class definition of its own; its constructor sets this virtual table.
    return document && *reinterpret_cast<const std::uintptr_t*>(document) == 0x0083BACC;
}

std::vector<oCViewDocument*> openDocuments() {
    std::vector<oCViewDocument*> documents;
    oCDocumentManager& manager = oCDocumentManager::GetDocumentManager();
    zCListSort<oCViewDocument>* node = manager.ListDocuments ? manager.ListDocuments->next : nullptr;
    for (; node && documents.size() < 8; node = node->next) if (node->data) documents.push_back(node->data);
    return documents;
}

std::string documentText(oCViewDocument* page) {
    std::string text;
    const int count = std::clamp(page->ListTextLines.numInArray, 0, 512);
    for (int i = 0; i < count; ++i) {
        zCViewText2* line = page->ListTextLines.parray[i];
        if (!line) continue;
        if (!text.empty()) text.push_back('\n');
        text += transcode(line->Text.ToChar(), 1250, CP_UTF8);
        if (text.size() > 16384) return devbridge::ipc::truncateUtf8(text, 16384);
    }
    return text;
}

json documentStateJson() {
    json rows = json::array();
    for (oCViewDocument* document : openDocuments()) {
        const bool map = documentIsMap(document);
        json row = {{"kind", map ? "map" : "text"}, {"page_count", std::clamp(document->Pages, 0, 32)}};
        if (map) row["level"] = transcode(static_cast<oCViewDocumentMap*>(document)->Level.ToChar(), 1250, CP_UTF8);
        json pages = json::array();
        const std::string own = documentText(document);
        if (!own.empty()) pages.push_back({{"index", nullptr}, {"text", own}});
        for (int i = 0; i < std::clamp(document->Pages, 0, 32); ++i)
            if (oCViewDocument* page = document->GetPage(i)) pages.push_back({{"index", i}, {"text", documentText(page)}});
        row["pages"] = std::move(pages);
        rows.push_back(std::move(row));
    }
    const bool open = !rows.empty();
    return {{"ok", true}, {"open", open}, {"documents", std::move(rows)}};
}

json documentStateResponse() {
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (!currentWorld() || !player) fail("player_unavailable", "document_state requires a loaded world and player");
    json result = documentStateJson();
    result["control_available"] = playerControlAvailable(player);
    result["player_in_interaction"] = player->GetInteractMob() != nullptr;
    return result;
}

void documentClose() {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requirePresentPlayer(player, world);
    if (openDocuments().empty()) fail("document_not_open", "no map, letter or book is open");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    oCDocumentManager::GetDocumentManager().HandleEvent(KEY_RETURN);
    // At a book stand the hero still holds the book. Stepping back is what a player does.
    oCMobInter* stand = player->GetInteractMob();
    if (stand) stepBackFromMob(stand, player);
    const bool hadStand = stand != nullptr;
    beginConfirmation(6000, [hadStand](json& result) {
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        const bool open = !openDocuments().empty();
        const bool interacting = hero && hero->GetInteractMob() != nullptr;
        result = {{"open", open}, {"left_book_stand", hadStand && !interacting}, {"player_in_interaction", interacting},
            {"control_available", playerControlAvailable(hero)}};
        if (open || interacting || !playerControlAvailable(hero)) return false;
        result["status"] = "closed";
        result["result_confirmed"] = true;
        return true;
    });
}

// ---------------------------------------------------------------------------------------------
// Transformation

constexpr int kFirstTransformSpell = 47;
constexpr int kLastTransformSpell = 58;

oCSpell* activeTransformation(oCNpc* player) {
    if (!player) return nullptr;
    for (int id = kFirstTransformSpell; id <= kLastTransformSpell; ++id)
        if (oCSpell* spell = player->IsSpellActive(id)) return spell;
    return nullptr;
}

// The Escape key of a player closes the window or document first. A menu above it would never open,
// and a document would stay on the screen after a load.
void requireNoOpenWindow(oCNpc* player) {
    if (activeContainer(player).container)
        fail("game_state_blocked", "a chest, body or inventory window is open; close it with container_close first");
    if (!openDocuments().empty())
        fail("game_state_blocked", "a document is open; close it with document_close first");
}

void transformEnd() {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requirePresentPlayer(player, world);
    oCSpell* spell = activeTransformation(player);
    if (!spell) fail("not_transformed", "the hero is not transformed");
    const std::string before = transcode(player->GetInstanceName().ToChar(), 1250, CP_UTF8);
    checkRequestControl(requestState.id, requestState.deadlineMs);
    // Ending the spell here would replace the hero while the engine still uses the old object in
    // this frame. A timer of one millisecond lets the engine end it in its own spell processing.
    spell->timerEffect = 1;
    beginConfirmation(4000, [before](json& result) {
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        const std::string now = hero ? transcode(hero->GetInstanceName().ToChar(), 1250, CP_UTF8) : std::string{};
        const bool transformed = activeTransformation(hero) != nullptr;
        result = {{"instance_before", before}, {"instance_after", now}, {"transformed", transformed},
            {"control_available", playerControlAvailable(hero)}};
        if (!hero || transformed || now == before || !playerControlAvailable(hero)) return false;
        result["status"] = "completed";
        result["player_vob_id"] = vobHandle(hero);
        result["health"] = {{"current", hero->GetAttribute(NPC_ATR_HITPOINTS)}, {"maximum", hero->GetAttribute(NPC_ATR_HITPOINTSMAX)}};
        result["result_confirmed"] = true;
        return true;
    });
}

// ---------------------------------------------------------------------------------------------
// Finishing off an unconscious character

void combatFinish(const json& request, zCWorld* world) {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowCombatControl)
        fail("capability_disabled", "combat controls are disabled in local configuration");
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(player, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* vob = requireVobHandle(request, world);
    if (!classIsOrDerives(vob, oCNpc::classDef) || vob == player) fail("invalid_target", "vob_id does not identify another character");
    auto* target = static_cast<oCNpc*>(vob);
    if (target->IsDead()) fail("target_already_dead", "the character is already dead");
    if (!target->IsUnconscious()) fail("target_not_unconscious", "only an unconscious character can be finished off");
    const float distance = player->GetDistanceToVob(*target);
    if (!std::isfinite(distance) || distance > 300.0f) fail("target_too_far", "the character is too far away");
    const int mode = player->GetWeaponMode();
    if (mode != NPC_WEAPON_DAG && mode != NPC_WEAPON_1HS && mode != NPC_WEAPON_2HS)
        fail("melee_weapon_required", "draw a melee weapon first; the engine finishes off only with one");
    oCAniCtrl_Human* controller = player->GetAnictrl();
    zCModel* model = player->GetModel();
    if (!controller || !model) fail("input_unavailable", "player animation controller is unavailable");
    const zSTRING animationName = zSTRING("T_") + controller->GetWeaponHitString(mode) + zSTRING("FINISH");
    const int animationId = model->GetAniIDFromAniName(animationName);
    if (animationId < 0) fail("animation_unavailable", "the hero has no finishing animation for this weapon");
    zCEventManager* events = player->GetEM();
    if (!events) fail("event_manager_unavailable", "player event manager is unavailable");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    player->SetFocusVob(target);
    auto* message = zNEW(oCMsgAttack(oCMsgAttack::EV_ATTACKFINISH, animationId, 1));
    message->target = target;
    events->OnMessage(message, player);
    const std::string targetId = request["vob_id"].get<std::string>();
    beginConfirmation(8000, [targetId](json& result) {
        zCVob* live = resolveTrackedVobHandle(targetId, currentWorld());
        auto* npc = live && classIsOrDerives(live, oCNpc::classDef) ? static_cast<oCNpc*>(live) : nullptr;
        const bool dead = npc && npc->IsDead();
        result = {{"target_vob_id", targetId}, {"target_dead", dead}, {"target_available", npc != nullptr}};
        if (!dead) return false;
        result["status"] = "completed";
        result["result_confirmed"] = true;
        return true;
    });
}

// ---------------------------------------------------------------------------------------------
// Sneaking that lasts

void playerSneak(const json& request) {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowPlayerControl)
        fail("capability_disabled", "player control is disabled in local configuration");
    if (!request.contains("enabled") || !request["enabled"].is_boolean())
        fail("invalid_request", "player_sneak requires enabled:true or enabled:false");
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requireInteractivePlayer(player, world);
    const bool enable = request["enabled"].get<bool>();
    oCAIHuman* ai = player->human_ai;
    if (!ai) fail("input_unavailable", "player AI is unavailable");
    const bool sneaking = ai->walkmode == ANI_WALKMODE_SNEAK;
    if (enable && !sneaking) {
        requireStandingPlayer(player);
        if (!ai->CanToggleWalkModeTo(ANI_WALKMODE_SNEAK))
            fail("sneak_unavailable", "the engine does not let the hero sneak now; the skill, water, the ground or an animation still in progress may prevent it");
    }
    checkRequestControl(requestState.id, requestState.deadlineMs);
    if (enable != sneaking) ai->PC_Sneak(1);
    beginConfirmation(3000, [enable](json& result) {
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        const int mode = hero && hero->human_ai ? hero->human_ai->walkmode : -1;
        result = {{"requested", enable}, {"sneaking", mode == ANI_WALKMODE_SNEAK}, {"walk_mode", walkModeName(mode)}};
        if ((mode == ANI_WALKMODE_SNEAK) != enable) return false;
        result["status"] = "completed";
        result["result_confirmed"] = true;
        return true;
    });
}

// ---------------------------------------------------------------------------------------------
// Lock picking: one movement of the pick, through the same input as the player's keys

int lockpickCount(oCNpc* player) {
    return testSetupInvAmount(player, "ITKE_LOCKPICK");
}

void lockPick(const json& request, const std::string& id, zCWorld* world) {
    requireWorldInteractions();
    requireNoPlayerOperation();
    oCNpc* player = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(player, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* vob = requireVobHandle(request, world);
    if (!classIsOrDerives(vob, oCMobLockable::classDef)) fail("object_not_lockable", "vob_id does not identify a lock");
    auto* lock = static_cast<oCMobLockable*>(vob);
    const std::string direction = request.value("direction", std::string{});
    if (direction != "left" && direction != "right") fail("invalid_request", "direction must be left or right");
    if (!lock->locked) fail("lock_already_open", "the lock is open");
    if (player->GetInteractMob() != lock)
        fail("lock_not_engaged", "start the interaction with vob_interact and wait until the hero holds the lock");
    if (lock->pickLockStr.Length() <= 0) fail("lock_requires_key", "this lock cannot be picked");
    if (!player->HasTalent(oCNpcTalent::NPC_TAL_PICKLOCK, 1)) fail("skill_required", "the hero has not learned to pick locks");
    const int picks = lockpickCount(player);
    if (picks <= 0) fail("lockpick_required", "the hero has no lockpick");
    if (!zinput) fail("input_unavailable", "game input system is unavailable");
    checkRequestControl(id, requestState.deadlineMs);

    PendingPlayerControl operation;
    operation.active = true;
    operation.id = id;
    operation.command = "lock_pick";
    operation.world = world;
    operation.player = player;
    operation.initialPlayerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    operation.startMs = unixTimeMs();
    operation.requestDeadlineMs = requestState.deadlineMs;
    operation.startPosition = vobPosition(player);
    operation.endMs = operation.startMs + 150;
    operation.lastProgressMs = operation.startMs;
    operation.direction = direction;
    operation.inputKey = direction == "left" ? GAME_STRAFELEFT : GAME_STRAFERIGHT;
    operation.lockVobId = request["vob_id"].get<std::string>();
    operation.lockProgressBefore = lock->pickLockNr;
    operation.lockLength = lock->pickLockStr.Length();
    operation.lockpicksBefore = picks;
    operation.savedInputState = zinput->GetState(operation.inputKey) > 0.0f ? 1 : 0;
    operation.inputStateSaved = true;
    pendingPlayerControl = operation;
    zinput->SetState(operation.inputKey, 1);
}

// Called from the common end of player control. The engine decides about a correct move and a
// broken pick. The lock itself opens a moment after the last correct move.
void finishLockPick(const PendingPlayerControl& finished, bool inputAccepted, const std::string& reason) {
    requestState.id = finished.id;
    requestState.command = finished.command;
    requestState.deadlineMs = finished.requestDeadlineMs;
    beginConfirmation(4000, [finished, inputAccepted, reason](json& result) {
        zCWorld* world = currentWorld();
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        zCVob* vob = resolveTrackedVobHandle(finished.lockVobId, world);
        auto* lock = vob && classIsOrDerives(vob, oCMobLockable::classDef) ? static_cast<oCMobLockable*>(vob) : nullptr;
        result = {{"lock_vob_id", finished.lockVobId}, {"direction", finished.direction}, {"input_released", true},
            {"progress_before", finished.lockProgressBefore}, {"length", finished.lockLength},
            {"input_state_frames", finished.inputStateFrames}};
        if (!inputAccepted || !lock || !hero || finished.inputStateFrames == 0) {
            const bool foreground = finished.inputStateFrames == 0;
            result["ok"] = false;
            result["error_code"] = !inputAccepted ? reason : foreground ? "input_unavailable" : "lock_unavailable";
            result["error"] = foreground ? "the engine did not accept the input; the game window must be in the foreground" :
                "the lock pick movement was interrupted";
            result["result_confirmed"] = false;
            return true;
        }
        const int picks = lockpickCount(hero);
        const int progress = lock->pickLockNr;
        const bool open = lock->locked == 0;
        if (!open && progress >= finished.lockLength) return false;
        const bool advanced = open || progress > finished.lockProgressBefore;
        result["outcome"] = open ? "unlocked" : advanced ? "correct" : "wrong";
        result["progress_after"] = open ? finished.lockLength : progress;
        result["unlocked"] = open;
        result["lockpick_broken"] = picks < finished.lockpicksBefore;
        result["lockpicks_before"] = finished.lockpicksBefore;
        result["lockpicks_after"] = picks;
        result["result_confirmed"] = true;
        return true;
    });
}
// ---------------------------------------------------------------------------------------------
// A focus that is only reported when the engine keeps it

void vobFocusConfirmed(const json& request, zCWorld* world) {
    const json immediate = vobFocusResponse(request, world);
    const std::string targetId = request["vob_id"].get<std::string>();
    const std::uint64_t from = unixTimeMs();
    beginConfirmation(1000, [immediate, targetId, from](json& result) {
        oCNpc* hero = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        zCVob* focus = hero ? hero->GetFocusVob() : nullptr;
        const bool kept = focus && focus == resolveTrackedVobHandle(targetId, currentWorld());
        result = immediate;
        if (unixTimeMs() - from < 250) return false;
        result["ok"] = kept;
        result["focused"] = kept;
        result["result_confirmed"] = kept;
        result["current_focus"] = vobReference(focus);
        if (!kept) {
            result["error_code"] = "focus_not_kept";
            result["error"] = "the engine selected another focus; turn the hero towards the object and stand closer";
        }
        return true;
    });
}

// ---------------------------------------------------------------------------------------------
// An interaction whose response can wait until the engine started it

bool vobInteract(const json& request, zCWorld* world, json& result) {
    if (request.contains("wait_for_result") && !request["wait_for_result"].is_boolean())
        fail("invalid_request", "wait_for_result must be a boolean");
    const json submitted = vobInteractResponse(request, world);
    if (!request.value("wait_for_result", false)) {
        result = submitted;
        return true;
    }
    const std::string id = requestState.id;
    beginConfirmation(4000, [submitted, id](json& answer) {
        answer = submitted;
        if (lastVobInteraction.id != id) return false;
        answer["result_confirmed"] = lastVobInteraction.started;
        answer["result_requires_observation"] = false;
        answer["status"] = lastVobInteraction.started ? "started" : "not_started";
        if (!lastVobInteraction.started) {
            answer["ok"] = false;
            answer["error_code"] = "interaction_not_started";
            answer["error"] = "the engine did not start the interaction; stand in front of the object, facing it";
            answer["reason"] = lastVobInteraction.reason;
        }
        return true;
    });
    return false;
}

// ---------------------------------------------------------------------------------------------
// Dispatch

bool isPlayerInterfaceCommand(const std::string& command) {
    static const std::unordered_set<std::string> commands = {
        "item_inspect", "container_state", "container_transfer", "container_close", "npc_loot",
        "document_state", "document_close", "transform_end", "combat_finish", "player_sneak", "lock_pick", "vob_focus", "vob_interact"};
    return commands.contains(command);
}

// Returns false when the response follows after the effect was observed.
bool playerInterfaceCommand(const std::string& command, const json& request, zCWorld* world, json& result) {
    if (command == "item_inspect") result = itemInspectResponse(request, world);
    else if (command == "container_state") result = containerStateResponse();
    else if (command == "container_transfer") result = containerTransferResponse(request);
    else if (command == "document_state") result = documentStateResponse();
    else if (command == "vob_interact") return vobInteract(request, world, result);
    else {
        if (command == "container_close") containerClose();
        else if (command == "npc_loot") npcLoot(request, world);
        else if (command == "document_close") documentClose();
        else if (command == "transform_end") transformEnd();
        else if (command == "combat_finish") combatFinish(request, world);
        else if (command == "player_sneak") playerSneak(request);
        else if (command == "lock_pick") lockPick(request, requestState.id, world);
        else if (command == "vob_focus") vobFocusConfirmed(request, world);
        return false;
    }
    return true;
}
