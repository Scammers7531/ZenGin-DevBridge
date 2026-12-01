constexpr size_t kRuntimeEventCapacity = 256;
constexpr int kMenuItemLimit = 150;
constexpr int kSaveSlotLimit = 100;

struct LifecycleSample {
    bool initialized = false;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    bool playerDead = false;
    int playerHealth = -1;
    std::string menu;
    bool paused = false;
    bool loading = false;
    bool transitioning = false;
    bool dialogue = false;
    std::string dialogueTopic;
    std::string dialogueText;
    std::string dialogueSessionId;
    std::string dialogueNpc;
    std::string dialoguePlayer;
};

std::deque<json> runtimeEvents;
std::uint64_t nextRuntimeEventId = 1;
LifecycleSample lastLifecycleSample;
DWORD lastLifecycleSampleTick = 0;
bool runtimeEventRecording = false;
json lastSaveOperation = nullptr;
std::unordered_map<std::string, json> saveOperationResults;
std::deque<std::string> saveOperationOrder;
std::string pendingLoadOperationId;
zCWorld* pendingLoadStartWorld = nullptr;
oCNpc* pendingLoadStartPlayer = nullptr;
bool pendingLoadSawTransition = false;
std::uint64_t pendingLoadStartedMs = 0;
void updatePendingSaveLoad(bool loading);
std::uint64_t dialogueSessionGeneration = 0;
oCInformationManager* observedDialogueManager = nullptr;
oCInfo* observedDialogueInfo = nullptr;
oCNpc* observedDialogueNpc = nullptr;
bool observedDialogueActive = false;

zCMenu* activeMenu() {
    return zCMenu::GetActive();
}

std::string activeMenuName() {
    zCMenu* menu = activeMenu();
    if (!menu) return {};
    return transcode(menu->name.ToChar(), 1250, CP_UTF8);
}

oCInformationManager* activeInformationManager() {
    if (!ogame || !currentWorld()) return nullptr;
    return &oCInformationManager::GetInformationManager();
}

bool dialogueIsActive(oCInformationManager* manager) {
    return manager && manager->Info && !manager->IsDone;
}

bool conversationViewVisible() {
    return ogame && ogame->array_view_visible[oCGame::GAME_VIEW_CONVERSATION] != 0;
}

json npcDialogueStatus(oCNpc* npc) {
    oCInformationManager* manager = activeInformationManager();
    const bool managerActive = dialogueIsActive(manager);
    const bool viewVisible = conversationViewVisible();
    const bool participantLink = npc && npc->talkOther != nullptr;
    const bool participant = npc && managerActive && (manager->Npc == npc || manager->Player == npc);
    return { {"active", participant || (viewVisible && participantLink)},
             {"manager_active", managerActive},
             {"conversation_view_visible", viewVisible},
             {"participant_link_active", participantLink},
             {"talking_to", npc ? vobReference(npc->talkOther) : json(nullptr)},
             {"can_talk_value", npc && std::isfinite(npc->canTalk) ? json(npc->canTalk) : json(nullptr)},
             {"info_available", npc && npc->info != nullptr} };
}

std::uint64_t observeDialogueSession(oCInformationManager* manager) {
    const bool active = dialogueIsActive(manager);
    oCInfo* info = active ? manager->Info : nullptr;
    oCNpc* npc = active ? manager->Npc : nullptr;
    if (active && (!observedDialogueActive || manager != observedDialogueManager ||
                   info != observedDialogueInfo || npc != observedDialogueNpc)) {
        ++dialogueSessionGeneration;
        if (dialogueSessionGeneration == 0) ++dialogueSessionGeneration;
    }
    observedDialogueActive = active;
    observedDialogueManager = manager;
    observedDialogueInfo = info;
    observedDialogueNpc = npc;
    return dialogueSessionGeneration;
}

std::string dialogueTopicName(oCInformationManager* manager) {
    if (!dialogueIsActive(manager)) return {};
    return transcode(manager->Info->name.ToChar(), 1250, CP_UTF8);
}

std::string dialogueDescription(oCInformationManager* manager) {
    if (!dialogueIsActive(manager)) return {};
    return transcode(manager->Info->pd.description.ToChar(), 1250, CP_UTF8);
}

json dialogueChoiceRows(oCInformationManager* manager) {
    json rows = json::array();
    if (!dialogueIsActive(manager)) return rows;
    const std::uint64_t session = observeDialogueSession(manager);
    oCInfo* info = manager->Info;
    zCList<oCInfoChoice>* node = &info->listChoices;
    int index = 0;
    while (node && index < INF_ANSWER_MAX) {
        if (node->data) {
            const std::string topic = transcode(info->name.ToChar(), 1250, CP_UTF8);
            const std::string text = transcode(node->data->Text.ToChar(), 1250, CP_UTF8);
            const int function = node->data->Function;
            rows.push_back({{"choice_id", "d" + std::to_string(session) + ":" + topic + ":" +
                                std::to_string(index) + ":" + std::to_string(function)},
                            {"index", index}, {"text", text}, {"function", function}});
            ++index;
        }
        node = node->next;
    }
    return rows;
}

std::string dialogueViewText(oCInformationManager* manager) {
    if (!dialogueIsActive(manager)) return {};
    zCViewDialogChoice* textView = manager->DlgStatus ? manager->DlgStatus : manager->DlgChoice;
    if (!textView) return {};
    std::string result;
    const int count = std::clamp(textView->ListTextLines.numInArray, 0, 64);
    for (int i = 0; i < count; ++i) {
        zCViewText2* line = textView->ListTextLines.parray[i];
        if (!line) continue;
        const std::string text = transcode(line->Text.ToChar(), 1250, CP_UTF8);
        if (text.empty()) continue;
        if (!result.empty()) result.push_back('\n');
        result += text.substr(0, 512);
        if (result.size() > 2048) {
            result.resize(2048);
            break;
        }
    }
    return result;
}

void appendRuntimeEvent(const std::string& type, json details = json::object()) {
    if (!runtimeEventRecording) return;
    json event = {{"event_id", nextRuntimeEventId++}, {"time_unix_ms", unixTimeMs()}, {"type", type},
                  {"context", {{"world_ready", currentWorld() != nullptr},
                                {"world_generation", vobHandleRegistry.worldGeneration}}}};
    const std::string menuId = activeMenuName();
    if (!menuId.empty()) event["context"]["menu_id"] = menuId;
    if (details.is_object() && !details.empty()) event["details"] = std::move(details);
    runtimeEvents.push_back(std::move(event));
    while (runtimeEvents.size() > kRuntimeEventCapacity) runtimeEvents.pop_front();
}

LifecycleSample captureLifecycleSample() {
    LifecycleSample sample;
    sample.initialized = true;
    sample.world = currentWorld();
    sample.player = oCNpc::player;
    sample.playerDead = sample.player && sample.player->IsDead();
    if (runtimeEventRecording && sample.player)
        sample.playerHealth = sample.player->GetAttribute(NPC_ATR_HITPOINTS);
    sample.menu = activeMenuName();
    sample.paused = ogame && (ogame->IsOnPause() || ogame->pause_screen != nullptr);
    sample.loading = ogame && ogame->inLoadSaveGame != 0;
    sample.transitioning = ogame && ogame->inLevelChange != 0;
    oCInformationManager* manager = activeInformationManager();
    const std::uint64_t session = observeDialogueSession(manager);
    const bool managerDialogue = dialogueIsActive(manager);
    sample.dialogue = managerDialogue || conversationViewVisible();
    if (runtimeEventRecording && managerDialogue) {
        sample.dialogueTopic = dialogueTopicName(manager);
        sample.dialogueText = dialogueViewText(manager);
        sample.dialogueSessionId = "d" + std::to_string(session);
        if (manager->Npc) sample.dialogueNpc = transcode(manager->Npc->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (manager->Player) sample.dialoguePlayer = transcode(manager->Player->GetObjectName().ToChar(), 1250, CP_UTF8);
    }
    return sample;
}

void sampleLifecycleEvents() {
    const DWORD now = GetTickCount();
    if (lastLifecycleSample.initialized && static_cast<DWORD>(now - lastLifecycleSampleTick) < 200) return;
    lastLifecycleSampleTick = now;
    LifecycleSample current;
    try {
        current = captureLifecycleSample();
    } catch (...) {
        writeDiagnostic("lifecycle_sample_failed");
        return;
    }
    updatePendingSaveLoad(current.loading);

    if (!lastLifecycleSample.initialized) {
        lastLifecycleSample = std::move(current);
        appendRuntimeEvent("runtime.initialized", {{"world_ready", lastLifecycleSample.world != nullptr},
            {"menu_id", lastLifecycleSample.menu}, {"dialogue_active", lastLifecycleSample.dialogue},
            {"dialogue_id", lastLifecycleSample.dialogueSessionId},
            {"dialogue_topic", lastLifecycleSample.dialogueTopic}});
        return;
    }

    if (current.world != lastLifecycleSample.world) {
        appendRuntimeEvent(current.world ? "world.loaded" : "world.unloaded",
                           {{"world_ready", current.world != nullptr}});
    }
    if (current.player != lastLifecycleSample.player)
        appendRuntimeEvent("player.changed", {{"player_available", current.player != nullptr}});
    if (current.playerDead != lastLifecycleSample.playerDead)
        appendRuntimeEvent(current.playerDead ? "player.died" : "player.revived");
    if (current.player == lastLifecycleSample.player && current.playerHealth >= 0 &&
        lastLifecycleSample.playerHealth >= 0 && current.playerHealth != lastLifecycleSample.playerHealth) {
        if (current.playerHealth < lastLifecycleSample.playerHealth)
            appendRuntimeEvent("player.damaged", {{"health_before", lastLifecycleSample.playerHealth},
                {"health_after", current.playerHealth},
                {"damage_observed", lastLifecycleSample.playerHealth - current.playerHealth}});
        else
            appendRuntimeEvent("player.healed", {{"health_before", lastLifecycleSample.playerHealth},
                {"health_after", current.playerHealth},
                {"health_restored", current.playerHealth - lastLifecycleSample.playerHealth}});
    }
    if (current.menu != lastLifecycleSample.menu) {
        appendRuntimeEvent(current.menu.empty() ? "menu.closed" : "menu.changed",
                           {{"menu_id", current.menu}});
    }
    if (current.paused != lastLifecycleSample.paused)
        appendRuntimeEvent(current.paused ? "pause.started" : "pause.ended");
    if (current.loading != lastLifecycleSample.loading)
        appendRuntimeEvent(current.loading ? "save_load.started" : "save_load.ended");
    if (current.transitioning != lastLifecycleSample.transitioning)
        appendRuntimeEvent(current.transitioning ? "world_transition.started" : "world_transition.ended");
    if (current.dialogue != lastLifecycleSample.dialogue) {
        appendRuntimeEvent(current.dialogue ? "dialogue.started" : "dialogue.ended",
                           current.dialogue ? json{{"dialogue_id", current.dialogueSessionId.empty() ? json(nullptr) : json(current.dialogueSessionId)},
                               {"manager_active", dialogueIsActive(activeInformationManager())},
                               {"conversation_view_visible", conversationViewVisible()},
                               {"topic", current.dialogueTopic}, {"npc", current.dialogueNpc},
                               {"player", current.dialoguePlayer}} : json::object());
    }
    if (current.dialogue && current.dialogueTopic != lastLifecycleSample.dialogueTopic)
        appendRuntimeEvent("dialogue.topic", {{"dialogue_id", current.dialogueSessionId},
                                                {"topic", current.dialogueTopic}});
    if (current.dialogue && !current.dialogueText.empty() &&
        current.dialogueText != lastLifecycleSample.dialogueText) {
        appendRuntimeEvent("dialogue.utterance", {{"dialogue_id", current.dialogueSessionId},
                           {"text", current.dialogueText}, {"npc", current.dialogueNpc},
                           {"player", current.dialoguePlayer},
                           {"speaker", nullptr}, {"speaker_available", false},
                           {"source", "engine_conversation_view"}});
    }
    lastLifecycleSample = std::move(current);
}

json gameStateResponse(zCWorld* world) {
    const bool running = gameMan && gameMan->IsGameRunning() != 0;
    oCNpc* playerNpc = oCNpc::player;
    const bool playerReady = playerNpc != nullptr;
    const bool paused = ogame && (ogame->IsOnPause() || ogame->pause_screen != nullptr);
    const bool loading = ogame && ogame->inLoadSaveGame != 0;
    const bool transitioning = ogame && ogame->inLevelChange != 0;
    const bool cinematic = ogame && ogame->array_view_visible[oCGame::GAME_VIEW_CINEMA] != 0;
    const bool conversationView = ogame && ogame->array_view_visible[oCGame::GAME_VIEW_CONVERSATION] != 0;
    const bool inventoryOpen = playerNpc && playerNpc->GetBodyState() == BS_INVENTORY;
    const bool dead = playerNpc && playerNpc->IsDead();
    const bool unconscious = playerNpc && playerNpc->IsUnconscious();
    const bool movementLocked = playerNpc && playerNpc->IsMovLock();
    const std::string menuId = activeMenuName();
    std::string menuKind = "unknown";
    if (!menuId.empty()) {
        std::string upper = menuId;
        std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (upper.find("MAIN") != std::string::npos) menuKind = "main";
        else if (upper.find("PAUSE") != std::string::npos || upper.find("GAME") != std::string::npos) menuKind = "pause_or_game";
        else menuKind = "other";
    }
    oCInformationManager* manager = activeInformationManager();
    const bool managerDialogue = dialogueIsActive(manager);
    const bool dialogue = managerDialogue || conversationView;
    json blocked = json::array();
    if (!running) blocked.push_back("game_not_running");
    if (!world) blocked.push_back("world_unavailable");
    if (!playerReady) blocked.push_back("player_unavailable");
    if (paused) blocked.push_back("paused");
    if (dialogue) blocked.push_back("dialogue");
    if (cinematic) blocked.push_back("cinematic");
    if (loading) blocked.push_back("save_load");
    if (transitioning) blocked.push_back("world_transition");
    if (inventoryOpen) blocked.push_back("inventory_open");
    if (dead) blocked.push_back("player_dead");
    if (unconscious) blocked.push_back("player_unconscious");
    if (movementLocked) blocked.push_back("player_movement_locked");
    if (!menuId.empty()) blocked.push_back("menu_active");
    const bool likelyControl = blocked.empty();
    json states = {
        {"main_menu", {{"value", menuKind == "unknown" ? json(nullptr) : json(menuKind == "main")},
                        {"certainty", menuKind == "unknown" ? "unknown" : "confirmed"}}},
        {"active_gameplay", {{"value", running && world != nullptr}, {"certainty", gameMan ? "confirmed" : "unavailable"}}},
        {"pause_menu", {{"value", paused}, {"certainty", ogame ? "confirmed" : "unavailable"}}},
        {"dialogue", {{"value", dialogue}, {"certainty", (manager || ogame) ? "confirmed" : "unknown"},
                       {"manager_active", managerDialogue}, {"conversation_view_visible", conversationView}}},
        {"story_scene", {{"value", cinematic || (playerNpc && playerNpc->IsInGlobalCutscene())},
                          {"certainty", ogame && playerNpc ? "confirmed" : "unknown"}}},
        {"inventory_open", {{"value", playerNpc ? json(inventoryOpen) : json(nullptr)},
                            {"certainty", playerNpc ? "confirmed" : "unavailable"}}},
        {"saving_or_loading", {{"value", ogame ? json(loading) : json(nullptr)},
                               {"certainty", ogame ? "confirmed" : "unavailable"},
                               {"saving_screen_visible", ogame && ogame->save_screen != nullptr},
                               {"loading_screen_visible", ogame && ogame->load_screen != nullptr}}},
        {"world_transition", {{"value", ogame ? json(transitioning) : json(nullptr)},
                               {"certainty", ogame ? "confirmed" : "unavailable"}}},
        {"player_dead", {{"value", playerNpc ? json(dead) : json(nullptr)},
                          {"certainty", playerNpc ? "confirmed" : "unavailable"}}},
        {"input_blocked", {{"value", playerNpc ? json(!likelyControl) : json(nullptr)},
                            {"certainty", playerNpc ? "likely" : "unknown"},
                            {"blockers", blocked}}}
    };
    const json worldName = world ? json(transcode(world->m_strlevelName.ToChar(), 1250, CP_UTF8)) : json(nullptr);
    return {{"ok", true}, {"game_running", running}, {"world_ready", world != nullptr},
            {"world_name", worldName},
            {"player_ready", playerReady}, {"paused", paused}, {"dialogue_active", dialogue},
            {"cinematic_active", cinematic}, {"save_load_active", loading},
            {"world_transition_active", transitioning}, {"inventory_open", inventoryOpen},
            {"player_dead", dead}, {"player_unconscious", unconscious},
            {"player_movement_locked", movementLocked}, {"active_menu", !menuId.empty()},
            {"menu_id", menuId}, {"menu_kind", menuKind},
            {"normal_control_likely_available", likelyControl},
            {"normal_control_state", likelyControl ? "likely_available" : "blocked_or_unavailable"},
            {"control_blockers", std::move(blocked)}, {"states", std::move(states)}};
}

json menuStateResponse() {
    zCMenu* menu = activeMenu();
    if (!menu) return {{"ok", true}, {"available", false}, {"active", false}};
    zCMenuItem* item = menu->GetActiveItem();
    std::string selectedId;
    std::string selectedText;
    int selectedIndex = -1;
    if (item) {
        selectedId = transcode(item->id.ToChar(), 1250, CP_UTF8);
        const zSTRING text = item->GetText(0);
        selectedText = transcode(text.ToChar(), 1250, CP_UTF8);
        for (int i = 0; i < std::min(menu->m_listItems.numInArray, kMenuItemLimit); ++i) {
            if (menu->m_listItems.parray[i] == item) { selectedIndex = i; break; }
        }
        if (selectedIndex >= 0 && selectedIndex < MAX_ITEMS) {
            const std::string menuItemId = transcode(menu->itemID[selectedIndex].ToChar(), 1250, CP_UTF8);
            if (!menuItemId.empty()) selectedId = menuItemId;
        }
    }
    return {{"ok", true}, {"available", true}, {"active", true},
            {"menu_id", transcode(menu->name.ToChar(), 1250, CP_UTF8)},
            {"item_count", std::clamp(menu->m_listItems.numInArray, 0, kMenuItemLimit)},
            {"selected_index", selectedIndex}, {"selected_item_id", selectedId},
            {"selected_text", selectedText}, {"in_game_menu", zCMenu::inGameMenu != 0}};
}

json menuListResponse(const json& request) {
    zCMenu* menu = activeMenu();
    if (!menu) return {{"ok", true}, {"available", false}, {"items", json::array()}};
    const int count = std::clamp(menu->m_listItems.numInArray, 0, kMenuItemLimit);
    const int offset = boundedRequestInt(request, "offset", 0, 0, kMenuItemLimit);
    const int limit = boundedRequestInt(request, "limit", 50, 1, 100);
    if (offset < 0 || offset > count || limit < 1 || limit > 100)
        fail("invalid_request", "menu_list offset or limit is outside the supported range");
    json items = json::array();
    const int end = std::min(count, offset + limit);
    for (int i = offset; i < end; ++i) {
        zCMenuItem* item = menu->m_listItems.parray[i];
        if (!item) continue;
        const zSTRING localized = item->GetText(0);
        std::string stableId = transcode(menu->itemID[i].ToChar(), 1250, CP_UTF8);
        std::string itemId = transcode(item->id.ToChar(), 1250, CP_UTF8);
        if (stableId.empty()) stableId = itemId;
        const zSTRING actionText = item->GetSelActionString(0);
        items.push_back({{"index", i}, {"item_id", stableId}, {"internal_id", itemId},
                         {"text", transcode(localized.ToChar(), 1250, CP_UTF8)},
                         {"action_type", static_cast<int>(item->GetSelActionType(0))},
                         {"action", transcode(actionText.ToChar(), 1250, CP_UTF8)},
                         {"selectable", item->GetIsSelectable() != 0},
                         {"disabled", item->GetIsDisabled() != 0},
                         {"visible", item->GetIsVisible() != 0}});
    }
    return {{"ok", true}, {"available", true},
            {"menu_id", transcode(menu->name.ToChar(), 1250, CP_UTF8)},
            {"offset", offset}, {"limit", limit}, {"total", count}, {"items", std::move(items)}};
}

zCMenuItem* findMenuItemById(zCMenu* menu, const std::string& id, int& index) {
    index = -1;
    if (!menu || id.empty() || id.size() > 128) return nullptr;
    zCMenuItem* found = nullptr;
    const int count = std::clamp(menu->m_listItems.numInArray, 0, kMenuItemLimit);
    for (int i = 0; i < count; ++i) {
        zCMenuItem* item = menu->m_listItems.parray[i];
        if (!item) continue;
        const std::string stableId = transcode(menu->itemID[i].ToChar(), 1250, CP_UTF8);
        const std::string internalId = transcode(item->id.ToChar(), 1250, CP_UTF8);
        if (stableId != id && internalId != id) continue;
        if (found) fail("ambiguous_menu_item", "menu item identifier is not unique in the active menu");
        found = item;
        index = i;
    }
    return found;
}

void requireMenuControl() {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowMenuControl)
        fail("capability_disabled", "menu control is disabled in local configuration");
}

json menuSelectResponse(const json& request) {
    requireMenuControl();
    zCMenu* menu = activeMenu();
    if (!menu) fail("menu_unavailable", "there is no active menu");
    if (request.contains("menu_id") && (!request["menu_id"].is_string() ||
        request["menu_id"].get<std::string>() != activeMenuName()))
        fail("stale_menu", "active menu changed since the request was prepared");
    if (!request.contains("item_id") || !request["item_id"].is_string())
        fail("invalid_request", "menu_select requires a stable item_id");
    int index = -1;
    zCMenuItem* item = findMenuItemById(menu, request["item_id"].get<std::string>(), index);
    if (!item) fail("menu_item_not_found", "menu item identifier is not present in the active menu");
    if (!item->GetIsVisible() || !item->GetIsSelectable() || item->GetIsDisabled())
        fail("menu_item_unavailable", "menu item is hidden, disabled, or not selectable");
    if (!menu->SetActiveItem(item)) fail("menu_selection_failed", "engine rejected the menu selection");
    const bool selected = menu->GetActiveItem() == item;
    appendRuntimeEvent("menu.item_selected", {{"menu_id", activeMenuName()},
        {"item_id", request["item_id"]}, {"selected", selected}});
    return {{"ok", true}, {"menu_id", activeMenuName()}, {"item_id", request["item_id"]},
            {"selected_index", index}, {"selected", selected}};
}

json menuOpenResponse(const json& request) {
    requireMenuControl();
    zCMenu* menu = activeMenu();
    if (!menu) fail("menu_unavailable", "there is no active menu");
    zCMenuItem* item = menu->GetActiveItem();
    if (!item) fail("menu_item_unavailable", "active menu has no selected item");
    int index = -1;
    for (int i = 0; i < std::min(menu->m_listItems.numInArray, kMenuItemLimit); ++i)
        if (menu->m_listItems.parray[i] == item) { index = i; break; }
    if (index < 0) fail("stale_menu", "selected menu item is no longer in the active menu");
    std::string itemId = transcode(menu->itemID[index].ToChar(), 1250, CP_UTF8);
    if (itemId.empty()) itemId = transcode(item->id.ToChar(), 1250, CP_UTF8);
    if (itemId.empty() || !request.contains("confirm_item_id") || !request["confirm_item_id"].is_string() ||
        request["confirm_item_id"].get<std::string>() != itemId)
        fail("menu_action_confirmation_required", "menu_open requires confirm_item_id matching the selected stable identifier");
    std::string upper = itemId;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    const bool loadAction = upper.find("LOAD") != std::string::npos || upper.find("LADEN") != std::string::npos;
    const bool destructive = upper.find("NEW") != std::string::npos || upper.find("QUIT") != std::string::npos ||
        upper.find("EXIT") != std::string::npos || upper.find("DELETE") != std::string::npos ||
        (upper.find("SAVE") != std::string::npos && !loadAction);
    if (destructive && (!request.contains("confirm_destructive") || !request["confirm_destructive"].is_boolean() ||
        !request["confirm_destructive"].get<bool>()))
        fail("destructive_confirmation_required", "this menu action requires confirm_destructive=true");
    if (!item->GetIsVisible() || !item->GetIsSelectable() || item->GetIsDisabled())
        fail("menu_item_unavailable", "selected menu item is hidden, disabled, or not selectable");
    const std::string before = activeMenuName();
    const int handled = menu->HandleEvent(KEY_RETURN);
    const std::string after = activeMenuName();
    appendRuntimeEvent("menu.item_activated", {{"menu_id_before", before}, {"menu_id_after", after},
        {"item_id", itemId}, {"engine_handled", handled != 0}});
    return {{"ok", true}, {"item_id", itemId}, {"engine_handled", handled != 0},
            {"menu_before", before}, {"menu_after", after},
            {"menu_changed", activeMenu() != menu}, {"action_confirmed", false},
            {"result_requires_observation", true}};
}

json menuBackResponse() {
    requireMenuControl();
    zCMenu* menu = activeMenu();
    if (!menu) fail("menu_unavailable", "menu_back requires an active engine menu");
    const std::string before = activeMenuName();
    const int handled = menu->HandleEvent(KEY_ESCAPE);
    const std::string after = activeMenuName();
    appendRuntimeEvent("menu.back_requested", {{"menu_id_before", before}, {"menu_id_after", after},
        {"engine_handled", handled != 0}});
    return {{"ok", true}, {"engine_handled", handled != 0}, {"menu_before", before},
            {"menu_after", after}, {"menu_changed", activeMenu() != menu}};
}
json saveInfoJson(oCSavegameInfo* info) {
    if (!info) return nullptr;
    return {{"slot", info->m_SlotNr},
            {"name", transcode(info->m_Name.ToChar(), 1250, CP_UTF8)},
            {"directory", transcode(info->m_Dir.ToChar(), 1250, CP_UTF8)},
            {"world", transcode(info->m_WorldName.ToChar(), 1250, CP_UTF8)},
            {"day", info->m_TimeDay}, {"hour", info->m_TimeHour}, {"minute", info->m_TimeMin},
            {"save_date", transcode(info->m_SaveDate.ToChar(), 1250, CP_UTF8)},
            {"play_time_seconds", info->m_PlayTimeSeconds},
            {"exists", info->DoesSavegameExist() != 0},
            {"compatible", info->m_notCompatible == 0}};
}

oCSavegameManager* activeSavegameManager() {
    return gameMan ? gameMan->savegameManager : nullptr;
}

void storeSaveOperation(json& operation) {
    const std::string status = operation.value("status", std::string{});
    operation["ok"] = status == "running" || status == "loading" || status == "completed";
    lastSaveOperation = operation;
    const std::string id = operation.value("operation_id", std::string{});
    if (id.empty()) return;
    if (saveOperationResults.find(id) == saveOperationResults.end()) saveOperationOrder.push_back(id);
    saveOperationResults[id] = operation;
    while (saveOperationOrder.size() > 64) {
        saveOperationResults.erase(saveOperationOrder.front());
        saveOperationOrder.pop_front();
    }
}

std::string operationId(const json& request, const char* kind) {
    std::string id;
    if (request.contains("operation_id")) {
        if (!request["operation_id"].is_string()) fail("invalid_request", "operation_id must be a string");
        id = request["operation_id"].get<std::string>();
    } else {
        id = std::string(kind) + "-" + (requestState.id.empty() ? std::to_string(unixTimeMs()) : requestState.id);
    }
    if (!validRequestId(id)) fail("invalid_request", "operation_id is invalid");
    return id;
}

void requireSaveOperations() {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowSaveOperations)
        fail("capability_disabled", "save operations are disabled in local configuration");
}

void updatePendingSaveLoad(bool loading) {
    if (pendingLoadOperationId.empty()) return;
    const auto found = saveOperationResults.find(pendingLoadOperationId);
    if (found == saveOperationResults.end()) return;
    json operation = found->second;
    const std::string id = pendingLoadOperationId;
    if (loading) {
        pendingLoadSawTransition = true;
        operation["status"] = "loading";
        operation["transition_observed"] = true;
    } else if (gameMan && gameMan->IsGameRunning() && currentWorld() && oCNpc::player &&
               (currentWorld() != pendingLoadStartWorld || oCNpc::player != pendingLoadStartPlayer)) {
        operation["status"] = "completed";
        operation["completed_at_unix_ms"] = unixTimeMs();
        operation["world_ready"] = currentWorld() != nullptr;
        operation["transition_observed"] = pendingLoadSawTransition;
        operation["result_confirmed"] = true;
        pendingLoadOperationId.clear();
        pendingLoadStartWorld = nullptr;
        pendingLoadStartPlayer = nullptr;
        pendingLoadSawTransition = false;
        appendRuntimeEvent("save_load.completed", {{"operation_id", id}, {"world_ready", currentWorld() != nullptr}});
    } else if (unixTimeMs() - pendingLoadStartedMs > 120000) {
        operation["status"] = "unconfirmed";
        operation["transition_observed"] = pendingLoadSawTransition;
        operation["detail"] = "the engine did not expose a load transition or world replacement before the observation deadline";
        operation["result_confirmed"] = false;
        pendingLoadOperationId.clear();
        pendingLoadStartWorld = nullptr;
        pendingLoadStartPlayer = nullptr;
        pendingLoadSawTransition = false;
        appendRuntimeEvent("save_load.unconfirmed", {{"operation_id", id}});
    }
    storeSaveOperation(operation);
}

json saveCreateResponse(const json& request) {
    requireSaveOperations();
    if (!request.contains("slot") || !request["slot"].is_number_integer())
        fail("invalid_request", "save_create requires integer slot");
    const int slot = boundedRequestInt(request, "slot", -1, 0, kSaveSlotLimit - 1);
    const std::string id = operationId(request, "save-create");
    const auto previous = saveOperationResults.find(id);
    if (previous != saveOperationResults.end()) return previous->second;
    if (!gameMan || !ogame || !gameMan->IsGameRunning() || !currentWorld() || !oCNpc::player)
        fail("game_state_blocked", "saving requires an active game world and player");
    if (ogame->inLoadSaveGame || ogame->inLevelChange || ogame->IsOnPause() ||
        conversationViewVisible() || dialogueIsActive(activeInformationManager()) || oCNpc::player->IsDead())
        fail("game_state_blocked", "saving is unavailable during loading, transitions, pause, dialogue, or death");
    oCSavegameManager* manager = activeSavegameManager();
    if (!manager || !manager->initialized) fail("save_manager_unavailable", "save manager is not initialized");
    oCSavegameInfo* info = manager->GetSavegame(slot);
    if (!info) fail("save_slot_unavailable", "save slot is not present in the active mod save manager");
    const bool exists = info->DoesSavegameExist() != 0;
    const std::string beforeSaveDate = transcode(info->m_SaveDate.ToChar(), 1250, CP_UTF8);
    const std::string beforeWorld = transcode(info->m_WorldName.ToChar(), 1250, CP_UTF8);
    const int beforePlayTime = info->m_PlayTimeSeconds;
    const int beforeDay = info->m_TimeDay;
    const int beforeHour = info->m_TimeHour;
    const int beforeMinute = info->m_TimeMin;
    if (request.contains("overwrite") && !request["overwrite"].is_boolean())
        fail("invalid_request", "overwrite must be a boolean");
    const bool overwrite = request.value("overwrite", false);
    if (exists && (!overwrite || !request.contains("confirm_overwrite_slot") ||
        boundedRequestInt(request, "confirm_overwrite_slot", -1, 0, kSaveSlotLimit - 1) != slot))
        fail("overwrite_confirmation_required", "occupied save slots require overwrite=true and confirm_overwrite_slot matching the slot");
    if (request.contains("name")) {
        if (!request["name"].is_string()) fail("invalid_request", "save name must be a string");
        const std::string name = request["name"].get<std::string>();
        if (name.empty() || name.size() > 64 || name.find('\0') != std::string::npos)
            fail("invalid_request", "save name must contain 1..64 UTF-8 bytes");
        const std::string cp1250 = transcode(name, CP_UTF8, 1250);
        info->m_Name = zSTRING(cp1250.c_str());
    }
    checkRequestControl(requestState.id, requestState.deadlineMs);
    json operation = {{"operation_id", id}, {"type", "save_create"}, {"status", "running"},
                      {"slot", slot}, {"started_at_unix_ms", unixTimeMs()}, {"overwrite", exists}};
    storeSaveOperation(operation);
    appendRuntimeEvent("save_create.started", {{"operation_id", id}, {"slot", slot}});
    gameMan->Write_Savegame(slot);
    oCSavegameInfo* updatedInfo = manager->GetSavegame(slot);
    const bool slotExistsAfter = updatedInfo && updatedInfo->DoesSavegameExist() != 0;
    const bool metadataChanged = updatedInfo &&
        (transcode(updatedInfo->m_SaveDate.ToChar(), 1250, CP_UTF8) != beforeSaveDate ||
         transcode(updatedInfo->m_WorldName.ToChar(), 1250, CP_UTF8) != beforeWorld ||
         updatedInfo->m_PlayTimeSeconds != beforePlayTime || updatedInfo->m_TimeDay != beforeDay ||
         updatedInfo->m_TimeHour != beforeHour || updatedInfo->m_TimeMin != beforeMinute);
    const bool confirmed = slotExistsAfter && (!exists || metadataChanged);
    operation["status"] = !slotExistsAfter ? "failed" : confirmed ? "completed" : "unconfirmed";
    operation["completed_at_unix_ms"] = unixTimeMs();
    operation["save"] = saveInfoJson(updatedInfo);
    operation["result_confirmed"] = confirmed;
    if (!slotExistsAfter) operation["detail"] = "engine save call returned without a readable save slot";
    else if (!confirmed) operation["detail"] = "occupied slot metadata did not change; the write result cannot be confirmed";
    storeSaveOperation(operation);
    appendRuntimeEvent(!slotExistsAfter ? "save_create.failed" : confirmed ? "save_create.completed" : "save_create.unconfirmed",
                       {{"operation_id", id}, {"slot", slot}, {"result_confirmed", confirmed}});
    return operation;
}

json saveLoadResponse(const json& request) {
    requireSaveOperations();
    if (!request.contains("slot") || !request["slot"].is_number_integer())
        fail("invalid_request", "save_load requires integer slot");
    const int slot = boundedRequestInt(request, "slot", -1, 0, kSaveSlotLimit - 1);
    if (!request.contains("confirm_load_slot") ||
        boundedRequestInt(request, "confirm_load_slot", -1, 0, kSaveSlotLimit - 1) != slot)
        fail("load_confirmation_required", "save_load requires confirm_load_slot matching the requested slot");
    const std::string id = operationId(request, "save-load");
    const auto previous = saveOperationResults.find(id);
    if (previous != saveOperationResults.end()) return previous->second;
    if (!gameMan || !gameMan->menu_load_savegame ||
        activeMenu() != gameMan->menu_load_savegame ||
        gameMan->menu_load_savegame->mode != oCMenuSavegame::LOAD)
        fail("game_state_blocked", "save_load requires the active engine savegame-load menu");
    oCSavegameManager* manager = activeSavegameManager();
    if (!manager || !manager->initialized) fail("save_manager_unavailable", "save manager is not initialized");
    oCSavegameInfo* info = manager->GetSavegame(slot);
    if (!info || !info->DoesSavegameExist()) fail("save_not_found", "requested save slot does not exist in the active mod");
    if (info->m_notCompatible != 0) fail("save_incompatible", "requested save is marked incompatible by the engine");
    oCMenuSavegame* loadMenu = gameMan->menu_load_savegame;
    zCMenuItem* slotItem = nullptr;
    int slotItemIndex = -1;
    const int itemCount = std::clamp(loadMenu->m_listItems.numInArray, 0, kMenuItemLimit);
    for (int i = 0; i < itemCount; ++i) {
        zCMenuItem* item = loadMenu->m_listItems.parray[i];
        if (!item || loadMenu->GetMenuItemSlotNr(item) != slot) continue;
        if (slotItem) fail("ambiguous_menu_item", "save slot maps to more than one item in the active load menu");
        slotItem = item;
        slotItemIndex = i;
    }
    if (!slotItem || !slotItem->GetIsVisible() || !slotItem->GetIsSelectable() || slotItem->GetIsDisabled())
        fail("save_slot_unavailable", "requested save slot has no visible, selectable item in the active load menu");
    auto activeItemIndex = [&]() {
        zCMenuItem* active = loadMenu->GetActiveItem();
        for (int i = 0; i < itemCount; ++i)
            if (loadMenu->m_listItems.parray[i] == active) return i;
        return -1;
    };
    int currentIndex = activeItemIndex();
    int currentSlot = loadMenu->GetSelectedSlot();
    if (currentIndex < 0 || !loadMenu->GetActiveItem() ||
        loadMenu->GetMenuItemSlotNr(loadMenu->GetActiveItem()) != currentSlot)
        fail("save_selection_failed", "active load-menu row and engine-selected slot are inconsistent");
    if (currentSlot != slot) {
        const int direction = slotItemIndex > currentIndex ? KEY_DOWN : KEY_UP;
        bool selected = false;
        for (int step = 0; step < itemCount; ++step) {
            const int beforeIndex = activeItemIndex();
            loadMenu->HandleEvent(direction);
            currentIndex = activeItemIndex();
            if (currentIndex == slotItemIndex && loadMenu->GetActiveItem() == slotItem &&
                loadMenu->GetMenuItemSlotNr(slotItem) == slot && loadMenu->GetSelectedSlot() == slot) {
                selected = true;
                break;
            }
            if (currentIndex < 0 ||
                (direction == KEY_DOWN && currentIndex <= beforeIndex) ||
                (direction == KEY_UP && currentIndex >= beforeIndex))
                fail("save_selection_failed", "engine did not advance to the requested save-menu row");
        }
        if (!selected)
            fail("save_selection_failed", "engine did not select the requested save slot through normal menu navigation");
    }
    if (loadMenu->GetActiveItem() != slotItem || loadMenu->GetSelectedSlot() != slot)
        fail("save_selection_failed", "engine selected a different save row than requested");
    if (!pendingLoadOperationId.empty()) fail("operation_in_progress", "another save load is still being observed");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    pendingLoadOperationId = id;
    pendingLoadStartWorld = currentWorld();
    pendingLoadStartPlayer = oCNpc::player;
    pendingLoadSawTransition = false;
    pendingLoadStartedMs = unixTimeMs();
    json operation = {{"operation_id", id}, {"type", "save_load"}, {"status", "loading"},
                      {"slot", slot}, {"started_at_unix_ms", pendingLoadStartedMs},
                      {"pre_load_world_ready", pendingLoadStartWorld != nullptr},
                      {"transition_observed", false},
                      {"result_confirmed", false}};
    storeSaveOperation(operation);
    appendRuntimeEvent("save_load.started", {{"operation_id", id}, {"slot", slot}});
    const int handled = loadMenu->HandleEvent(KEY_RETURN);
    const bool transitionStarted = ogame && ogame->inLoadSaveGame != 0;
    if (!handled && !transitionStarted) {
        operation["status"] = "failed";
        operation["completed_at_unix_ms"] = unixTimeMs();
        operation["detail"] = "the active load menu did not handle activation of the requested slot";
        operation["result_confirmed"] = false;
        pendingLoadOperationId.clear();
        pendingLoadStartWorld = nullptr;
        pendingLoadStartPlayer = nullptr;
        pendingLoadSawTransition = false;
        storeSaveOperation(operation);
        appendRuntimeEvent("save_load.failed", {{"operation_id", id}, {"slot", slot}});
    } else {
        updatePendingSaveLoad(transitionStarted);
    }
    return saveOperationResults[id];
}

json saveListResponse(const json& request) {
    oCSavegameManager* manager = activeSavegameManager();
    if (!manager || !manager->initialized)
        return {{"ok", true}, {"available", false}, {"reason", "active save manager is not initialized"},
                {"saves", json::array()}};
    const int offset = boundedRequestInt(request, "offset", 0, 0, kSaveSlotLimit);
    const int limit = boundedRequestInt(request, "limit", 100, 1, kSaveSlotLimit);
    const int total = std::clamp(manager->infoList.numInArray, 0, kSaveSlotLimit);
    if (offset < 0 || offset > total || limit < 1 || limit > kSaveSlotLimit)
        fail("invalid_request", "save_list offset or limit is outside the supported range");
    json saves = json::array();
    const int end = std::min(total, offset + limit);
    for (int i = offset; i < end; ++i) {
        oCSavegameInfo* info = manager->infoList.parray[i];
        if (info) saves.push_back(saveInfoJson(info));
    }
    return {{"ok", true}, {"available", true}, {"offset", offset}, {"limit", limit},
            {"total", total}, {"saves", std::move(saves)}};
}

json saveInspectResponse(const json& request) {
    if (!request.contains("slot") || !request["slot"].is_number_integer())
        fail("invalid_request", "save_inspect requires integer slot");
    const int slot = boundedRequestInt(request, "slot", -1, 0, kSaveSlotLimit - 1);
    oCSavegameManager* manager = activeSavegameManager();
    if (!manager || !manager->initialized)
        return {{"ok", true}, {"available", false}, {"slot", slot},
                {"reason", "active save manager is not initialized"}};
    oCSavegameInfo* info = manager->GetSavegame(slot);
    if (!info) return {{"ok", true}, {"available", true}, {"found", false}, {"slot", slot}};
    json result = saveInfoJson(info);
    result["ok"] = true;
    result["available"] = true;
    result["found"] = info->DoesSavegameExist() != 0;
    return result;
}

json saveStatusResponse() {
    oCGame* game = gameMan ? gameMan->GetGame() : nullptr;
    const bool saveMenu = gameMan && gameMan->menu_save_savegame &&
        activeMenu() == gameMan->menu_save_savegame;
    const bool loadMenu = gameMan && gameMan->menu_load_savegame &&
        activeMenu() == gameMan->menu_load_savegame;
    json result = {{"ok", true}, {"manager_available", activeSavegameManager() != nullptr},
                   {"manager_initialized", activeSavegameManager() && activeSavegameManager()->initialized},
                   {"save_menu_open", saveMenu}, {"load_menu_open", loadMenu},
                   {"loading_or_saving", game && game->inLoadSaveGame != 0},
                   {"world_transition", game && game->inLevelChange != 0},
                   {"last_operation", lastSaveOperation}};
    if (saveMenu) result["selected_save_slot"] = gameMan->menu_save_savegame->GetSelectedSlot();
    if (loadMenu) result["selected_load_slot"] = gameMan->menu_load_savegame->GetSelectedSlot();
    return result;
}

json dialogueStateResponse() {
    oCInformationManager* manager = activeInformationManager();
    const bool managerActive = dialogueIsActive(manager);
    const bool viewVisible = conversationViewVisible();
    if (!manager && !viewVisible)
        return {{"ok", true}, {"available", false}, {"active", false},
                {"reason", "world or information manager is unavailable"}};
    const bool active = managerActive || viewVisible;
    json result = {{"ok", true}, {"available", true}, {"active", active},
                   {"manager_active", managerActive}, {"conversation_view_visible", viewVisible}};
    if (manager) {
        result["waiting_for_end"] = manager->IsWaitingForEnd != 0;
        result["waiting_for_script"] = manager->IsWaitingForScript != 0;
        result["waiting_for_selection"] = manager->IsWaitingForSelection != 0;
        result["mode"] = static_cast<int>(manager->Mode);
    }
    if (managerActive) {
        result["topic"] = dialogueTopicName(manager);
        result["description"] = dialogueDescription(manager);
        result["choice_count"] = dialogueChoiceRows(manager).size();
        if (manager->Npc)
            result["npc"] = transcode(manager->Npc->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (manager->Player)
            result["player"] = transcode(manager->Player->GetObjectName().ToChar(), 1250, CP_UTF8);
        result["engine_text"] = dialogueViewText(manager);
    }
    return result;
}

json dialogueChoicesResponse() {
    oCInformationManager* manager = activeInformationManager();
    if (!manager || !dialogueIsActive(manager))
        return {{"ok", true}, {"available", manager != nullptr}, {"active", false}, {"choices", json::array()}};
    return {{"ok", true}, {"available", true}, {"active", true},
            {"topic", dialogueTopicName(manager)}, {"choices", dialogueChoiceRows(manager)}};
}

bool classIsOrDerives(zCVob* vob, zCClassDef* expected) {
    if (!vob || !expected) return false;
    for (zCClassDef* definition = vob->_GetClassDef(); definition; definition = definition->baseClassDef)
        if (definition == expected) return true;
    return false;
}

void requireDialogueControl() {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowDialogueControl)
        fail("capability_disabled", "dialogue control is disabled in local configuration");
}

void requireWorldInteractions() {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowWorldInteractions)
        fail("capability_disabled", "world interactions are disabled in local configuration");
}

void requireInteractivePlayer(oCNpc*& playerNpc, zCWorld*& world) {
    playerNpc = oCNpc::player;
    world = currentWorld();
    if (!gameMan || !gameMan->IsGameRunning() || !ogame || !world || !playerNpc)
        fail("game_state_blocked", "world interaction requires an active game, world, and player");
    if (playerNpc->IsDead() || playerNpc->IsUnconscious()) fail("game_state_blocked", "player is dead or unconscious");
    if (ogame->inLoadSaveGame || ogame->inLevelChange || ogame->IsOnPause() || ogame->pause_screen ||
        ogame->array_view_visible[oCGame::GAME_VIEW_CINEMA] || playerNpc->IsInGlobalCutscene() ||
        conversationViewVisible() || dialogueIsActive(activeInformationManager()) ||
        playerNpc->IsMovLock() || activeMenu())
        fail("game_state_blocked", "normal player interaction is blocked by a menu, dialogue, cutscene, pause, or transition");
}

zCVob* requireVobHandle(const json& request, zCWorld* world) {
    if (!request.contains("vob_id") || !request["vob_id"].is_string())
        fail("invalid_request", "command requires a vob_id returned by a current-world diagnostic query");
    zCVob* vob = resolveVobHandle(request["vob_id"].get<std::string>(), world);
    if (!vob) fail("stale_vob_id", "VOb identifier is unknown, expired, or belongs to another world");
    return vob;
}

json dialogueSelectResponse(const json& request) {
    requireDialogueControl();
    oCInformationManager* manager = activeInformationManager();
    if (!manager || !dialogueIsActive(manager)) fail("dialogue_not_active", "there is no active dialogue");
    if (!manager->IsWaitingForSelection) fail("dialogue_not_waiting_for_choice", "dialogue is not waiting for a choice");
    if (!request.contains("choice_id") || !request["choice_id"].is_string())
        fail("invalid_request", "dialogue_select requires choice_id");
    const std::string topic = dialogueTopicName(manager);
    const std::string dialogueId = "d" + std::to_string(observeDialogueSession(manager));
    if (request.contains("topic") && (!request["topic"].is_string() || request["topic"].get<std::string>() != topic))
        fail("stale_dialogue_choice", "dialogue topic changed since the choice list was read");
    const json choices = dialogueChoiceRows(manager);
    int choiceIndex = -1;
    for (const json& choice : choices)
        if (choice.value("choice_id", std::string{}) == request["choice_id"].get<std::string>()) {
            choiceIndex = choice.value("index", -1);
            break;
        }
    if (choiceIndex < 0) fail("stale_dialogue_choice", "choice is unavailable in the current dialogue");
    manager->OnChoice(choiceIndex);
    const bool activeAfter = dialogueIsActive(manager);
    const std::string topicAfter = dialogueTopicName(manager);
    appendRuntimeEvent("dialogue.choice_selected", {{"dialogue_id", dialogueId},
        {"topic_before", topic}, {"choice_id", request["choice_id"]},
        {"choice_index", choiceIndex}, {"topic_after", topicAfter}, {"active_after", activeAfter}});
    return {{"ok", true}, {"choice_id", request["choice_id"]}, {"topic_before", topic},
            {"topic_after", topicAfter}, {"dialogue_active_after", activeAfter},
            {"result_confirmed", !activeAfter || topicAfter != topic || manager->IsWaitingForSelection == 0}};
}

json dialogueAdvanceResponse() {
    requireDialogueControl();
    oCInformationManager* manager = activeInformationManager();
    if (!manager || !dialogueIsActive(manager)) fail("dialogue_not_active", "there is no active dialogue");
    const std::string dialogueId = "d" + std::to_string(observeDialogueSession(manager));
    if (manager->IsWaitingForSelection) fail("dialogue_choice_required", "select an available choice before advancing");
    zCViewDialogChoice* view = manager->DlgStatus ? manager->DlgStatus : manager->DlgChoice;
    if (!view || !view->IsActive()) fail("dialogue_view_unavailable", "engine dialogue view is unavailable");
    const std::string before = dialogueViewText(manager);
    const int handled = view->HandleEvent(KEY_RETURN);
    const std::string after = dialogueViewText(manager);
    appendRuntimeEvent("dialogue.advance_requested", {{"dialogue_id", dialogueId},
        {"engine_handled", handled != 0}, {"text_changed", before != after},
        {"dialogue_active_after", dialogueIsActive(manager)}});
    return {{"ok", true}, {"engine_handled", handled != 0}, {"text_before", before},
            {"text_after", after}, {"dialogue_active_after", dialogueIsActive(manager)},
            {"result_confirmed", before != after || !dialogueIsActive(manager)}};
}

json npcInteractResponse(const json& request, zCWorld* world) {
    requireDialogueControl();
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(playerNpc, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* targetVob = requireVobHandle(request, world);
    if (!classIsOrDerives(targetVob, oCNpc::classDef)) fail("invalid_target", "vob_id does not identify an NPC");
    oCNpc* target = static_cast<oCNpc*>(targetVob);
    const float distance = playerNpc->GetDistanceToVob(*target);
    if (!std::isfinite(distance)) fail("interaction_unavailable", "NPC distance is unavailable");
    if (!target->CanBeTalkedTo() || !target->CanTalk() || !playerNpc->FreeLineOfSight(target))
        fail("interaction_unavailable", "engine reports that this NPC cannot currently be talked to");
    if (distance > 300.0f) fail("target_too_far", "NPC is outside the normal interaction distance");
    zCEventManager* eventManager = target->GetEM();
    if (!eventManager) fail("event_manager_unavailable", "NPC target event manager is unavailable");
    playerNpc->StartTalkingWith(target);
    oCMsgConversation* message = zNEW(oCMsgConversation(oCMsgConversation::EV_ASK, static_cast<zCVob*>(target)));
    eventManager->OnMessage(message, playerNpc);
    appendRuntimeEvent("dialogue.interaction_submitted", {{"target_vob_id", request["vob_id"]},
        {"target_name", vobNameUtf8(target)}, {"distance", distance}});
    return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
            {"target_vob_id", request["vob_id"]}, {"target_name", vobNameUtf8(target)},
            {"distance", distance}, {"dialogue_state", dialogueStateResponse()}};
}

json vobFocusResponse(const json& request, zCWorld* world) {
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(playerNpc, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* target = requireVobHandle(request, world);
    const float distance = playerNpc->GetDistanceToVob(*target);
    if (!std::isfinite(distance)) fail("interaction_unavailable", "VOb distance is unavailable");
    if (distance > 10000.0f) fail("target_too_far", "VOb is outside the supported focus distance");
    playerNpc->SetFocusVob(target);
    const bool focused = playerNpc->GetFocusVob() == target;
    appendRuntimeEvent("world.vob_focus", {{"vob_id", request["vob_id"]},
        {"name", vobNameUtf8(target)}, {"focused", focused}});
    return {{"ok", focused}, {"vob_id", request["vob_id"]}, {"name", vobNameUtf8(target)},
            {"distance", distance}, {"focused", focused}, {"result_confirmed", focused}};
}

json vobInteractResponse(const json& request, zCWorld* world) {
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(playerNpc, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* target = requireVobHandle(request, world);
    if (!classIsOrDerives(target, oCMobInter::classDef)) fail("invalid_target", "vob_id does not identify an interactive mob");
    oCMobInter* mob = static_cast<oCMobInter*>(target);
    const float distance = playerNpc->GetDistanceToVob(*mob);
    if (!std::isfinite(distance)) fail("interaction_unavailable", "mob distance is unavailable");
    if (distance > 300.0f) fail("target_too_far", "interactive mob is outside normal interaction range");
    if (!mob->CanInteractWith(playerNpc)) fail("interaction_unavailable", "engine rejected interaction with this mob");
    zCEventManager* eventManager = playerNpc->GetEM();
    if (!eventManager) fail("event_manager_unavailable", "player event manager is unavailable");
    playerNpc->SetFocusVob(mob);
    playerNpc->SetInteractMob(mob);
    oCMsgManipulate* message = zNEW(oCMsgManipulate(oCMsgManipulate::EV_USEMOB, static_cast<zCVob*>(mob)));
    eventManager->OnMessage(message, playerNpc);
    appendRuntimeEvent("world.vob_interaction_submitted", {{"vob_id", request["vob_id"]},
        {"name", vobNameUtf8(mob)}, {"distance", distance}, {"result_confirmed", false}});
    return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
            {"vob_id", request["vob_id"]}, {"name", vobNameUtf8(mob)},
            {"distance", distance}, {"state_before", mob->GetState()},
            {"state_target", mob->state_target}, {"result_requires_observation", true}};
}

json itemPickupResponse(const json& request, zCWorld* world) {
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(playerNpc, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    zCVob* target = requireVobHandle(request, world);
    if (!classIsOrDerives(target, oCItem::classDef)) fail("invalid_target", "vob_id does not identify a game item");
    oCItem* item = static_cast<oCItem*>(target);
    const float distance = playerNpc->GetDistanceToVob(*item);
    if (!std::isfinite(distance)) fail("interaction_unavailable", "item distance is unavailable");
    if (distance > 300.0f) fail("target_too_far", "item is outside normal pickup range");
    if (!playerNpc->FreeLineOfSight(item)) fail("interaction_unavailable", "item is not reachable through normal line of sight");
    const std::string instanceName = transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8);
    const int amountBefore = item->amount;
    zCEventManager* eventManager = playerNpc->GetEM();
    if (!eventManager) fail("event_manager_unavailable", "player event manager is unavailable");
    playerNpc->SetFocusVob(item);
    oCMsgManipulate* message = zNEW(oCMsgManipulate(oCMsgManipulate::EV_TAKEVOB, static_cast<zCVob*>(item)));
    eventManager->OnMessage(message, playerNpc);
    appendRuntimeEvent("world.item_pickup_submitted", {{"vob_id", request["vob_id"]},
        {"instance", instanceName}, {"amount_before", amountBefore},
        {"distance", distance}, {"result_confirmed", false}});
    return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
            {"vob_id", request["vob_id"]}, {"instance", instanceName},
            {"amount_before", amountBefore}, {"distance", distance},
            {"result_requires_observation", true}};
}

json inventoryListResponse(const json& request) {
    oCNpc* playerNpc = oCNpc::player;
    if (!playerNpc) return {{"ok", true}, {"available", false}, {"items", json::array()},
                         {"reason", "player is unavailable"}};
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int limit = boundedRequestInt(request, "limit", 50, 1, 100);
    zCListSort<oCItem>* node = playerNpc->inventory2.GetContents();
    std::vector<json> all;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item) continue;
        const zSTRING display = item->GetName(0);
        all.push_back({{"instance_id", item->instanz},
                       {"instance", transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8)},
                       {"name_id", transcode(item->nameID.ToChar(), 1250, CP_UTF8)},
                       {"name", transcode(display.ToChar(), 1250, CP_UTF8)},
                       {"amount", item->amount}, {"value", item->GetValue()},
                       {"category", playerNpc->inventory2.GetCategory(item)}});
    }
    const int total = static_cast<int>(all.size());
    if (offset > total) fail("invalid_request", "inventory offset exceeds the item count");
    json rows = json::array();
    const int end = std::min(total, offset + limit);
    for (int i = offset; i < end; ++i) rows.push_back(std::move(all[static_cast<size_t>(i)]));
    return {{"ok", true}, {"available", true}, {"offset", offset}, {"limit", limit},
            {"total", total}, {"items", std::move(rows)}};
}

json inventoryUseResponse(const json& request) {
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* world = nullptr;
    requireInteractivePlayer(playerNpc, world);
    if (!request.contains("instance_id") || !request["instance_id"].is_number_integer())
        fail("invalid_request", "inventory_use requires integer instance_id");
    const int instanceId = request["instance_id"].get<int>();
    const std::string expectedName = request.value("name_id", std::string{});
    if (expectedName.size() > 128) fail("invalid_request", "name_id exceeds the supported length");
    zCListSort<oCItem>* node = playerNpc->inventory2.GetContents();
    oCItem* item = nullptr;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        if (node->data && node->data->instanz == instanceId &&
            (expectedName.empty() || transcode(node->data->nameID.ToChar(), 1250, CP_UTF8) == expectedName)) {
            item = node->data;
            break;
        }
    }
    if (!item) fail("inventory_item_not_found", "requested item is not currently present in player inventory");
    const int amountBefore = item->amount;
    const int accepted = playerNpc->UseItem(item);
    appendRuntimeEvent("world.inventory_use_submitted", {{"instance_id", instanceId},
        {"name_id", expectedName}, {"amount_before", amountBefore},
        {"engine_accepted", accepted != 0}, {"result_confirmed", false}});
    return {{"ok", accepted != 0}, {"status", accepted ? "submitted" : "rejected"},
            {"engine_accepted", accepted != 0}, {"result_confirmed", false},
            {"instance_id", instanceId}, {"name_id", expectedName},
            {"amount_before", amountBefore}, {"result_requires_observation", true}};
}

json journalReadResponse(const json& request) {
    if (!currentWorld() || !gameMan || !gameMan->IsGameRunning())
        return {{"ok", true}, {"available", false}, {"topics", json::array()},
                {"reason", "journal is available only during an active game world"}};
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int limit = boundedRequestInt(request, "limit", 25, 1, 64);
    std::string sectionFilter = request.value("section", std::string("all"));
    if (sectionFilter != "all" && sectionFilter != "missions" && sectionFilter != "notes")
        fail("invalid_request", "section must be all, missions, or notes");
    oCLogManager& manager = oCLogManager::GetLogManager();
    std::vector<json> topics;
    zCList<oCLogTopic>* node = &manager.m_lstTopics;
    for (int count = 0; node && count < 512; ++count, node = node->next) {
        oCLogTopic* topic = node->data;
        if (!topic) continue;
        const std::string section = topic->m_enuSection == oCLogTopic::zELogSection_Missions ? "missions" :
            topic->m_enuSection == oCLogTopic::zELogSection_Notes ? "notes" : "unknown";
        if (sectionFilter != "all" && section != sectionFilter) continue;
        json entries = json::array();
        zCList<oCLogEntry>* entryNode = &topic->m_lstEntries;
        for (int entryIndex = 0; entryNode && entryIndex < 128; ++entryIndex, entryNode = entryNode->next) {
            if (!entryNode->data) continue;
            entries.push_back({{"index", entryIndex},
                               {"text", transcode(entryNode->data->m_strDescription.ToChar(), 1250, CP_UTF8)}});
        }
        const std::string status = topic->m_enuStatus == oCLogTopic::zELogTopicStatus_Free ? "free" :
            topic->m_enuStatus == oCLogTopic::zELogTopicStatus_Running ? "running" :
            topic->m_enuStatus == oCLogTopic::zELogTopicStatus_Success ? "success" :
            topic->m_enuStatus == oCLogTopic::zELogTopicStatus_Failure ? "failure" : "obsolete";
        topics.push_back({{"title", transcode(topic->m_strDescription.ToChar(), 1250, CP_UTF8)},
                          {"section", section}, {"status", status},
                          {"status_id", static_cast<int>(topic->m_enuStatus)}, {"entries", std::move(entries)}});
    }
    const int total = static_cast<int>(topics.size());
    if (offset > total) fail("invalid_request", "journal offset exceeds the topic count");
    json rows = json::array();
    const int end = std::min(total, offset + limit);
    for (int i = offset; i < end; ++i) rows.push_back(std::move(topics[static_cast<size_t>(i)]));
    return {{"ok", true}, {"available", true}, {"section", sectionFilter},
            {"offset", offset}, {"limit", limit}, {"total", total}, {"topics", std::move(rows)}};
}

json eventsReadResponse(const json& request, bool dialogueOnly = false) {
    std::uint64_t after = 0;
    if (request.contains("after_id")) {
        const json& cursor = request["after_id"];
        if (cursor.is_number_unsigned()) after = cursor.get<std::uint64_t>();
        else if (cursor.is_number_integer()) {
            const std::int64_t signedCursor = cursor.get<std::int64_t>();
            if (signedCursor < 0) fail("invalid_request", "after_id must be a non-negative integer");
            after = static_cast<std::uint64_t>(signedCursor);
        } else fail("invalid_request", "after_id must be a non-negative integer");
    }
    const int limit = boundedRequestInt(request, "limit", 64, 1, 128);
    if (request.contains("type") && !request["type"].is_string())
        fail("invalid_request", "event type filter must be a string");
    const std::string filter = request.value("type", std::string{});
    if (filter.size() > 64) fail("invalid_request", "event type filter exceeds 64 characters");
    const std::uint64_t latest = nextRuntimeEventId - 1;
    const std::uint64_t oldest = runtimeEvents.empty() ? nextRuntimeEventId : runtimeEvents.front().at("event_id").get<std::uint64_t>();
    json rows = json::array();
    for (const json& event : runtimeEvents) {
        const std::uint64_t id = event.at("event_id").get<std::uint64_t>();
        const std::string type = event.at("type").get<std::string>();
        if (id <= after || (dialogueOnly && type.rfind("dialogue.", 0) != 0) ||
            (!filter.empty() && type != filter)) continue;
        rows.push_back(event);
        if (rows.size() >= static_cast<size_t>(limit)) break;
    }
    return {{"ok", true}, {"recording", runtimeEventRecording}, {"after_id", after},
            {"oldest_event_id", oldest}, {"latest_event_id", latest},
            {"overflow", after != std::numeric_limits<std::uint64_t>::max() && oldest > after + 1},
            {"events", std::move(rows)}};
}

json dialogueHistoryResponse(const json& request) {
    return eventsReadResponse(request, true);
}

json eventsStartResponse(const json&) {
    runtimeEventRecording = true;
    lastLifecycleSample.initialized = false;
    return {{"ok", true}, {"recording", true}, {"cursor", nextRuntimeEventId - 1},
            {"capacity", kRuntimeEventCapacity}};
}

json eventsStopResponse() {
    runtimeEventRecording = false;
    return {{"ok", true}, {"recording", false}, {"latest_event_id", nextRuntimeEventId - 1}};
}
