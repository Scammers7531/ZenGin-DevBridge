constexpr size_t kRuntimeEventCapacity = 256;
constexpr size_t kMinimumRuntimeEventCapacity = 32;
constexpr size_t kMaximumRuntimeEventCapacity = 2048;
constexpr int kMenuItemLimit = 150;
constexpr int kSaveSlotLimit = 100;
constexpr int kAdaptiveDodgeAiFrames = 12;
constexpr std::uint64_t kAdaptivePostDodgeActionDelayMs = 150;
constexpr int kAdaptiveGroupRetreatAiFrames = 20;
constexpr int kAdaptiveDrawRetreatAiFrames = 10;
constexpr std::uint64_t kLowHealthRetreatCooldownMs = 3000;
constexpr std::uint64_t kAdaptiveTargetSwitchCooldownMs = 500;
constexpr std::uint64_t kAdaptiveTargetEvaluationIntervalMs = 150;
constexpr std::uint64_t kAdaptiveRouteWaypointStallMs = 5000;
constexpr std::uint64_t kAdaptiveRouteTargetDivergenceGraceMs = 8000;
constexpr std::uint64_t kAdaptiveGroupRetreatCooldownMs = 1200;
constexpr float kAdaptiveRouteWaypointTolerance = 220.0f;
constexpr float kAdaptiveRouteWaypointMinimumTolerance = 90.0f;
constexpr float kAdaptiveRouteTargetDivergenceDistance = 200.0f;
constexpr float kAdaptiveGroupRetreatRange = 360.0f;

const char* combatDodgeMovementMethod(const PendingCombatAction& action) {
    return action.direction == "backward" ? "engine_direction_input" : "diagonal_backward_strafe_input";
}

const char* combatActionInputMethod(const PendingCombatAction& action) {
    return action.command == "combat_block" ? "game_parade_input" : combatDodgeMovementMethod(action);
}

bool classIsOrDerives(zCVob* vob, zCClassDef* expected);
void cancelQueuedCombatMessage(PendingCombatController& combat, oCNpc* player, const char* reason);
devbridge::combat::WeaponClass combatPlayerWeaponClass(oCNpc* player);
devbridge::combat::EnemyClass combatEnemyClass(oCNpc* target);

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
    std::string dialogueSpeaker;
    std::string dialogueTextSource;
    std::string dialogueSessionId;
    std::string dialogueNpc;
    std::string dialoguePlayer;
    json inventoryState = nullptr;
};

struct PendingTradeTransfer {
    bool active = false;
    zCWorld* world = nullptr;
    oCViewDialogTrade* dialog = nullptr;
    oCNpc* npc = nullptr;
    bool sourceIsPlayer = false;
    int itemInstance = -1;
    std::string nameId;
    int amount = 0;
    int playerGoldBefore = 0;
    int playerGoldAfterTransfer = 0;
    int playerItemCountBefore = 0;
    int playerItemCountAfterTransfer = 0;
    int npcItemCountBefore = 0;
    int npcItemCountAfterTransfer = 0;
    int npcTradeItemCountBefore = 0;
    int npcTradeItemCountAfterTransfer = 0;
};

std::deque<json> runtimeEvents;
std::uint64_t nextRuntimeEventId = 1;
std::deque<json> combatDamageHistory;
std::deque<devbridge::combat::DamageRecord> combatDamageIndex;
std::uint64_t nextCombatDamageEventId = 1;
std::unordered_map<std::string, json> npcAiObservationSnapshots;
std::deque<std::string> npcAiObservationOrder;
constexpr size_t kMaxNpcAiObservationSnapshots = 512;
std::unordered_map<std::string, json> journalObservationSnapshots;
std::deque<std::string> journalObservationOrder;
constexpr size_t kMaxJournalObservationSnapshots = 64;
json lastCombatActionResult = nullptr;
LifecycleSample lastLifecycleSample;
DWORD lastLifecycleSampleTick = 0;
bool runtimeEventRecording = false;
bool runtimeHumanCombatTraceEnabled = false;
size_t runtimeEventCapacity = kRuntimeEventCapacity;
std::uint64_t runtimeEventsDropped = 0;
struct HumanCombatTraceBaseline {
    bool valid = false;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    oCNpc* target = nullptr;
    std::string targetSelectionSource;
    bool playerEnemyMatchesTarget = false;
    bool targetEnemyMatchesPlayer = false;
    int targetHostileToPlayer = -1;
    int inputMask = -1;
    int playerFightMove = -1;
    int targetFightMove = -1;
    int playerHealth = -1;
    int targetHealth = -1;
    int playerWeaponMode = -1;
    int targetWeaponMode = -1;
    bool playerDefending = false;
    bool targetDefending = false;
    bool playerDead = false;
    bool targetDead = false;
    std::uint64_t lastSampleMs = 0;
};
HumanCombatTraceBaseline humanCombatTraceBaseline;
json lastSaveOperation = nullptr;
devbridge::ipc::OperationLedger saveOperations;
PendingTradeTransfer pendingTradeTransfer;
std::string pendingLoadOperationId;
zCWorld* pendingLoadStartWorld = nullptr;
oCNpc* pendingLoadStartPlayer = nullptr;
std::uint64_t engineLoadCompletedSerial = 0;
std::uint64_t pendingLoadStartSerial = 0;
unsigned int engineLoadDepth = 0;
const char* lastEngineLoadMethod = "";

bool combatActionPlayerDamagedSinceSubmission(oCNpc* playerNpc, std::uint64_t damageEventIdBefore) {
    if (!playerNpc) return false;
    const std::string playerId = vobHandle(playerNpc);
    for (const json& damage : combatDamageHistory) {
        if (damage.value("event_id", std::uint64_t{0}) > damageEventIdBefore &&
            damage.value("victim_vob_id", std::string{}) == playerId)
            return true;
    }
    return false;
}
bool combatActionPlayerDamagedByTargetSinceSubmission(oCNpc* playerNpc,
    const std::string& targetVobId, std::uint64_t damageEventIdBefore) {
    if (!playerNpc || targetVobId.empty()) return false;
    const std::string playerId = vobHandle(playerNpc);
    for (const json& damage : combatDamageHistory) {
        if (damage.value("event_id", std::uint64_t{0}) > damageEventIdBefore &&
            damage.value("victim_vob_id", std::string{}) == playerId &&
            damage.value("attacker_vob_id", std::string{}) == targetVobId &&
            damage.value("actual_hp_loss", 0) > 0)
            return true;
    }
    return false;
}
bool pendingLoadSawTransition = false;
std::uint64_t pendingLoadStartedMs = 0;
void updatePendingSaveLoad(bool loading);
std::uint64_t dialogueSessionGeneration = 0;
oCInformationManager* observedDialogueManager = nullptr;
oCInfo* observedDialogueInfo = nullptr;
oCNpc* observedDialogueNpc = nullptr;
bool observedDialogueActive = false;
std::uint64_t dialogueInactiveCandidateTick = 0;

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

bool dialogueManagerInfoActive(oCInformationManager* manager) {
    return manager && manager->Info && !manager->IsDone;
}

bool dialogueManagerSessionActive(oCInformationManager* manager) {
    if (dialogueManagerInfoActive(manager)) return true;
    return manager && !manager->IsDone &&
        (manager->IsWaitingForEnd || manager->IsWaitingForScript || manager->IsWaitingForOpen ||
         manager->IsWaitingForClose || manager->IsWaitingForSelection);
}

bool dialogueStatusViewActive(oCInformationManager* manager) {
    zCViewDialogChoice* view = manager ? manager->DlgStatus : nullptr;
    return view && view->IsActive() && view->ListTextLines.numInArray > 0;
}

bool dialogueChoiceViewActive(oCInformationManager* manager) {
    zCViewDialogChoice* view = manager ? manager->DlgChoice : nullptr;
    return view && view->IsActive() && manager->IsWaitingForSelection &&
        view->Choices > 0 && view->ListTextLines.numInArray > 0;
}

bool dialogueEngineSessionActive(oCInformationManager* manager) {
    return dialogueManagerSessionActive(manager) ||
        dialogueStatusViewActive(manager) || dialogueChoiceViewActive(manager);
}

bool dialogueIsActive(oCInformationManager* manager) {
    const bool active = dialogueEngineSessionActive(manager);
    if (active) {
        dialogueInactiveCandidateTick = 0;
        return true;
    }
    if (observedDialogueActive) {
        const std::uint64_t now = GetTickCount64();
        if (dialogueInactiveCandidateTick == 0) dialogueInactiveCandidateTick = now;
        if (now - dialogueInactiveCandidateTick < 500) return true;
    }
    dialogueInactiveCandidateTick = 0;
    return false;
}

bool conversationViewVisible() {
    oCInformationManager* manager = activeInformationManager();
    if (dialogueManagerInfoActive(manager)) return true;
    return dialogueStatusViewActive(manager) || dialogueChoiceViewActive(manager);
}

json npcDialogueStatus(oCNpc* npc) {
    oCInformationManager* manager = activeInformationManager();
    const bool managerActive = dialogueManagerSessionActive(manager);
    const bool infoActive = dialogueManagerInfoActive(manager);
    const bool viewVisible = conversationViewVisible();
    const bool participantLink = npc && npc->talkOther != nullptr;
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    const bool aiParticipant = npc && player && npc->state.parOther == player;
    const bool participant = npc && ((managerActive && (manager->Npc == npc || manager->Player == npc)) ||
                                     (viewVisible && (participantLink || aiParticipant)));
    zCVob* talkingTo = npc ? npc->talkOther : nullptr;
    if (!talkingTo && aiParticipant) talkingTo = npc->state.parOther;
    return { {"active", participant},
             {"manager_active", managerActive},
             {"manager_info_active", infoActive},
             {"conversation_view_visible", viewVisible},
             {"participant_link_active", participantLink},
             {"ai_participant_active", aiParticipant},
             {"talking_to", talkingTo ? vobReference(talkingTo) : json(nullptr)},
             {"can_talk_value", npc && std::isfinite(npc->canTalk) ? json(npc->canTalk) : json(nullptr)},
             {"info_available", npc && npc->info != nullptr} };
}

std::uint64_t observeDialogueSession(oCInformationManager* manager) {
    const bool live = dialogueEngineSessionActive(manager);
    if (live) {
        oCInfo* info = dialogueManagerInfoActive(manager) ? manager->Info : nullptr;
        oCNpc* npc = manager ? manager->Npc : nullptr;
        if (!observedDialogueActive || manager != observedDialogueManager ||
            info != observedDialogueInfo || npc != observedDialogueNpc) {
            ++dialogueSessionGeneration;
            if (dialogueSessionGeneration == 0) ++dialogueSessionGeneration;
        }
        observedDialogueActive = true;
        observedDialogueManager = manager;
        observedDialogueInfo = info;
        observedDialogueNpc = npc;
    } else if (observedDialogueActive && !dialogueIsActive(manager)) {
        observedDialogueActive = false;
        observedDialogueManager = nullptr;
        observedDialogueInfo = nullptr;
        observedDialogueNpc = nullptr;
    }
    return dialogueSessionGeneration;
}

std::string dialogueTopicName(oCInformationManager* manager) {
    if (!dialogueManagerInfoActive(manager)) return {};
    return transcode(manager->Info->name.ToChar(), 1250, CP_UTF8);
}

std::string dialogueDescription(oCInformationManager* manager) {
    if (!dialogueManagerInfoActive(manager)) return {};
    return transcode(manager->Info->pd.description.ToChar(), 1250, CP_UTF8);
}

// The game scrolls a long list. INF_ANSWER_MAX (6) is not its limit: with that limit the entries below
// the sixth one were missing, often with the one that ends the talk.
constexpr int kMaximumDialogueChoices = 64;

json dialogueChoiceRows(oCInformationManager* manager) {
    json rows = json::array();
    if (!dialogueIsActive(manager)) return rows;
    const std::uint64_t session = observeDialogueSession(manager);
    if (dialogueManagerInfoActive(manager)) {
        oCInfo* info = manager->Info;
        zCList<oCInfoChoice>* node = &info->listChoices;
        int index = 0;
        while (node && index < kMaximumDialogueChoices) {
            if (node->data) {
                const std::string topic = dialogueTopicName(manager);
                const std::string text = transcode(node->data->Text.ToChar(), 1250, CP_UTF8);
                const int function = node->data->Function;
                rows.push_back({{"choice_id", "d" + std::to_string(session) + ":" + topic + ":" +
                                    std::to_string(index) + ":" + std::to_string(function)},
                                {"index", index}, {"text", text}, {"function", function},
                                {"source", "information_manager"}});
                ++index;
            }
            node = node->next;
        }
        // The previous Info can remain set while the top-level topic view is shown.
        // Only use that view when the manager has returned to the info menu.
        if (!rows.empty() || manager->Mode != oCInformationManager::INFO_MGR_MODE_INFO)
            return rows;
    }

    zCViewDialogChoice* view = manager->DlgChoice;
    if (!view || !view->IsActive()) return rows;
    const int lineCount = std::clamp(view->ListTextLines.numInArray, 0, 64);
    const int choiceCount = std::clamp(view->Choices, 0, kMaximumDialogueChoices);
    int firstLine = std::clamp(view->LineStart, 0, lineCount);
    if (firstLine + choiceCount > lineCount && choiceCount <= lineCount)
        firstLine = lineCount - choiceCount;
    for (int index = 0; index < choiceCount; ++index) {
        const int lineIndex = firstLine + index;
        std::string text;
        if (lineIndex >= 0 && lineIndex < lineCount && view->ListTextLines.parray[lineIndex])
            text = transcode(view->ListTextLines.parray[lineIndex]->Text.ToChar(), 1250, CP_UTF8);
        rows.push_back({{"choice_id", "d" + std::to_string(session) + ":view:" +
                            std::to_string(index) + ":" + text},
                        {"index", index}, {"text", text}, {"function", nullptr},
                        {"source", "engine_choice_view"}});
    }
    return rows;
}

std::string dialogueViewLines(zCViewDialogChoice* view) {
    if (!view) return {};
    std::string result;
    const int count = std::clamp(view->ListTextLines.numInArray, 0, 64);
    for (int i = 0; i < count; ++i) {
        zCViewText2* line = view->ListTextLines.parray[i];
        if (!line) continue;
        const std::string text = transcode(line->Text.ToChar(), 1250, CP_UTF8);
        if (text.empty()) continue;
        if (!result.empty()) result.push_back('\n');
        result += devbridge::ipc::truncateUtf8(text, 512);
        if (result.size() > 2048) {
            result = devbridge::ipc::truncateUtf8(result, 2048);
            break;
        }
    }
    return result;
}

json dialogueScreenTextLines() {
    json rows = json::array();
    if (!screen) return rows;
    zCList<zCViewText>* node = &screen->textLines;
    int index = 0;
    while (node && index < 64) {
        zCViewText* line = node->data;
        if (line && line->timed) {
            const std::string text = transcode(line->text.ToChar(), 1250, CP_UTF8);
            if (!text.empty())
                rows.push_back({{"index", index}, {"text", devbridge::ipc::truncateUtf8(text, 512)},
                                {"x", line->posx}, {"y", line->posy},
                                {"timer", std::isfinite(line->timer) ? json(line->timer) : json(nullptr)},
                                {"in_print_window", line->inPrintWin != 0},
                                {"colored", line->colored != 0}});
        }
        node = node->next;
        ++index;
    }
    return rows;
}

json dialogueGameConversationTextLines() {
    json rows = json::array();
    zCView* view = ogame ? ogame->array_view[oCGame::GAME_VIEW_CONVERSATION] : nullptr;
    if (!view) return rows;
    zCList<zCViewText>* node = &view->textLines;
    int index = 0;
    while (node && index < 64) {
        zCViewText* line = node->data;
        if (line) {
            const std::string text = transcode(line->text.ToChar(), 1250, CP_UTF8);
            if (!text.empty())
                rows.push_back({{"index", index}, {"text", devbridge::ipc::truncateUtf8(text, 512)},
                                {"x", line->posx}, {"y", line->posy},
                                {"timer", std::isfinite(line->timer) ? json(line->timer) : json(nullptr)},
                                {"timed", line->timed != 0},
                                {"in_print_window", line->inPrintWin != 0}});
        }
        node = node->next;
        ++index;
    }
    std::stable_sort(rows.begin(), rows.end(), [](const json& left, const json& right) {
        return left.value("y", 0) < right.value("y", 0);
    });
    return rows;
}

std::string dialogueGameConversationSpeaker(oCInformationManager* manager) {
    const json lines = dialogueGameConversationTextLines();
    if (lines.size() < 2) return {};
    const std::string firstLine = lines.front().value("text", std::string{});
    if (firstLine.empty()) return {};
    oCNpc* npc = manager ? manager->Npc : nullptr;
    if (!npc && oCNpc::player) npc = oCNpc::player->state.parOther;
    if (npc) {
        for (int nameIndex = 0; nameIndex < 2; ++nameIndex) {
            const zSTRING displayName = npc->GetName(nameIndex);
            const std::string localizedName = transcode(displayName.ToChar(), 1250, CP_UTF8);
            if (!localizedName.empty() && localizedName == firstLine) return firstLine;
        }
    }
    return {};
}

std::string dialogueGameConversationText(oCInformationManager* manager) {
    const json lines = dialogueGameConversationTextLines();
    const bool hasSpeaker = !dialogueGameConversationSpeaker(manager).empty();
    std::string result;
    for (std::size_t index = hasSpeaker ? 1 : 0; index < lines.size(); ++index) {
        const json& line = lines[index];
        const std::string text = line.value("text", std::string{});
        if (text.empty()) continue;
        if (!result.empty()) result.push_back('\n');
        result += text;
        if (result.size() > 2048) {
            result = devbridge::ipc::truncateUtf8(result, 2048);
            break;
        }
    }
    return result;
}

std::string dialogueScreenText() {
    const json lines = dialogueScreenTextLines();
    std::string result;
    for (const json& line : lines) {
        const std::string text = line.value("text", std::string{});
        if (text.empty()) continue;
        if (!result.empty()) result.push_back('\n');
        result += text;
        if (result.size() > 2048) {
            result = devbridge::ipc::truncateUtf8(result, 2048);
            break;
        }
    }
    return result;
}

std::string dialogueViewText(oCInformationManager* manager) {
    if (!dialogueIsActive(manager) || !manager) return {};
    if (!manager->IsWaitingForSelection && manager->DlgStatus &&
        manager->DlgStatus->ListTextLines.numInArray > 0) {
        const std::string statusText = dialogueViewLines(manager->DlgStatus);
        if (!statusText.empty()) return statusText;
    }
    const std::string conversationText = dialogueGameConversationText(manager);
    if (!conversationText.empty()) return conversationText;
    return dialogueScreenText();
}

std::string dialogueViewTextSource(oCInformationManager* manager) {
    if (!dialogueIsActive(manager) || !manager) return {};
    if (!manager->IsWaitingForSelection && manager->DlgStatus &&
        manager->DlgStatus->ListTextLines.numInArray > 0 &&
        !dialogueViewLines(manager->DlgStatus).empty()) return "dialogue_status_view";
    if (!dialogueGameConversationText(manager).empty()) return "game_conversation_view";
    if (!dialogueScreenText().empty()) return "screen_timed_text";
    return {};
}

json playerInventorySnapshot(oCNpc* player) {
    if (!player) return nullptr;
    json items = json::object();
    int itemNodes = 0;
    bool truncated = false;
    zCListSort<oCItem>* node = &player->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item) continue;
        ++itemNodes;
        const std::string key = std::to_string(item->instanz);
        if (items.size() >= 512 && !items.contains(key)) {
            truncated = true;
            continue;
        }
        items[key] = items.value(key, 0) + std::max(0, item->amount);
    }
    if (items.empty()) {
        const int packedCount = std::clamp(player->inventory2.GetNumItemsInPackString(), 0, 4096);
        for (int slot = 0; slot < packedCount; ++slot) {
            zSTRING packedName;
            const int amount = player->inventory2.GetPackedItemBySlot(slot, packedName);
            const std::string instance = transcode(packedName.ToChar(), 1250, CP_UTF8);
            if (instance.empty() || amount <= 0) continue;
            const std::string key = "packed:" + std::to_string(slot) + ":" + instance;
            if (items.size() >= 512) { truncated = true; break; }
            items[key] = amount;
            ++itemNodes;
        }
    }
    const auto itemId = [](oCVob* vob) -> json {
        return vob && classIsOrDerives(vob, oCItem::classDef) ?
            json(vobHandle(static_cast<oCItem*>(vob))) : json(nullptr);
    };
    return {{"items", std::move(items)}, {"item_nodes", itemNodes}, {"truncated", truncated},
        {"equipment", {{"melee", itemId(player->GetEquippedMeleeWeapon())},
            {"ranged", itemId(player->GetEquippedRangedWeapon())}, {"armor", itemId(player->GetEquippedArmor())},
            {"right_hand", itemId(player->GetRightHand())}, {"left_hand", itemId(player->GetLeftHand())}}}};
}

std::string runtimeEventCaptureMode(const std::string& type) {
    if (type == "combat.damage_resolved" || type == "combat.parry_effect" ||
        type == "world.trigger_callback" || type == "world.mover_callback" ||
        type == "world.trigger_message" || type == "world.mover_message" || type == "world.codemaster_callback" ||
        type == "world.mob_trigger_callback" || type == "world.mob_untrigger_callback") return "engine_hook";
    if (type == "dialogue.advance_input_dispatched" || type == "combat.human_trace" ||
        type == "combat.action_input_processed" || type == "combat.action_effect_observed" ||
        type == "combat.block_observed" || type == "combat.target_ai_frame_observed")
        return "engine_frame_observation";
    if (type == "combat.attack_submitted" || type == "combat.block_submitted")
        return "controller_action_submission";
    if (type == "dialogue.choice_selected" || type == "trade.transfer_staged" ||
        type == "trade.transfer_rollback" || type == "trade.cancelled" ||
        type == "world.npc_observed" || type == "world.npc_state_transition" ||
        type == "world.journal_observed" || type == "world.journal_state_transition" ||
        type == "world.mob_observed" || type == "world.mover_observed" ||
        type == "world.trigger_observed" || type == "combat.blow_resolved")
        return "result_observation";
    if ((type.size() >= 10 && type.rfind("_submitted") == type.size() - 10) ||
        (type.size() >= 10 && type.rfind("_requested") == type.size() - 10) ||
        type == "combat.controller_started") return "api_submission";
    for (const char* suffix : {"_confirmed", "_unconfirmed", "_completed", "_failed"}) {
        const size_t length = std::char_traits<char>::length(suffix);
        if (type.size() >= length && type.rfind(suffix) == type.size() - length)
            return "result_observation";
    }
    if (type == "runtime.initialized" || type.rfind("world.", 0) == 0 ||
        type.rfind("player.", 0) == 0 || type.rfind("dialogue.", 0) == 0 ||
        type.rfind("pause.", 0) == 0 || type.rfind("save_load.", 0) == 0 ||
        type.rfind("menu.", 0) == 0)
        return "periodic_state_observation";
    return "plugin_observation";
}

void appendRuntimeEvent(const std::string& type, json details = json::object()) {
    if (!runtimeEventRecording) return;
    json event = {{"event_id", nextRuntimeEventId++}, {"time_unix_ms", unixTimeMs()}, {"type", type},
                  {"context", {{"world_ready", currentWorld() != nullptr},
                                {"world_generation", vobHandleRegistry.worldGeneration}}},
                  {"capture_mode", runtimeEventCaptureMode(type)}};
    if (runtimeHumanCombatTraceEnabled) {
        event["qpc_ticks"] = runtimePerfCounter();
        event["qpc_frequency"] = runtimePerfFrequency();
    }
    const std::string menuId = activeMenuName();
    if (!menuId.empty()) event["context"]["menu_id"] = menuId;
    if (details.is_object() && !details.empty()) event["details"] = std::move(details);

    auto isLowPriority = [](const json& candidate) {
        const std::string mode = candidate.value("capture_mode", std::string{});
        return mode == "periodic_state_observation" || mode == "plugin_observation" ||
            mode == "api_submission";
    };
    const bool incomingImportant = !isLowPriority(event);
    if (runtimeEvents.size() >= runtimeEventCapacity) {
        const auto replaceable = std::find_if(runtimeEvents.begin(), runtimeEvents.end(), isLowPriority);
        if (replaceable != runtimeEvents.end()) {
            runtimeEvents.erase(replaceable);
            ++runtimeEventsDropped;
        } else if (incomingImportant) {
            runtimeEvents.pop_front();
            ++runtimeEventsDropped;
        } else {
            ++runtimeEventsDropped;
            return;
        }
    }
    runtimeEvents.push_back(std::move(event));
}

void resetHumanCombatTraceBaseline() {
    humanCombatTraceBaseline = HumanCombatTraceBaseline{};
}

json humanCombatAnimations(oCNpc* npc) {
    json animations = json::array();
    zCModel* model = npc ? npc->GetModel() : nullptr;
    if (!model) return animations;
    for (int channel = 0; channel < zMDL_MAX_ANIS_PARALLEL; ++channel) {
        zCModelAniActive* active = model->aniChannels[channel];
        if (!active || !active->protoAni) continue;
        const zSTRING& name = active->protoAni->GetAniName();
        animations.push_back({{"channel", channel},
            {"name", transcode(name.ToChar(), 1250, CP_UTF8)},
            {"frame", std::isfinite(active->actFrame) ? json(active->actFrame) : json(nullptr)},
            {"frame_count", static_cast<int>(active->protoAni->numFrames)},
            {"fading_out", active->isFadingOut != 0}});
    }
    return animations;
}

void recordPendingBlockAnimationPhase(PendingCombatAction& action, oCNpc* player, oCNpc* target,
                                     const char* framePhase) {
    if (!action.active || action.command != "combat_block" || !action.waitForIncomingAttack ||
        !runtimeEventRecording || !player || !target || !framePhase) return;
    const std::uint64_t now = unixTimeMs();
    if (action.lastTargetAnimationSampleAtMs != 0 &&
        now >= action.lastTargetAnimationSampleAtMs &&
        now - action.lastTargetAnimationSampleAtMs < 120) return;
    const json targetAnimations = humanCombatAnimations(target);
    const json playerAnimations = humanCombatAnimations(player);
    oCAniCtrl_Human* animationController = player->GetAnictrl();
    const int canParade = animationController ? animationController->CanParade(target) : -1;
    json sample = {
        {"combat_action_id", action.id}, {"frame_phase", framePhase},
        {"sample_time_unix_ms", now}, {"elapsed_since_threat_ms", action.threatObservedAtMs != 0 && now >= action.threatObservedAtMs ?
            json(now - action.threatObservedAtMs) : json(nullptr)},
        {"target_vob_id", action.targetVobId},
        {"target_fight_move_id", target->GetCurrentFightMove()},
        {"target_enemy_is_player", target->enemy == player},
        {"target_distance", player->GetDistanceToVob(*target)},
        {"player_fight_move_id", player->GetCurrentFightMove()},
        {"player_defending", player->isDefending != 0}, {"player_can_parade_frames", canParade},
        {"target_animations", targetAnimations}, {"player_animations", playerAnimations}
    };
    const std::string signature = sample.dump();
    action.lastTargetAnimationSampleAtMs = now;
    action.lastTargetAnimationSampleSignature = signature;
    appendRuntimeEvent("combat.block_animation_phase", std::move(sample));
}

void recordHumanCombatTrace(oCNpc* player, zCVob* playerVob, int inputMask, std::uint64_t inputCounter) {
    try {
        if (!runtimeEventRecording || !runtimeHumanCombatTraceEnabled || inputMask < 0 || !player ||
            playerVob != player || player != oCNpc::player || !currentWorld() ||
            player->IsDead() || player->IsUnconscious()) return;

        oCNpc* target = player->enemy;
        const char* targetSelectionSource = "player_enemy";
        if (!target || target == player) {
            target = nullptr;
            zCVob* focus = player->GetFocusVob();
            target = focus && classIsOrDerives(focus, oCNpc::classDef) ? static_cast<oCNpc*>(focus) : nullptr;
            targetSelectionSource = "focus_vob";
        }
        if (!target || target == player) {
            resetHumanCombatTraceBaseline();
            return;
        }
        const bool targetDead = target->IsDead() != 0 || target->IsUnconscious() != 0;
        const HumanCombatTraceBaseline& priorBaseline = humanCombatTraceBaseline;
        if (targetDead && priorBaseline.valid && priorBaseline.world == currentWorld() &&
            priorBaseline.player == player && priorBaseline.target == target && priorBaseline.targetDead)
            return;
        const bool playerEnemyMatchesTarget = player->enemy == target;
        const bool targetEnemyMatchesPlayer = target->enemy == player;
        const int targetHostileToPlayer = target->IsHostile(player);
        if (!playerEnemyMatchesTarget && !targetEnemyMatchesPlayer && targetHostileToPlayer == 0) {
            resetHumanCombatTraceBaseline();
            return;
        }

        const int playerFightMove = player->GetCurrentFightMove();
        const int targetFightMove = target->GetCurrentFightMove();
        const int playerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
        const int targetHealth = target->GetAttribute(NPC_ATR_HITPOINTS);
        const int playerWeaponMode = player->GetWeaponMode();
        const int targetWeaponMode = target->GetWeaponMode();
        const bool playerDefending = player->isDefending != 0;
        const bool targetDefending = target->isDefending != 0;
        const bool playerDead = player->IsDead() != 0 || player->IsUnconscious() != 0;
        zCWorld* world = currentWorld();
        HumanCombatTraceBaseline& baseline = humanCombatTraceBaseline;
        const bool firstSample = !baseline.valid || baseline.world != world || baseline.player != player ||
            baseline.target != target;
        const bool inputChanged = firstSample || baseline.inputMask != inputMask;
        const bool targetRelationChanged = firstSample || baseline.targetSelectionSource != targetSelectionSource ||
            baseline.playerEnemyMatchesTarget != playerEnemyMatchesTarget ||
            baseline.targetEnemyMatchesPlayer != targetEnemyMatchesPlayer ||
            baseline.targetHostileToPlayer != targetHostileToPlayer;
        const bool stateChanged = firstSample || targetRelationChanged || baseline.playerFightMove != playerFightMove ||
            baseline.targetFightMove != targetFightMove || baseline.playerHealth != playerHealth ||
            baseline.targetHealth != targetHealth || baseline.playerWeaponMode != playerWeaponMode ||
            baseline.targetWeaponMode != targetWeaponMode || baseline.playerDefending != playerDefending ||
            baseline.targetDefending != targetDefending || baseline.playerDead != playerDead ||
            baseline.targetDead != targetDead;
        const std::uint64_t now = unixTimeMs();
        const bool periodicSample = firstSample || now < baseline.lastSampleMs || now - baseline.lastSampleMs >= 100;
        if (!inputChanged && !stateChanged && !periodicSample) return;

        json reasons = json::array();
        if (firstSample) reasons.push_back("baseline");
        else {
            if (inputChanged) reasons.push_back("input_transition");
            if (stateChanged) reasons.push_back("engine_state_transition");
            if (periodicSample) reasons.push_back("periodic_sample");
        }
        const auto held = [inputMask](int mask) { return (inputMask & mask) != 0; };
        const zSTRING playerBodyState = player->GetBodyStateName();
        const zSTRING targetBodyState = target->GetBodyStateName();
        oCAniCtrl_Human* playerAnimation = player->GetAnictrl();
        oCAniCtrl_Human* targetAnimation = target->GetAnictrl();
        const int playerCanParadeTargetRaw = !targetDead && playerAnimation ?
            playerAnimation->CanParade(target) : -1;
        const float distance = player->GetDistanceToVob(*target);
        appendRuntimeEvent("combat.human_trace", {
            {"source", "oCAIHuman::DoAI"},
            {"input_qpc_ticks", inputCounter},
            {"sample_reasons", std::move(reasons)},
            {"input_mask", inputMask},
            {"input_source", "zCInput::GetState mapped game actions; physical key identity is not available"},
            {"input", {{"GAME_ACTION", held(kHumanCombatTraceAction)},
                {"GAME_UP", held(kHumanCombatTraceUp)}, {"GAME_DOWN", held(kHumanCombatTraceDown)},
                {"GAME_LEFT", held(kHumanCombatTraceLeft)}, {"GAME_RIGHT", held(kHumanCombatTraceRight)},
                {"GAME_STRAFELEFT", held(kHumanCombatTraceStrafeLeft)},
                {"GAME_STRAFERIGHT", held(kHumanCombatTraceStrafeRight)},
                {"GAME_PARADE", held(kHumanCombatTraceParade)}, {"GAME_SLOW", held(kHumanCombatTraceSlow)}}},
            {"player", {{"vob_id", vobHandle(player)}, {"position", vec(vobPosition(player))},
                {"forward_world", vec(player->GetAtVectorWorld())}, {"fight_range", player->GetFightRange()},
                {"health", playerHealth}, {"dead_or_unconscious", playerDead},
                {"fight_move_id", playerFightMove}, {"defending", playerDefending},
                {"weapon_mode_raw", playerWeaponMode},
                {"animation_weapon_mode_raw", playerAnimation ? json(playerAnimation->wmode) : json(nullptr)},
                {"body_state", transcode(playerBodyState.ToChar(), 1250, CP_UTF8)},
                {"movement_locked", player->IsMovLock() != 0}, {"animations", humanCombatAnimations(player)}}},
            {"target_selection", {{"source", targetSelectionSource},
                {"player_enemy_matches_target", playerEnemyMatchesTarget},
                {"target_enemy_matches_player", targetEnemyMatchesPlayer},
                {"target_is_hostile_to_player", targetHostileToPlayer != 0},
                {"target_is_hostile_to_player_raw", targetHostileToPlayer}}},
            {"target", {{"vob_id", vobHandle(target)}, {"name", vobNameUtf8(target)},
                {"position", vec(vobPosition(target))}, {"forward_world", vec(target->GetAtVectorWorld())},
                {"fight_range", target->GetFightRange()}, {"health", targetHealth},
                {"dead_or_unconscious", targetDead}, {"fight_move_id", targetFightMove},
                {"defending", targetDefending}, {"weapon_mode_raw", targetWeaponMode},
                {"animation_weapon_mode_raw", targetAnimation ? json(targetAnimation->wmode) : json(nullptr)},
                {"body_state", transcode(targetBodyState.ToChar(), 1250, CP_UTF8)},
                {"animations", humanCombatAnimations(target)}}},
            {"distance", std::isfinite(distance) ? json(distance) : json(nullptr)},
            {"player_can_parade_target", playerCanParadeTargetRaw >= 0 ?
                json(playerCanParadeTargetRaw != 0) : json(nullptr)},
            {"player_can_parade_target_raw", playerCanParadeTargetRaw >= 0 ?
                json(playerCanParadeTargetRaw) : json(nullptr)},
            {"sample_interval_ms", 100}});

        baseline.valid = true;
        baseline.world = world;
        baseline.player = player;
        baseline.target = target;
        baseline.targetSelectionSource = targetSelectionSource;
        baseline.playerEnemyMatchesTarget = playerEnemyMatchesTarget;
        baseline.targetEnemyMatchesPlayer = targetEnemyMatchesPlayer;
        baseline.targetHostileToPlayer = targetHostileToPlayer;
        baseline.inputMask = inputMask;
        baseline.playerFightMove = playerFightMove;
        baseline.targetFightMove = targetFightMove;
        baseline.playerHealth = playerHealth;
        baseline.targetHealth = targetHealth;
        baseline.playerWeaponMode = playerWeaponMode;
        baseline.targetWeaponMode = targetWeaponMode;
        baseline.playerDefending = playerDefending;
        baseline.targetDefending = targetDefending;
        baseline.playerDead = playerDead;
        baseline.targetDead = targetDead;
        baseline.lastSampleMs = now;
    } catch (...) {
        runtimeHumanCombatTraceEnabled = false;
        resetHumanCombatTraceBaseline();
    }
}

void recordNpcInspectionEvents(const json& inspection) {
    if (!inspection.value("ok", false)) return;
    appendRuntimeEvent("world.npc_observed", inspection);
    if (!runtimeEventRecording) return;

    const std::string npcId = inspection.value("vob_id", std::string{});
    if (npcId.empty()) return;
    const std::string cacheKey = std::to_string(vobHandleRegistry.worldGeneration) + ":" + npcId;
    const json ai = inspection.value("ai", json::object());
    const json perception = inspection.value("perception", json::object());
    const json life = inspection.value("life", json::object());
    const json combat = inspection.value("combat", json::object());
    const auto referenceIdentity = [](const json& reference) -> json {
        if (!reference.is_object()) return nullptr;
        return json{{"name", reference.value("name", std::string{})},
                    {"class", reference.value("class", std::string{})}};
    };
    const json signature = {
        {"dead", life.value("dead", false)},
        {"unconscious", life.value("unconscious", false)},
        {"state_id", ai.value("state_id", -1)},
        {"state", ai.value("state", std::string{})},
        {"routine", ai.value("routine", std::string{})},
        {"routine_active", ai.value("routine_active", false)},
        {"current_action", ai.value("current_action", std::string{})},
        {"next_action", ai.value("next_action", std::string{})},
        {"action_phase", ai.value("action_phase", -1)},
        {"target_position", ai.value("target_position", json(nullptr))},
        {"other_npc", referenceIdentity(ai.value("other_npc", json(nullptr)))},
        {"victim_npc", referenceIdentity(ai.value("victim_npc", json(nullptr)))},
        {"item", referenceIdentity(ai.value("item", json(nullptr)))},
        {"waypoint_name", inspection.value("waypoint_name", std::string{})},
        {"combat_enemy", referenceIdentity(combat.value("enemy", json(nullptr)))},
        {"combat_enemy_hostile", combat.value("enemy_hostile", false)},
        {"combat_focus", referenceIdentity(combat.value("focus", json(nullptr)))},
        {"perception_active_raw", perception.value("active_raw", -1)}
    };

    auto previous = npcAiObservationSnapshots.find(cacheKey);
    if (previous == npcAiObservationSnapshots.end()) {
        if (npcAiObservationSnapshots.size() >= kMaxNpcAiObservationSnapshots &&
            !npcAiObservationOrder.empty()) {
            npcAiObservationSnapshots.erase(npcAiObservationOrder.front());
            npcAiObservationOrder.pop_front();
        }
        npcAiObservationOrder.push_back(cacheKey);
        npcAiObservationSnapshots.emplace(cacheKey, signature);
        return;
    }
    if (previous->second == signature) return;

    appendRuntimeEvent("world.npc_state_transition", {
        {"vob_id", npcId}, {"name", inspection.value("name", std::string{})},
        {"before", previous->second}, {"after", signature},
        {"observation_method", "npc_inspect_sampling"}});
    previous->second = signature;
}

void recordJournalReadEvents(const json& observation) {
    if (!runtimeEventRecording || !observation.value("ok", false) ||
        !observation.value("available", false) || !observation.contains("topics") ||
        !observation["topics"].is_array()) return;

    const std::string section = observation.value("section", std::string("all"));
    const int offset = observation.value("offset", 0);
    const int limit = observation.value("limit", 0);
    const int total = observation.value("total", 0);
    json topics = json::array();
    for (const json& topic : observation["topics"]) {
        if (!topic.is_object()) continue;
        const json entries = topic.value("entries", json::array());
        const std::string entriesJson = entries.dump();
        std::uint64_t fingerprint = 14695981039346656037ull;
        for (const unsigned char byte : entriesJson) {
            fingerprint ^= byte;
            fingerprint *= 1099511628211ull;
        }
        topics.push_back({
            {"title", topic.value("title", std::string{})},
            {"section", topic.value("section", std::string("unknown"))},
            {"status", topic.value("status", std::string("unknown"))},
            {"status_id", topic.value("status_id", -1)},
            {"entry_count", entries.is_array() ? entries.size() : 0},
            {"entries_fingerprint", std::to_string(fingerprint)}
        });
    }
    const json signature = {{"total", total}, {"topics", topics}};
    const std::string cacheKey = std::to_string(vobHandleRegistry.worldGeneration) + ":" +
        section + ":" + std::to_string(offset) + ":" + std::to_string(limit);
    appendRuntimeEvent("world.journal_observed", {
        {"section", section}, {"offset", offset}, {"limit", limit}, {"total", total},
        {"topic_count", topics.size()}, {"topics", topics},
        {"observation_method", "journal_read_sampling"}});

    auto previous = journalObservationSnapshots.find(cacheKey);
    if (previous == journalObservationSnapshots.end()) {
        if (journalObservationSnapshots.size() >= kMaxJournalObservationSnapshots &&
            !journalObservationOrder.empty()) {
            journalObservationSnapshots.erase(journalObservationOrder.front());
            journalObservationOrder.pop_front();
        }
        journalObservationOrder.push_back(cacheKey);
        journalObservationSnapshots.emplace(cacheKey, signature);
        return;
    }
    if (previous->second == signature) return;

    appendRuntimeEvent("world.journal_state_transition", {
        {"section", section}, {"offset", offset}, {"limit", limit},
        {"before", previous->second}, {"after", signature},
        {"observation_method", "journal_read_sampling"}});
    previous->second = signature;
}

void recordCombatParadeEffect(oCAniCtrl_Human* animationController, oCNpc* attacker,
                              int playerHealthBefore, bool playerDefendingBefore,
                              int playerFightMoveBefore) {
    oCNpc* player = oCNpc::player;
    if (!player || !animationController || player->GetAnictrl() != animationController) return;
    const int playerFightMoveAfter = player->GetCurrentFightMove();
    const bool playerDefendingAfter = player->isDefending != 0;
    const int attackerFightMove = attacker ? attacker->GetCurrentFightMove() : -1;
    const bool playerParadeEffectAttributedToDefense =
        devbridge::combat::isPlayerParadeEffectAttributableToDefense(
            playerDefendingBefore, playerFightMoveBefore == oCNpc::NPC_FIGHTMOVE_PARADE,
            playerDefendingAfter, playerFightMoveAfter == oCNpc::NPC_FIGHTMOVE_PARADE,
            attackerFightMove == oCNpc::NPC_FIGHTMOVE_PARADE);
    const bool targetMatchesController = pendingCombatController.active &&
        pendingCombatController.player == player && pendingCombatController.world == currentWorld() &&
        attacker && pendingCombatController.target == attacker;
    if (targetMatchesController && playerParadeEffectAttributedToDefense) {
        ++pendingCombatController.blockParryEffects;
        pendingCombatController.lastEffectiveBlockAtMs = unixTimeMs();
        if (pendingCombatController.blockAttemptPending)
            ++pendingCombatController.blockParryEffectsThisAttempt;
    }
    const int playerHealthAfter = player->GetAttribute(NPC_ATR_HITPOINTS);
    appendRuntimeEvent("combat.parry_effect", {
        {"source", "oCAniCtrl_Human::StartParadeEffects"},
        {"controller_active", targetMatchesController},
        {"player_defensive_attribution_confirmed", playerParadeEffectAttributedToDefense},
        {"combat_id", targetMatchesController ? json(pendingCombatController.combatId) : json(nullptr)},
        {"target_vob_id", attacker ? json(vobHandle(attacker)) : json(nullptr)},
        {"attacker_name", attacker ? json(vobNameUtf8(attacker)) : json(nullptr)},
        {"attacker_fight_move_id", attacker ? json(attackerFightMove) : json(nullptr)},
        {"attacker_in_parade_move", attackerFightMove == oCNpc::NPC_FIGHTMOVE_PARADE},
        {"distance", attacker ? json(player->GetDistanceToVob(*attacker)) : json(nullptr)},
        {"player_health_before", playerHealthBefore}, {"player_health_after", playerHealthAfter},
        {"player_defending_before", playerDefendingBefore},
        {"player_defending_after", playerDefendingAfter},
        {"player_fight_move_before", playerFightMoveBefore},
        {"player_fight_move_after", playerFightMoveAfter}});
}

void recordResolvedNpcDamage(oCNpc* victim, int healthBefore, bool victimDefendingBeforeDamage,
                             int victimFightMoveBeforeDamage, int victimCanParadeAttackerBeforeDamage,
                             const oCNpc::oSDamageDescriptor& damage) {
    if (!victim || healthBefore < 0) return;
    const int healthAfter = victim->GetAttribute(NPC_ATR_HITPOINTS);
    const int actualLoss = std::max(0, healthBefore - healthAfter);
    const int maximumHealth = victim->GetAttribute(NPC_ATR_HITPOINTSMAX);
    const std::uint64_t eventId = nextCombatDamageEventId++;
    oCNpc* attackerNpc = damage.pNpcAttacker;
    if (actualLoss > 0 && victim == pendingCombatController.player &&
        pendingCombatController.active && pendingCombatController.adaptive &&
        pendingCombatController.blockAttemptPending &&
        attackerNpc && attackerNpc == pendingCombatController.target &&
        pendingCombatController.blockParryEffectsThisAttempt == 0) {
        pendingCombatController.adaptiveDodgeFallback = true;
        pendingCombatController.adaptiveDefenseActiveForAttackCycle = false;
        appendRuntimeEvent("combat.adaptive_guard_failed", {
            {"combat_id", pendingCombatController.combatId},
            {"target_vob_id", pendingCombatController.targetVobId},
            {"attacker_fight_move_id", attackerNpc->GetCurrentFightMove()},
            {"player_fight_move_id", victimFightMoveBeforeDamage},
            {"distance", victim->GetDistanceToVob(*attackerNpc)},
            {"actual_hp_loss", actualLoss},
            {"defending_before_damage", victimDefendingBeforeDamage},
            {"parry_effects_this_attempt", pendingCombatController.blockParryEffectsThisAttempt},
            {"fallback_reason", "damage_during_active_defend_attempt_without_parry_effect"},
            {"next_cycle_action", "dodge"}});
    }
    oCItem* weapon = damage.pItemWeapon;
    json victimFacingHorizontal = nullptr;
    json victimFacingDotToAttacker = nullptr;
    zVEC3 victimFacingUnit;
    if (unitHorizontalDirection(victim->GetAtVectorWorld(), victimFacingUnit)) {
        victimFacingHorizontal = vec(victimFacingUnit);
        if (attackerNpc) {
            const zVEC3 victimPosition = vobPosition(victim);
            const zVEC3 attackerPosition = vobPosition(attackerNpc);
            const zVEC3 attackerDirection(attackerPosition.n[0] - victimPosition.n[0], 0.0f,
                attackerPosition.n[2] - victimPosition.n[2]);
            zVEC3 attackerDirectionUnit;
            if (unitHorizontalDirection(attackerDirection, attackerDirectionUnit)) {
                const float facingDot = victimFacingUnit.n[0] * attackerDirectionUnit.n[0] +
                    victimFacingUnit.n[2] * attackerDirectionUnit.n[2];
                if (std::isfinite(facingDot)) victimFacingDotToAttacker = facingDot;
            }
        }
    }
    json record = {
        {"event_id", eventId}, {"time_unix_ms", unixTimeMs()}, {"source", "oCNpc::OnDamage"},
        {"victim_vob_id", vobHandle(victim)}, {"victim_name", vobNameUtf8(victim)},
        {"victim_is_player", victim == oCNpc::player}, {"attacker_vob_id", attackerNpc ? json(vobHandle(attackerNpc)) : json(nullptr)},
        {"attacker_name", attackerNpc ? json(vobNameUtf8(attackerNpc)) : json(nullptr)},
        {"attacker_attribution", attackerNpc ? "engine_reported_npc" : "unavailable"},
        {"attacker_fight_move_id", attackerNpc ? json(attackerNpc->GetCurrentFightMove()) : json(nullptr)},
        {"attacker_distance_at_resolution", attackerNpc ? json(victim->GetDistanceToVob(*attackerNpc)) : json(nullptr)},
        {"victim_facing_horizontal", victimFacingHorizontal},
        {"victim_facing_dot_to_attacker", victimFacingDotToAttacker},
        {"health_before", healthBefore}, {"health_after", healthAfter}, {"health_max", maximumHealth},
        {"actual_hp_loss", actualLoss}, {"hp_loss_confirmed", actualLoss > 0},
        {"engine_damage_total", std::isfinite(damage.fDamageTotal) ? json(damage.fDamageTotal) : json(nullptr)},
        {"engine_damage_effective", std::isfinite(damage.fDamageEffective) ? json(damage.fDamageEffective) : json(nullptr)},
        {"damage_mode", damage.enuModeDamage}, {"weapon_mode", damage.enuModeWeapon},
        {"victim_defending_before_damage", victimDefendingBeforeDamage},
        {"victim_fight_move_before_damage", victimFightMoveBeforeDamage >= 0 ? json(victimFightMoveBeforeDamage) : json(nullptr)},
        {"victim_can_parade_attacker_before_damage", victimCanParadeAttackerBeforeDamage >= 0 ?
            json(victimCanParadeAttackerBeforeDamage != 0) : json(nullptr)},
        {"victim_defending_at_resolution", victim->isDefending != 0},
        {"victim_fight_move_id", victim->GetCurrentFightMove()},
        {"unconscious_after", victim->IsUnconscious() != 0}, {"dead_after", victim->IsDead() != 0}
    };
    if (weapon) {
        const zSTRING weaponInstance = weapon->GetInstanceName();
        record["weapon"] = json{{"name", vobNameUtf8(weapon)},
            {"instance", transcode(weaponInstance.ToChar(), 1250, CP_UTF8)}};
    } else {
        record["weapon"] = nullptr;
    }
    combatDamageHistory.push_back(record);
    devbridge::combat::DamageRecord indexedRecord;
    indexedRecord.eventId = eventId;
    indexedRecord.victimVobId = record.value("victim_vob_id", std::string{});
    if (attackerNpc) indexedRecord.attackerVobId = record.value("attacker_vob_id", std::string{});
    indexedRecord.actualHpLoss = actualLoss;
    combatDamageIndex.push_back(std::move(indexedRecord));
    while (combatDamageHistory.size() > 128) combatDamageHistory.pop_front();
    while (combatDamageIndex.size() > 128) combatDamageIndex.pop_front();
    appendRuntimeEvent("combat.damage_resolved", record);
}

void recordPendingCombatActionCompletion() {
    if (!pendingCombatAction.active) return;
    const PendingCombatAction action = pendingCombatAction;
    int playerHealthAfter = -1;
    int targetHealthAfter = -1;
    int weaponModeAfter = -1;
    zVEC3 playerPositionAfter(0, 0, 0);
    float playerPositionDelta = -1.0f;
    bool playerPositionAfterValid = false;
    if (currentWorld() == action.world && oCNpc::player == action.player) {
        playerHealthAfter = action.player->GetAttribute(NPC_ATR_HITPOINTS);
        weaponModeAfter = action.player->GetWeaponMode();
        playerPositionAfter = vobPosition(action.player);
        playerPositionAfterValid = true;
        if (action.playerPositionBeforeValid)
            playerPositionDelta = distanceBetween(action.playerPositionBefore, playerPositionAfter);
        if (!action.targetVobId.empty()) {
            zCVob* live = resolveVobHandle(action.targetVobId, action.world);
            if (live && classIsOrDerives(live, oCNpc::classDef))
                targetHealthAfter = static_cast<oCNpc*>(live)->GetAttribute(NPC_ATR_HITPOINTS);
        }
    }
    const bool playerDamagedAfterInput = action.command == "combat_dodge" &&
        combatActionPlayerDamagedSinceSubmission(action.player, action.damageEventIdAtInput);
    lastCombatActionResult = {
        {"id", action.id}, {"command", action.command}, {"status", "input_processed"},
        {"target_vob_id", action.targetVobId.empty() ? json(nullptr) : json(action.targetVobId)},
        {"input", action.inputKey}, {"secondary_input", action.secondaryInputKey ? json(action.secondaryInputKey) : json(nullptr)},
        {"control_ai_frames", action.controlAiFrames}, {"player_health_before", action.playerHealthBefore},
        {"player_health_after", playerHealthAfter}, {"target_health_before", action.targetHealthBefore},
        {"target_health_after", targetHealthAfter}, {"weapon_mode_before", action.weaponModeBefore},
        {"weapon_mode_after", weaponModeAfter}, {"damage_event_id_before", action.damageEventIdBefore},
        {"input_released", true}, {"player_defending_observed", action.playerDefendingObserved},
        {"message_submitted", action.command == "combat_block" ? json(action.blockMessageSubmitted) : json(nullptr)},
        {"direction", action.direction},
        {"movement_method", combatActionInputMethod(action)},
        {"wait_for_attack", action.waitForIncomingAttack},
        {"effect_confirmed", false}
    };
    if (action.waitForIncomingAttack) {
        lastCombatActionResult["attack_move_observed"] = action.targetAttackMoveObserved;
        lastCombatActionResult["attack_distance_observed"] = action.targetAttackDistanceObserved >= 0.0f ?
            json(action.targetAttackDistanceObserved) : json(nullptr);
        lastCombatActionResult["attack_move_at_input"] = action.targetAttackMoveAtInput;
        lastCombatActionResult["attack_distance_at_input"] = action.targetAttackDistanceAtInput >= 0.0f ?
            json(action.targetAttackDistanceAtInput) : json(nullptr);
        lastCombatActionResult["target_hostile_at_input"] = action.targetHostileAtInput;
        lastCombatActionResult["threat_wait_ms"] = action.threatObservedAtMs > action.submittedAtMs ?
            action.threatObservedAtMs - action.submittedAtMs : 0;
        lastCombatActionResult["input_processed_at_unix_ms"] = action.inputProcessedAtMs;
        lastCombatActionResult["attack_windows_missed"] = action.attackWindowsMissed;
        lastCombatActionResult["attack_move_rejected_before_input"] = action.lastAttackMoveRejected;
    }
    if (action.target && targetHealthAfter >= 0 && action.targetHealthBefore >= 0)
        lastCombatActionResult["hp_delta"] = action.targetHealthBefore - targetHealthAfter;
    if (action.command == "weapon_draw")
        lastCombatActionResult["effect_confirmed"] = npcWeaponModeIsDrawn(weaponModeAfter);
    else if (action.command == "weapon_sheath")
        lastCombatActionResult["effect_confirmed"] = weaponModeAfter == WMODE_NONE;
    else if (action.command == "combat_attack")
        lastCombatActionResult["effect_confirmed"] = targetHealthAfter >= 0 &&
            action.targetHealthBefore > targetHealthAfter;
    else if (action.command == "combat_block")
        lastCombatActionResult["defense_state_observed"] = action.playerDefendingObserved;
    if (action.command == "combat_block" && action.waitForIncomingAttack) {
        lastCombatActionResult["defend_message_submitted"] = action.blockDefendMessageSubmitted;
        lastCombatActionResult["parade_message_submitted"] = action.blockParadeMessageSubmitted;
        lastCombatActionResult["player_can_parade_frames"] = action.playerCanParadeFrames;
        lastCombatActionResult["attack_cycles_observed"] = action.blockAttackCyclesObserved;
    } else if (action.command == "combat_dodge") {
        const bool movementObserved = std::isfinite(playerPositionDelta) && playerPositionDelta > 1.0f;
        const std::uint64_t inputProcessedAtMs = action.waitForIncomingAttack ?
            action.inputProcessedAtMs : unixTimeMs();
        lastCombatActionResult["player_position_before"] = action.playerPositionBeforeValid ?
            vec(action.playerPositionBefore) : json(nullptr);
        lastCombatActionResult["player_position_after"] = playerPositionAfterValid ?
            vec(playerPositionAfter) : json(nullptr);
        lastCombatActionResult["player_position_delta"] = playerPositionDelta >= 0.0f ?
            json(playerPositionDelta) : json(nullptr);
        lastCombatActionResult["movement_observed"] = movementObserved;
        lastCombatActionResult["player_damage_before_input"] = action.preInputDamageObserved;
        lastCombatActionResult["player_damage_after_input"] = playerDamagedAfterInput;
        lastCombatActionResult["player_health_at_input"] = action.playerHealthAtInput;
        lastCombatActionResult["player_damage_since_submission"] =
            action.preInputDamageObserved || playerDamagedAfterInput;
        lastCombatActionResult["effect_confirmation_basis"] =
            "player_position_delta_over_1_without_player_damage_within_observation_window";
        // Movement and absence of damage are provisional until the full post-release
        // observation window has elapsed.
        lastCombatActionResult["effect_confirmed"] = false;
        lastCombatActionResult["input_processed_at_unix_ms"] = inputProcessedAtMs;
        lastCombatActionResult["effect_observation_window_ms"] = 250;
        const std::uint64_t observationStartedAtMs = unixTimeMs();
        lastCombatActionResult["input_released_at_unix_ms"] = observationStartedAtMs;
        lastCombatActionResult["effect_observation_started_at_unix_ms"] = observationStartedAtMs;
        if (playerDamagedAfterInput) {
            lastCombatActionResult["effect_observation_status"] = "complete";
            lastCombatActionResult["effect_observation_reason"] = "player_damaged_during_input";
            lastCombatActionResult["effect_observation_completed_at_unix_ms"] = observationStartedAtMs;
        } else {
            lastCombatActionResult["effect_observation_status"] = "pending";
            pendingCombatDodgeObservation.active = true;
            pendingCombatDodgeObservation.id = action.id;
            pendingCombatDodgeObservation.world = action.world;
            pendingCombatDodgeObservation.player = action.player;
            pendingCombatDodgeObservation.playerPositionBefore = action.playerPositionBefore;
            pendingCombatDodgeObservation.damageEventIdBefore = action.damageEventIdAtInput;
            pendingCombatDodgeObservation.deadlineMs = observationStartedAtMs + 250;
        }
    }
    appendRuntimeEvent("combat.action_input_processed", lastCombatActionResult);
    releaseCombatActionBlockInput(pendingCombatAction);
    pendingCombatAction = PendingCombatAction{};
}

void updatePendingCombatDodgeObservation(bool forceFinalize) {
    if (!pendingCombatDodgeObservation.active) return;
    PendingCombatDodgeObservation& observation = pendingCombatDodgeObservation;
    if (!lastCombatActionResult.is_object() ||
        lastCombatActionResult.value("id", std::string{}) != observation.id) {
        observation = PendingCombatDodgeObservation{};
        return;
    }

    const std::uint64_t now = unixTimeMs();
    if (currentWorld() != observation.world || oCNpc::player != observation.player) {
        lastCombatActionResult["effect_observation_status"] = "unavailable";
        lastCombatActionResult["effect_observation_reason"] = "world_or_player_changed";
        lastCombatActionResult["effect_confirmed"] = false;
        lastCombatActionResult["effect_observation_completed_at_unix_ms"] = now;
        appendRuntimeEvent("combat.action_effect_observed", lastCombatActionResult);
        observation = PendingCombatDodgeObservation{};
        return;
    }

    const zVEC3 positionAfter = vobPosition(observation.player);
    const float positionDelta = distanceBetween(observation.playerPositionBefore, positionAfter);
    const bool withinWindow = now <= observation.deadlineMs;
    const bool movementObserved = std::isfinite(positionDelta) && positionDelta > 1.0f;
    const std::string playerId = vobHandle(observation.player);
    bool playerDamaged = false;
    for (const json& damage : combatDamageHistory) {
        if (damage.value("event_id", std::uint64_t{0}) > observation.damageEventIdBefore &&
            damage.value("victim_vob_id", std::string{}) == playerId &&
            damage.value("time_unix_ms", std::uint64_t{0}) <= observation.deadlineMs) {
            playerDamaged = true;
            break;
        }
    }

    lastCombatActionResult["player_position_after"] = vec(positionAfter);
    lastCombatActionResult["player_position_delta"] = positionDelta >= 0.0f ?
        json(positionDelta) : json(nullptr);
    lastCombatActionResult["movement_observed"] = movementObserved;
    const bool playerDamagedBeforeInput = lastCombatActionResult.value("player_damage_before_input", false);
    lastCombatActionResult["player_damage_after_input"] = playerDamaged;
    lastCombatActionResult["player_damage_since_submission"] = playerDamagedBeforeInput || playerDamaged;
    const bool complete = now >= observation.deadlineMs || forceFinalize;
    if (!complete) {
        lastCombatActionResult["effect_confirmed"] = false;
        lastCombatActionResult["effect_observation_status"] = "pending";
        return;
    }

    lastCombatActionResult["effect_observation_status"] =
        forceFinalize && now < observation.deadlineMs ? "interrupted" : "complete";
    if (forceFinalize && now < observation.deadlineMs)
        lastCombatActionResult["effect_observation_reason"] = "a_new_action_interrupted_observation";
    else if (!withinWindow && !movementObserved)
        lastCombatActionResult["effect_observation_reason"] = "observation_window_elapsed";
    lastCombatActionResult["effect_confirmed"] = movementObserved && !playerDamaged &&
        (!forceFinalize || now >= observation.deadlineMs);
    lastCombatActionResult["effect_observation_completed_at_unix_ms"] = now;
    appendRuntimeEvent("combat.action_effect_observed", lastCombatActionResult);
    observation = PendingCombatDodgeObservation{};
}

void processPendingCombatDodgeObservation() {
    updatePendingCombatDodgeObservation(false);
}

json damageHistoryResponse(const json& request) {
    const int after = boundedRequestInt(request, "after_event_id", 0, 0, std::numeric_limits<int>::max());
    const int limit = boundedRequestInt(request, "limit", 64, 1, 128);
    json rows = json::array();
    const std::uint64_t oldest = combatDamageHistory.empty() ? nextCombatDamageEventId :
        combatDamageHistory.front().value("event_id", std::uint64_t{0});
    for (const json& event : combatDamageHistory) {
        if (event.value("event_id", std::uint64_t{0}) <= static_cast<std::uint64_t>(after)) continue;
        rows.push_back(event);
        if (static_cast<int>(rows.size()) >= limit) break;
    }
    return {{"ok", true}, {"available", true}, {"source", "oCNpc::OnDamage"},
            {"events", std::move(rows)}, {"oldest_event_id", oldest},
            {"latest_event_id", nextCombatDamageEventId - 1},
            {"overflow", after > 0 && static_cast<std::uint64_t>(after) + 1 < oldest}};
}

bool combatControlsBlocked(oCNpc* player) {
    oCInformationManager* manager = activeInformationManager();
    return !gameMan || !gameMan->IsGameRunning() || !currentWorld() || !player ||
        player->IsDead() || player->IsUnconscious() || (ogame && (ogame->inLoadSaveGame || ogame->inLevelChange ||
        ogame->IsOnPause() || ogame->pause_screen || ogame->array_view_visible[oCGame::GAME_VIEW_CINEMA])) ||
        (player && player->IsInGlobalCutscene()) || activeMenu() || conversationViewVisible() ||
        dialogueIsActive(manager);
}

json combatNpcSummary(oCNpc* npc) {
    if (!npc) return nullptr;
    const zSTRING instance = npc->GetInstanceName();
    const zSTRING bodyState = npc->GetBodyStateName();
    oCItem* weapon = npcReportedWeapon(npc);
    oCAniCtrl_Human* animationController = npc->GetAnictrl();
    json weaponInfo = nullptr;
    json weaponDrawnEstimate = nullptr;
    const int weaponMode = npc->GetWeaponMode();
    if (weaponMode == 0 || weaponMode == WMODE_NONE) weaponDrawnEstimate = false;
    else if (npcWeaponModeIsDrawn(weaponMode)) weaponDrawnEstimate = true;
    if (weapon) {
        const zSTRING weaponInstance = weapon->GetInstanceName();
        weaponInfo = json{{"name", vobNameUtf8(weapon)},
            {"instance", transcode(weaponInstance.ToChar(), 1250, CP_UTF8)},
            {"amount", weapon->amount}};
    }
    return json{
        {"vob_id", vobHandle(npc)}, {"name", vobNameUtf8(npc)},
        {"instance", transcode(instance.ToChar(), 1250, CP_UTF8)}, {"position", vec(vobPosition(npc))},
        {"health", json{{"current", npc->GetAttribute(NPC_ATR_HITPOINTS)},
                         {"maximum", npc->GetAttribute(NPC_ATR_HITPOINTSMAX)}}},
        {"dead", npc->IsDead() != 0}, {"unconscious", npc->IsUnconscious() != 0},
        {"weapon_mode_raw", npc->GetWeaponMode()}, {"equipped_weapon", weaponInfo},
        {"animation_weapon_mode_raw", animationController ? json(animationController->wmode) : json(nullptr)},
        {"weapon_drawn_estimate", weaponDrawnEstimate},
        {"fight_move_id", npc->GetCurrentFightMove()}, {"defending", npc->isDefending != 0},
        {"body_state", transcode(bodyState.ToChar(), 1250, CP_UTF8)},
        {"movement_locked", npc->IsMovLock() != 0},
        {"hands", json{{"right", vobHandReference(npc->GetRightHand())},
                        {"left", vobHandReference(npc->GetLeftHand())}}},
        {"current_enemy", npc->enemy ? json(vobHandle(npc->enemy)) : json(nullptr)},
        {"current_enemy_hostile", npc->enemy && npc->IsHostile(npc->enemy) != 0},
        {"focus_vob", npc->focus_vob ? json(vobHandle(npc->focus_vob)) : json(nullptr)}
    };
}

json combatStateResponse(const json& request, zCWorld* world) {
    oCNpc* player = oCNpc::player;
    if (!world || !player) return {{"ok", true}, {"available", false}, {"reason", "active player or world unavailable"}};
    updatePendingCombatDodgeObservation(false);
    oCNpc* target = nullptr;
    std::string targetId;
    if (request.contains("target_vob_id")) {
        if (!request["target_vob_id"].is_string()) fail("invalid_request", "target_vob_id must be a string");
        targetId = request["target_vob_id"].get<std::string>();
        zCVob* vob = resolveVobHandle(targetId, world);
        if (!vob || !classIsOrDerives(vob, oCNpc::classDef)) fail("combat_target_unavailable", "target_vob_id does not identify a live NPC in the active world");
        target = static_cast<oCNpc*>(vob);
    } else {
        zCVob* candidate = player->enemy ? static_cast<zCVob*>(player->enemy) : player->GetFocusVob();
        if (candidate) {
            const std::string candidateId = vobHandle(candidate);
            zCVob* live = resolveVobHandle(candidateId, world);
            if (live && classIsOrDerives(live, oCNpc::classDef) && live != player) {
                target = static_cast<oCNpc*>(live);
                targetId = candidateId;
            }
        }
    }
    const bool blocked = combatControlsBlocked(player);
    float distance = std::numeric_limits<float>::quiet_NaN();
    int range = -1;
    bool canAttackEstimate = false;
    if (target) {
        distance = player->GetDistanceToVob(*target);
        range = std::max(0, player->GetFightRange());
        canAttackEstimate = std::isfinite(distance) && distance <= static_cast<float>(std::max(range, 100) + 50) &&
            !target->IsDead() && !target->IsUnconscious() && !blocked;
    }
    json result = {{"ok", true}, {"available", true}, {"world_ready", true},
        {"blocked", blocked}, {"player", combatNpcSummary(player)},
        {"target", target ? combatNpcSummary(target) : json(nullptr)},
        {"target_vob_id", target ? json(targetId) : json(nullptr)},
        {"target_distance", std::isfinite(distance) ? json(distance) : json(nullptr)},
        {"player_fight_range_raw", range}, {"can_attack_estimate", canAttackEstimate},
        {"attack_estimate_basis", "target_life_and_GetFightRange_distance_only"},
        {"damage_source", "oCNpc::OnDamage engine hook"},
        {"active_controller", pendingCombatController.active},
        {"last_action", pendingCombatAction.active ? json{
            {"id", pendingCombatAction.id},
            {"status", pendingCombatAction.waitForIncomingAttack && pendingCombatAction.inputFramesRemaining == 0 ?
                "waiting_for_target_attack" : "waiting_for_player_ai"},
            {"command", pendingCombatAction.command}, {"control_ai_frames", pendingCombatAction.controlAiFrames},
            {"wait_for_attack", pendingCombatAction.waitForIncomingAttack},
            {"input_released", pendingCombatAction.inputFramesRemaining == 0}} : lastCombatActionResult}};
    if (pendingCombatController.active) result["controller"] = {
        {"combat_id", pendingCombatController.combatId}, {"status", "running"},
        {"target_vob_id", pendingCombatController.targetVobId},
        {"attack_attempts", pendingCombatController.attackAttempts},
        {"block_attempts", pendingCombatController.blockAttempts},
        {"block_message_submissions", pendingCombatController.blockMessageSubmissions},
        {"parry_effects", pendingCombatController.blockParryEffects},
        {"block_defend_overlay_submissions", pendingCombatController.blockDefendOverlaySubmissions},
        {"block_defend_overlay_cancellations", pendingCombatController.blockDefendOverlayCancellations},
        {"block_input_submissions", pendingCombatController.blockInputSubmissions},
        {"block_defending_observations", pendingCombatController.blockDefendingObservations},
        {"block_incoming_attack_frames_while_defending", pendingCombatController.blockIncomingAttackFramesWhileDefending},
        {"block_incoming_attack_frames_in_guard_range", pendingCombatController.blockIncomingAttackFramesInGuardRange},
        {"confirmed_player_hits", pendingCombatController.targetHits},
        {"control_ai_frames", pendingCombatController.controlAiFrames},
        {"action_state", pendingCombatController.actionState}};
    return result;
}

json combatTacticsSummary(const PendingCombatController& combat) {
    return {{"mode", "adaptive"}, {"status", "experimental_unverified"},
        {"last_decision", combat.lastDecision}, {"last_decision_reason", combat.lastDecisionReason},
        {"attack_style", combat.attackStyle}, {"extra_targets", combat.extraTargetVobIds.size()},
        {"target_switches", combat.targetSwitches}, {"combo_attacks", combat.tacticalCombos},
        {"counterattacks", combat.tacticalCounters}, {"dodges", combat.tacticalDodges},
        {"retreats", combat.tacticalRetreats}, {"strafes", combat.tacticalStrafes},
        {"deadlock_escalations", combat.deadlockEscalations}, {"deadlock_level", combat.lastDeadlockLevel}};
}

json autonomousCombatSummary(const PendingCombatController& combat);
void processAutonomousCombat(PendingCombatController& combat, oCNpc* player, std::uint64_t now);
void startAutonomousCombat(PendingCombatController& combat, oCNpc* player, const json& request,
                           const devbridge::combat::TacticalOptions& tactical);

json combatControllerSnapshot() {
    if (!pendingCombatController.active) return lastCombatResult;
    const std::uint64_t now = unixTimeMs();
    const int playerHealth = pendingCombatController.player && currentWorld() == pendingCombatController.world ?
        pendingCombatController.player->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    // The object can leave the world between two controller steps; ask the registry first.
    zCVob* const targetVob = resolveTrackedVobHandle(pendingCombatController.targetVobId, pendingCombatController.world);
    const int targetHealth = targetVob && classIsOrDerives(targetVob, oCNpc::classDef) ?
        static_cast<oCNpc*>(targetVob)->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    return {{"ok", true}, {"combat_id", pendingCombatController.combatId}, {"status", "running"},
        {"target_vob_id", pendingCombatController.targetVobId}, {"stop_condition", pendingCombatController.stopCondition},
        {"elapsed_ms", now - pendingCombatController.startedAtMs},
        {"remaining_ms", pendingCombatController.deadlineMs > now ? pendingCombatController.deadlineMs - now : 0},
        {"player_health", playerHealth}, {"target_health", targetHealth},
        {"target_hits", pendingCombatController.targetHits}, {"attack_attempts", pendingCombatController.attackAttempts},
        {"block_attempts", pendingCombatController.blockAttempts},
        {"block_message_submissions", pendingCombatController.blockMessageSubmissions},
        {"parry_effects", pendingCombatController.blockParryEffects},
        {"block_defend_overlay_submissions", pendingCombatController.blockDefendOverlaySubmissions},
        {"block_defend_overlay_cancellations", pendingCombatController.blockDefendOverlayCancellations},
        {"block_input_submissions", pendingCombatController.blockInputSubmissions},
        {"block_defending_observations", pendingCombatController.blockDefendingObservations},
        {"block_incoming_attack_frames_while_defending", pendingCombatController.blockIncomingAttackFramesWhileDefending},
        {"block_incoming_attack_frames_in_guard_range", pendingCombatController.blockIncomingAttackFramesInGuardRange},
        {"max_attack_attempts", pendingCombatController.maxAttackAttempts},
        {"tactics", pendingCombatController.autonomous ? autonomousCombatSummary(pendingCombatController) :
            pendingCombatController.adaptive ? combatTacticsSummary(pendingCombatController) : json("legacy")},
        {"control_ai_frames", pendingCombatController.controlAiFrames},
        {"action_state", pendingCombatController.actionState},
        {"input_released", pendingCombatController.inputFramesRemaining == 0 &&
            !pendingCombatController.blockInputStateSaved}};
}

constexpr std::uint64_t kCombatGuardWindowMs = 8000;
constexpr std::uint64_t kCombatBlockRenewIntervalMs = 80;
constexpr std::uint64_t kCombatOpeningGuardWaitMs = 8000;
// Damage can resolve after the target leaves its attack move, so keep a bounded recovery guard.
constexpr std::uint64_t kCombatGuardRecoveryQuietMs = 3000;
constexpr std::uint64_t kCombatPostGuardActionDelayMs = 50;
constexpr std::uint64_t kAdaptiveGuardWindowMs = 1800;
constexpr std::uint64_t kAdaptiveGuardRecoveryQuietMs = 500;
constexpr int kCombatOpeningObservationMs = 1500;
constexpr float kCombatEarlyGuardRangeMargin = 100.0f;
// Some Gothic II creatures resolve their lunge well beyond GetFightRange(). The
// retained Wolf trace reported a 200-unit engine range, yet damage resolved at
// 269.6 units; PREHIT was already observable at about 303 units. A 50-unit
// margin therefore began adaptive defense after the first hit. Keep this margin
// defensive-only (attack range is unchanged) so the controller can react during
// the observed windup instead of treating CanParade as a static attack property.
constexpr float kAdaptiveThreatRangeMargin = 120.0f;
constexpr float kAdaptiveThreatTrackDistance = 1800.0f;

std::string combatBlockTriggerPhase(const PendingCombatController& combat) {
    if (!combat.blockAttemptTriggerPhase.empty()) return combat.blockAttemptTriggerPhase;
    return "incoming_attack_or_windup";
}

void setAutonomousKeys(unsigned keys);

void finishCombatController(bool success, const std::string& reason) {
    if (!pendingCombatController.active) return;
    restoreCombatGuardInput(pendingCombatController);
    if (pendingCombatController.autonomous) setAutonomousKeys(0);
    const bool cleanupWorldMatched = currentWorld() == pendingCombatController.world;
    oCNpc* cleanupPlayer = cleanupWorldMatched ? oCNpc::player : nullptr;
    // A lethal hit can end the fight before the next controller tick scans damage.
    // Include only events not yet processed by this controller.
    if (cleanupPlayer && cleanupPlayer == pendingCombatController.player && !pendingCombatController.autonomous) {
        auto& combat = pendingCombatController;
        const std::string playerId = vobHandle(cleanupPlayer);
        const auto first = std::upper_bound(combatDamageIndex.begin(), combatDamageIndex.end(),
            combat.lastDamageEventId, [](std::uint64_t id, const devbridge::combat::DamageRecord& record) {
                return id < record.eventId;
            });
        for (auto it = first; it != combatDamageIndex.end(); ++it) {
            if (!it->attackerVobId || *it->attackerVobId != playerId || it->actualHpLoss <= 0) continue;
            const bool tracked = it->victimVobId == combat.targetVobId || (combat.adaptive &&
                std::find(combat.trackedCombatTargetVobIds.begin(), combat.trackedCombatTargetVobIds.end(),
                          it->victimVobId) != combat.trackedCombatTargetVobIds.end());
            if (tracked) ++combat.targetHits;
        }
    }
    if (cleanupPlayer && cleanupPlayer == pendingCombatController.player)
        cancelQueuedCombatMessage(pendingCombatController, cleanupPlayer, "controller_finished");
    const PendingCombatController finished = pendingCombatController;
    pendingCombatController.inputFramesRemaining = 0;
    const bool sameWorld = currentWorld() == finished.world;
    oCNpc* player = sameWorld ? oCNpc::player : nullptr;
    zCVob* targetVob = sameWorld ? resolveVobHandle(finished.targetVobId, finished.world) : nullptr;
    oCNpc* target = targetVob && classIsOrDerives(targetVob, oCNpc::classDef) ? static_cast<oCNpc*>(targetVob) : nullptr;
    const int playerHealth = player ? player->GetAttribute(NPC_ATR_HITPOINTS) : finished.lastPlayerHealth;
    const int targetHealth = target ? target->GetAttribute(NPC_ATR_HITPOINTS) : finished.lastTargetHealth;
    const int blockDefendingObservations = finished.blockDefendingObservations +
        (finished.blockAttemptPending && finished.blockAttemptDefendingObserved ? 1 : 0);
    if (finished.blockAttemptPending && finished.blockAttemptDefendingObserved) {
        appendRuntimeEvent("combat.block_observed", {{"combat_id", finished.combatId},
            {"target_vob_id", finished.targetVobId}, {"source", "oCNpc::isDefending"},
            {"block_message_source", finished.blockAttemptMessageSource},
            {"trigger_phase", combatBlockTriggerPhase(finished)},
            {"player_defending", true}, {"player_health", playerHealth},
            {"target_fight_move_id", target ? json(target->GetCurrentFightMove()) : json(nullptr)},
            {"distance", player && target ? json(player->GetDistanceToVob(*target)) : json(nullptr)},
            {"incoming_attack_frames_while_defending", finished.blockIncomingAttackFramesWhileDefending},
            {"incoming_attack_frames_in_guard_range", finished.blockIncomingAttackFramesInGuardRange},
            {"message_submissions", finished.blockMessageSubmissionsThisAttempt},
            {"guard_release_reason", finished.blockWindowReleaseReason.empty() ? "controller_finished" : finished.blockWindowReleaseReason},
            {"parry_effects", finished.blockParryEffectsThisAttempt},
            {"defend_overlay_submissions", finished.blockDefendOverlaySubmissionsThisAttempt},
            {"defend_overlay_cancellations", finished.blockDefendOverlayCancellationsThisAttempt},
            {"input_submissions", finished.blockInputSubmissionsThisAttempt}});
    } else if (finished.blockAttemptPending) {
        appendRuntimeEvent("combat.block_unconfirmed", {{"combat_id", finished.combatId},
            {"target_vob_id", finished.targetVobId}, {"reason", "controller_finished_before_defending_observed"},
            {"block_message_source", finished.blockAttemptMessageSource},
            {"trigger_phase", combatBlockTriggerPhase(finished)},
            {"player_health", playerHealth},
            {"target_fight_move_id", target ? json(target->GetCurrentFightMove()) : json(nullptr)},
            {"incoming_attack_frames_while_defending", finished.blockIncomingAttackFramesWhileDefending},
            {"incoming_attack_frames_in_guard_range", finished.blockIncomingAttackFramesInGuardRange},
            {"message_submissions", finished.blockMessageSubmissionsThisAttempt},
            {"guard_release_reason", finished.blockWindowReleaseReason.empty() ? "controller_finished" : finished.blockWindowReleaseReason},
            {"parry_effects", finished.blockParryEffectsThisAttempt},
            {"defend_overlay_submissions", finished.blockDefendOverlaySubmissionsThisAttempt},
            {"defend_overlay_cancellations", finished.blockDefendOverlayCancellationsThisAttempt},
            {"input_submissions", finished.blockInputSubmissionsThisAttempt}});
    }
    if (player && player->enemy == target) {
        zCVob* previousEnemyVob = finished.previousEnemyWasNull ? nullptr :
            resolveVobHandle(finished.previousEnemyVobId, finished.world);
        oCNpc* previousEnemy = previousEnemyVob && classIsOrDerives(previousEnemyVob, oCNpc::classDef) ?
            static_cast<oCNpc*>(previousEnemyVob) : nullptr;
        player->SetEnemy(previousEnemy);
    }
    if (player && player->GetFocusVob() == finished.target) {
        zCVob* previousFocus = finished.previousFocusWasNull ? nullptr :
            resolveVobHandle(finished.previousFocusVobId, finished.world);
        player->SetFocusVob(previousFocus);
    }
    const std::string status = success ? "completed" : reason == "cancelled" ? "cancelled" :
        reason == "timed_out" ? "timed_out" : "failed";
    lastCombatResult = {{"ok", success}, {"combat_id", finished.combatId}, {"status", status},
        {"reason", reason}, {"target_vob_id", finished.targetVobId},
        {"player_health_start", finished.initialPlayerHealth}, {"player_health_end", playerHealth},
        {"target_health_start", finished.initialTargetHealth}, {"target_health_end", targetHealth},
        {"target_hp_loss", finished.initialTargetHealth >= 0 && targetHealth >= 0 ?
            json(std::max(0, finished.initialTargetHealth - targetHealth)) : json(nullptr)},
        {"confirmed_player_hits", finished.targetHits}, {"attack_attempts", finished.attackAttempts},
        {"block_attempts", finished.blockAttempts}, {"block_message_submissions", finished.blockMessageSubmissions},
        {"parry_effects", finished.blockParryEffects},
        {"block_message_source", finished.blockAttemptMessageSource},
        {"block_defend_overlay_submissions", finished.blockDefendOverlaySubmissions},
        {"block_defend_overlay_cancellations", finished.blockDefendOverlayCancellations},
        {"block_input_submissions", finished.blockInputSubmissions},
        {"block_defending_observations", blockDefendingObservations},
        {"block_incoming_attack_frames_while_defending", finished.blockIncomingAttackFramesWhileDefending},
        {"block_incoming_attack_frames_in_guard_range", finished.blockIncomingAttackFramesInGuardRange},
        {"control_ai_frames", finished.controlAiFrames}, {"elapsed_ms", unixTimeMs() - finished.startedAtMs},
        {"input_released", true}, {"world_matched", sameWorld},
        {"target_life", target ? json{{"dead", target->IsDead() != 0}, {"unconscious", target->IsUnconscious() != 0}} : json(nullptr)}};
    if (finished.autonomous) lastCombatResult["tactics"] = autonomousCombatSummary(finished);
    else if (finished.adaptive) lastCombatResult["tactics"] = combatTacticsSummary(finished);
    appendRuntimeEvent("combat.controller_finished", lastCombatResult);
    runtimePerfCombatActive = false;
    pendingCombatController = PendingCombatController{};
}

void planAdaptiveApproachRoute(PendingCombatController& combat, oCNpc* player, oCNpc* target,
                               std::uint64_t now, bool boundedReplan = false,
                               bool allowSameLevelReplan = false) {
    if (!combat.adaptive || !combat.world || !player || !target) return;
    const zVEC3 playerPosition = vobPosition(player);
    const zVEC3 targetPosition = vobPosition(target);
    const float verticalGap = std::abs(playerPosition.n[1] - targetPosition.n[1]);
    const float distance = distanceBetween(playerPosition, targetPosition);
    if (!combat.approachRouteTargetVobId.empty() &&
        combat.approachRouteTargetVobId != combat.targetVobId) {
        combat.approachRouteWaypoints.clear();
        combat.approachRouteSuffixDistances.clear();
        combat.approachRouteIndex = 0;
        combat.approachRouteTargetVobId.clear();
        combat.approachRouteLastDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteBestRemainingDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteProgressBaselineDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteBestTargetDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteWaypointLastProgressAtMs = 0;
        combat.approachRouteLastPlayerProgressAtMs = 0;
        combat.approachRouteTargetDivergingSinceMs = 0;
        combat.approachRouteStallSkips = 0;
    }
    const bool oldRouteMatchesTarget = combat.approachRouteTargetVobId == combat.targetVobId &&
        combat.approachRouteIndex < combat.approachRouteWaypoints.size() &&
        combat.approachRouteSuffixDistances.size() == combat.approachRouteWaypoints.size() &&
        std::all_of(combat.approachRouteWaypoints.begin(), combat.approachRouteWaypoints.end(),
            [](zCWaypoint* waypoint) { return waypoint != nullptr; }) &&
        std::all_of(combat.approachRouteSuffixDistances.begin(), combat.approachRouteSuffixDistances.end(),
            [](float suffix) { return std::isfinite(suffix) && suffix >= 0.0f; });
    if (boundedReplan && oldRouteMatchesTarget && (distance <= 500.0f ||
        (verticalGap <= 250.0f && !allowSameLevelReplan))) {
        // A route that brought the player near the target or onto its level remains
        // useful while it is making progress. A confirmed waypoint stall may opt in
        // to replanning on the same level because a wall or a bad turn can still block it.
        combat.approachRouteReplans = std::max(combat.approachRouteReplans, 1);
        combat.approachRouteTargetDivergingSinceMs = 0;
        appendRuntimeEvent("combat.waynet_approach_replan_skipped", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"reason", distance <= 500.0f ? "target_nearby" : "vertical_gap_below_route_threshold"},
            {"distance", distance}, {"vertical_gap", verticalGap},
            {"route_index", combat.approachRouteIndex},
            {"route_waypoints", combat.approachRouteWaypoints.size()},
            {"replan_count", combat.approachRouteReplans}});
        return;
    }
    const int nextReplanCount = boundedReplan ? combat.approachRouteReplans + 1 : 0;
    combat.approachRouteReplans = nextReplanCount;
    auto clearRoute = [&combat, nextReplanCount]() {
        combat.approachRouteWaypoints.clear();
        combat.approachRouteSuffixDistances.clear();
        combat.approachRouteIndex = 0;
        combat.approachRouteTargetVobId.clear();
        combat.approachRouteLastDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteBestRemainingDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteProgressBaselineDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteBestTargetDistance = std::numeric_limits<float>::infinity();
        combat.approachRouteWaypointLastProgressAtMs = 0;
        combat.approachRouteLastPlayerProgressAtMs = 0;
        combat.approachRouteTargetDivergingSinceMs = 0;
        combat.approachRouteStallSkips = 0;
        combat.approachRouteReplans = nextReplanCount;
    };
    if (distance <= 500.0f || (verticalGap <= 250.0f && !allowSameLevelReplan)) {
        if (!oldRouteMatchesTarget) clearRoute();
        return;
    }

    const WaynetPathSearchResult routeSearch = waynetPathBetween(
        combat.world, playerPosition, targetPosition, player);
    std::vector<zCWaypoint*> replacementWaypoints;
    std::vector<float> replacementSuffixDistances;
    float replacementFirstWaypointDistance = std::numeric_limits<float>::infinity();
    float replacementPlayerRouteRemaining = std::numeric_limits<float>::infinity();
    float replacementTotalRemaining = std::numeric_limits<float>::infinity();
    bool replacementUsable = routeSearch.waypoints.size() > 1 &&
        std::all_of(routeSearch.waypoints.begin(), routeSearch.waypoints.end(),
            [](zCWaypoint* waypoint) { return waypoint != nullptr; });
    if (replacementUsable) {
        replacementWaypoints = routeSearch.waypoints;
        replacementSuffixDistances.resize(replacementWaypoints.size(), 0.0f);
        for (std::size_t i = replacementWaypoints.size() - 1; i > 0; --i) {
            const float edgeLength = distanceBetween(
                replacementWaypoints[i - 1]->GetPositionWorld(),
                replacementWaypoints[i]->GetPositionWorld());
            if (!std::isfinite(edgeLength)) { replacementUsable = false; break; }
            replacementSuffixDistances[i - 1] = replacementSuffixDistances[i] + edgeLength;
        }
        if (replacementSuffixDistances.front() <= 0.0f) replacementUsable = false;
    }
    if (replacementUsable) {
        replacementFirstWaypointDistance = distanceBetween(playerPosition,
            replacementWaypoints.front()->GetPositionWorld());
        const float routeToTarget = distanceBetween(
            replacementWaypoints.back()->GetPositionWorld(), targetPosition);
        replacementPlayerRouteRemaining = replacementFirstWaypointDistance + replacementSuffixDistances.front();
        replacementTotalRemaining = replacementPlayerRouteRemaining + routeToTarget;
        if (!std::isfinite(replacementFirstWaypointDistance) || !std::isfinite(routeToTarget) ||
            !std::isfinite(replacementPlayerRouteRemaining) || !std::isfinite(replacementTotalRemaining) ||
            replacementSuffixDistances.front() <= 0.0f)
            replacementUsable = false;
    }
    if (replacementUsable) {
        clearRoute();
        combat.approachRouteWaypoints.swap(replacementWaypoints);
        combat.approachRouteSuffixDistances.swap(replacementSuffixDistances);
        combat.approachRouteIndex = 0;
        combat.approachRouteTargetVobId = combat.targetVobId;
        combat.approachRouteLastDistance = replacementFirstWaypointDistance;
        combat.approachRouteBestRemainingDistance = replacementTotalRemaining;
        combat.approachRouteProgressBaselineDistance = replacementPlayerRouteRemaining;
        combat.approachRouteBestTargetDistance = distance;
        combat.approachRouteWaypointLastProgressAtMs = now;
        combat.approachRouteLastPlayerProgressAtMs = now;
        appendRuntimeEvent("combat.waynet_approach_planned", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"vertical_gap", verticalGap}, {"route_waypoints", routeSearch.waypoints.size()},
            {"expanded_nodes", routeSearch.expanded}, {"expansion_limit", routeSearch.expansionLimit},
            {"expansion_limit_reached", routeSearch.expansionLimitReached},
            {"search_elapsed_us", routeSearch.elapsedUs},
            {"bounded_replan", boundedReplan}, {"replan_count", combat.approachRouteReplans},
            {"estimated_remaining_distance", replacementTotalRemaining},
            {"estimated_player_route_distance", combat.approachRouteProgressBaselineDistance},
            {"first_waypoint", transcode(combat.approachRouteWaypoints.front()->name.ToChar(), 1250, CP_UTF8)},
            {"target_waypoint", transcode(combat.approachRouteWaypoints.back()->name.ToChar(), 1250, CP_UTF8)},
            {"physical_walkability_verified", false}});
    } else {
        if (!oldRouteMatchesTarget) clearRoute();
        appendRuntimeEvent("combat.waynet_approach_search_failed", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"expanded_nodes", routeSearch.expanded}, {"expansion_limit", routeSearch.expansionLimit},
            {"expansion_limit_reached", routeSearch.expansionLimitReached},
            {"search_elapsed_us", routeSearch.elapsedUs},
            {"reason", routeSearch.waypoints.size() > 1 ? "replacement_route_invalid" : "no_route_found"},
            {"previous_route_preserved", oldRouteMatchesTarget}});
    }
}

float adaptivePlayerRouteRemainingDistance(const PendingCombatController& combat,
                                           const zVEC3& playerPosition) {
    if (combat.approachRouteIndex >= combat.approachRouteWaypoints.size() ||
        combat.approachRouteSuffixDistances.size() != combat.approachRouteWaypoints.size())
        return std::numeric_limits<float>::infinity();
    zCWaypoint* current = combat.approachRouteWaypoints[combat.approachRouteIndex];
    if (!current) return std::numeric_limits<float>::infinity();
    const float toCurrent = distanceBetween(playerPosition, current->GetPositionWorld());
    const float remaining = toCurrent + combat.approachRouteSuffixDistances[combat.approachRouteIndex];
    return std::isfinite(remaining) ? remaining : std::numeric_limits<float>::infinity();
}

float adaptiveRouteRemainingDistance(const PendingCombatController& combat,
                                     const zVEC3& playerPosition,
                                     const zVEC3& targetPosition) {
    if (combat.approachRouteIndex >= combat.approachRouteWaypoints.size())
        return std::numeric_limits<float>::infinity();
    zCWaypoint* last = combat.approachRouteWaypoints.back();
    if (!last) return std::numeric_limits<float>::infinity();
    const float playerRoute = adaptivePlayerRouteRemainingDistance(combat, playerPosition);
    const float targetGap = distanceBetween(last->GetPositionWorld(), targetPosition);
    const float remaining = playerRoute + targetGap;
    return std::isfinite(remaining) ? remaining : std::numeric_limits<float>::infinity();
}

float adaptiveRouteWaypointTolerance(const PendingCombatController& combat) {
    const std::size_t index = combat.approachRouteIndex;
    if (index + 1 >= combat.approachRouteWaypoints.size())
        return kAdaptiveRouteWaypointTolerance;
    zCWaypoint* current = combat.approachRouteWaypoints[index];
    zCWaypoint* next = combat.approachRouteWaypoints[index + 1];
    if (!current || !next) return kAdaptiveRouteWaypointTolerance;
    const float segmentLength = distanceBetween(current->GetPositionWorld(), next->GetPositionWorld());
    if (!std::isfinite(segmentLength) || segmentLength <= 0.0f)
        return kAdaptiveRouteWaypointTolerance;
    // Do not cut a corner by advancing to the next waypoint while still far from
    // a short WayNet segment. The old fixed 220-unit radius can skip a turn node.
    return std::clamp(segmentLength * 0.25f,
        kAdaptiveRouteWaypointMinimumTolerance, kAdaptiveRouteWaypointTolerance);
}

json combatEngageResponse(const json& request, zCWorld* world) {
    loadBridgeSettings();
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowCombatControl)
        fail("capability_disabled", "combat control is disabled in local configuration");
    if (pendingCombatController.active || pendingCombatAction.active || pendingDialogueAdvance.active || pendingPlayerControl.active ||
        pendingNpcInteraction.active || pendingVobInteraction.active || pendingMonitor.active || pendingScan.active)
        fail("operation_busy", "another controller, movement, interaction, or scan is active");
    oCNpc* player = oCNpc::player;
    if (!world || !player || !gameMan || !gameMan->IsGameRunning()) fail("game_state_blocked", "combat requires a live game world and player");
    if (combatControlsBlocked(player)) fail("game_state_blocked", "combat is blocked by a menu, dialogue, scene, pause, transition, or player state");
    if (!request.contains("target_vob_id") || !request["target_vob_id"].is_string())
        fail("invalid_request", "combat_engage requires target_vob_id from current NPC diagnostics");
    const std::string targetId = request["target_vob_id"].get<std::string>();
    zCVob* targetVob = resolveVobHandle(targetId, world);
    if (!targetVob || !classIsOrDerives(targetVob, oCNpc::classDef) || targetVob == player)
        fail("combat_target_unavailable", "target_vob_id does not identify another live NPC in the active world");
    oCNpc* target = static_cast<oCNpc*>(targetVob);
    if (target->IsDead() || target->IsUnconscious()) fail("combat_target_unavailable", "target NPC is already dead or unconscious");

    const int duration = boundedRequestInt(request, "max_duration_seconds", 45, 5, 120);
    const int attackLimit = boundedRequestInt(request, "max_attack_attempts", 20, 1, 100);
    const int hitCount = boundedRequestInt(request, "required_hits", 1, 1, 50);
    const int healthFloor = boundedRequestInt(request, "minimum_player_health", 1, 1, 100000);
    const int noProgress = boundedRequestInt(request, "no_progress_seconds", 12, 3, 30);
    std::string stopCondition = request.value("stop_condition", std::string("target_neutralized"));
    if (stopCondition != "first_hit" && stopCondition != "hit_count" &&
        stopCondition != "target_neutralized" && stopCondition != "target_defeated")
        fail("invalid_request", "stop_condition must be first_hit, hit_count, target_neutralized, or target_defeated");
    if (stopCondition == "target_defeated") stopCondition = "target_neutralized";

    const std::string tactics = request.value("tactics", std::string("legacy"));
    if (tactics != "legacy" && tactics != "adaptive" && tactics != "autonomous")
        fail("invalid_request", "tactics must be legacy, adaptive, or autonomous");
    const bool autonomousTactics = tactics == "autonomous";
    const bool adaptive = tactics == "adaptive" || autonomousTactics;
    if (request.contains("weapon") && (!autonomousTactics || !request["weapon"].is_string()))
        fail("invalid_request", "weapon is supported only as a string with tactics=autonomous");
    devbridge::combat::TacticalOptions tacticalOptions;
    std::string attackStyle = "forward";
    std::vector<std::string> extraTargetIds;
    int comboMaxSteps = 2;
    if (adaptive) {
        const auto readFlag = [&request](const char* key, bool& value) {
            if (!request.contains(key)) return;
            if (!request[key].is_boolean()) fail("invalid_request", std::string(key) + " must be a boolean");
            value = request[key].get<bool>();
        };
        readFlag("allow_block", tacticalOptions.allowBlock);
        readFlag("allow_dodge", tacticalOptions.allowDodge);
        readFlag("allow_retreat", tacticalOptions.allowRetreat);
        readFlag("allow_strafe", tacticalOptions.allowStrafe);
        readFlag("allow_combo", tacticalOptions.allowCombo);
        readFlag("allow_counterattack", tacticalOptions.allowCounterattack);
        comboMaxSteps = boundedRequestInt(request, "combo_max_steps", 2, 1, 4);
        tacticalOptions.comboMaxSteps = comboMaxSteps;
        attackStyle = request.value("attack_style", std::string("forward"));
        if (autonomousTactics && !request.contains("combo_max_steps")) comboMaxSteps = 4;
        if (autonomousTactics && !request.contains("attack_style")) attackStyle = "alternate";
        if (attackStyle != "forward" && attackStyle != "left" && attackStyle != "right" && attackStyle != "alternate")
            fail("invalid_request", "attack_style must be forward, left, right, or alternate");
        if (request.contains("target_vob_ids")) {
            if (!request["target_vob_ids"].is_array() || request["target_vob_ids"].size() > 8)
                fail("invalid_request", "target_vob_ids must be an array of at most 8 strings");
            for (const json& entry : request["target_vob_ids"]) {
                if (!entry.is_string()) fail("invalid_request", "target_vob_ids must contain only strings");
                const std::string extraId = entry.get<std::string>();
                if (extraId == targetId) continue;
                zCVob* extraVob = resolveVobHandle(extraId, world);
                if (!extraVob || !classIsOrDerives(extraVob, oCNpc::classDef) || extraVob == player)
                    fail("combat_target_unavailable", "target_vob_ids entry does not identify another live NPC in the active world");
                if (std::find(extraTargetIds.begin(), extraTargetIds.end(), extraId) == extraTargetIds.end())
                    extraTargetIds.push_back(extraId);
            }
        }
    } else {
        for (const char* key : {"allow_block", "allow_dodge", "allow_retreat", "allow_strafe", "allow_combo",
                                "allow_counterattack", "combo_max_steps", "attack_style", "target_vob_ids"})
            if (request.contains(key)) fail("invalid_request", std::string(key) + " requires tactics=adaptive or autonomous");
    }

    PendingCombatController controller;
    // The autonomous controller shares the request options but none of the adaptive decisions.
    controller.adaptive = adaptive && !autonomousTactics;
    controller.autonomous = autonomousTactics;
    controller.tacticalOptions = tacticalOptions;
    controller.attackStyle = attackStyle;
    controller.extraTargetVobIds = extraTargetIds;
    controller.trackedCombatTargetVobIds.insert(targetId);
    controller.trackedCombatTargetVobIds.insert(extraTargetIds.begin(), extraTargetIds.end());
    controller.deadlock = devbridge::combat::DeadlockDetector(
        static_cast<std::uint64_t>(std::max(noProgress, 3)) * 1000ULL / 3ULL);
    controller.active = true;
    controller.combatId = "combat-" + requestState.id;
    controller.requestId = requestState.id;
    controller.targetVobId = targetId;
    zCVob* previousFocus = player->GetFocusVob();
    controller.previousFocusWasNull = previousFocus == nullptr;
    controller.previousFocusVobId = previousFocus ? vobHandle(previousFocus) : std::string{};
    controller.previousEnemyWasNull = player->enemy == nullptr;
    controller.previousEnemyVobId = player->enemy ? vobHandle(player->enemy) : std::string{};
    controller.stopCondition = stopCondition;
    controller.continueAfterTargetNeutralized = !extraTargetIds.empty();
    controller.world = world;
    controller.player = player;
    controller.target = target;
    controller.startedAtMs = unixTimeMs();
    controller.deadlineMs = controller.startedAtMs + static_cast<std::uint64_t>(duration) * 1000ULL;
    controller.nextActionAtMs = controller.startedAtMs;
    controller.lastProgressAtMs = controller.startedAtMs;
    controller.initialPlayerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    controller.lastPlayerHealth = controller.initialPlayerHealth;
    controller.initialTargetHealth = target->GetAttribute(NPC_ATR_HITPOINTS);
    controller.lastTargetHealth = controller.initialTargetHealth;
    controller.maxAttackAttempts = attackLimit;
    controller.requiredHits = hitCount;
    controller.minimumPlayerHealth = healthFloor;
    controller.noProgressLimitMs = noProgress * 1000;
    // Adaptive must start weapon handling on its first controller tick. Waiting through the
    // legacy observation delay left an equipped but sheathed hero exposed before drawing.
    const int openingObservationMs = adaptive ? 0 : std::min(kCombatOpeningObservationMs, noProgress * 500);
    controller.nextActionAtMs = controller.startedAtMs + static_cast<std::uint64_t>(openingObservationMs);
    controller.lastDistance = player->GetDistanceToVob(*target);
    controller.lastPlayerPosition = vobPosition(player);
    controller.lastTargetPosition = vobPosition(target);
    controller.lastDamageEventId = nextCombatDamageEventId - 1;
    // Plan the initial adaptive approach as well as later target changes. Without this,
    // the controller could walk directly toward a vertically separated target, reach a
    // cave/height obstruction, and exhaust no_progress before any route was ever planned.
    planAdaptiveApproachRoute(controller, player, target, controller.startedAtMs);
    if (autonomousTactics) startAutonomousCombat(controller, player, request, tacticalOptions);
    // Select the requested NPC through the engine's normal combat-target methods.
    player->SetEnemy(target);
    player->SetFocusVob(target);
    player->TurnToEnemy();
    resetRuntimePerfFight();
    runtimePerfCombatActive = true;
    pendingCombatController = controller;
    lastCombatResult = nullptr;
    appendRuntimeEvent("combat.controller_started", {{"combat_id", controller.combatId},
        {"target_vob_id", targetId}, {"target_name", vobNameUtf8(target)},
        {"max_duration_seconds", duration}, {"max_attack_attempts", attackLimit},
        {"opening_observation_ms", openingObservationMs},
        {"stop_condition", stopCondition}, {"tactics", tactics},
        {"extra_targets", extraTargetIds.size()}});
    return {{"ok", true}, {"combat_id", controller.combatId}, {"status", "running"},
        {"target_vob_id", targetId}, {"target_name", vobNameUtf8(target)},
        {"max_duration_seconds", duration}, {"max_attack_attempts", attackLimit},
        {"opening_observation_ms", openingObservationMs},
        {"stop_condition", stopCondition}, {"tactics", tactics},
        {"tactics_status", autonomousTactics ? "autonomous" : adaptive ? "experimental_unverified" : "legacy"},
        {"control_ai_frames", 0}, {"result_confirmed", false}};
}

// Read from the engine input at the time of the request, so a key that stays down after a fight is visible.
int controlKeysDown() {
    int down = 0;
    if (zinput) for (const unsigned short key : {GAME_ACTION, GAME_UP, GAME_DOWN, GAME_LEFT, GAME_RIGHT,
        GAME_STRAFELEFT, GAME_STRAFERIGHT, GAME_PARADE}) if (zinput->GetState(key) > 0.0f) ++down;
    return down;
}

json combatStatusResponse(const json& request) {
    if (request.contains("combat_id")) {
        if (!request["combat_id"].is_string()) fail("invalid_request", "combat_id must be a string");
        const std::string id = request["combat_id"].get<std::string>();
        if (pendingCombatController.active && pendingCombatController.combatId == id) {
            json response = combatControllerSnapshot();
            response["performance"] = runtimePerformanceSnapshot();
            response["control_keys_down"] = controlKeysDown();
            return response;
        }
        if (lastCombatResult.is_object() && lastCombatResult.value("combat_id", std::string{}) == id) {
            json response = lastCombatResult;
            response["performance"] = runtimePerformanceSnapshot();
            response["control_keys_down"] = controlKeysDown();
            return response;
        }
        fail("combat_not_found", "combat_id does not identify the active or most recent combat");
    }
    if (pendingCombatController.active) {
        json response = combatControllerSnapshot();
        response["performance"] = runtimePerformanceSnapshot();
        response["control_keys_down"] = controlKeysDown();
        return response;
    }
    if (lastCombatResult.is_object()) {
        json response = lastCombatResult;
        response["performance"] = runtimePerformanceSnapshot();
        response["control_keys_down"] = controlKeysDown();
        return response;
    }
    return {{"ok", true}, {"status", "idle"}, {"active", false}, {"control_keys_down", controlKeysDown()},
        {"performance", runtimePerformanceSnapshot()}};
}

json combatCancelResponse(const json& request) {
    if (!pendingCombatController.active) return {{"ok", true}, {"status", "idle"}, {"cancelled", false}, {"input_released", true}};
    if (request.contains("combat_id") && (!request["combat_id"].is_string() ||
        request["combat_id"].get<std::string>() != pendingCombatController.combatId))
        fail("combat_not_found", "combat_id does not match the active combat");
    const std::string id = pendingCombatController.combatId;
    finishCombatController(false, "cancelled");
    return {{"ok", true}, {"combat_id", id}, {"status", "cancelled"},
        {"cancelled", true}, {"input_released", true}, {"result", lastCombatResult}};
}

bool isIncomingAttackFightMove(int fightMove);
devbridge::combat::FightMoveKind combatFightMoveKind(int move, bool forTarget);

json combatActionResponse(const json& request, const std::string& command, zCWorld* world) {
    loadBridgeSettings();
    updatePendingCombatDodgeObservation(true);
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowCombatControl)
        fail("capability_disabled", "combat controls are disabled in local configuration");
    if (pendingCombatController.active || pendingCombatAction.active || pendingDialogueAdvance.active || pendingPlayerControl.active ||
        pendingNpcInteraction.active || pendingVobInteraction.active || pendingMonitor.active)
        fail("operation_busy", "another player action or controller is active");
    oCNpc* player = oCNpc::player;
    if (!world || !player || !gameMan || !gameMan->IsGameRunning() || combatControlsBlocked(player))
        fail("game_state_blocked", "combat action requires an interactive player in an unblocked game world");
    if (!zinput || !player->human_ai) fail("input_unavailable", "player AI or game input is unavailable");
    bool waitForIncomingAttack = false;
    int waitForAttackTimeoutMs = 5000;
    std::string dodgeDirection = "backward";
    if (request.contains("wait_for_attack")) {
        if (!request["wait_for_attack"].is_boolean())
            fail("invalid_request", "wait_for_attack must be a boolean");
        waitForIncomingAttack = request["wait_for_attack"].get<bool>();
    }
    if (waitForIncomingAttack && command != "combat_dodge" && command != "combat_block")
        fail("invalid_request", "wait_for_attack is supported only by combat_block and combat_dodge");
    if (request.contains("direction")) {
        if (command != "combat_dodge" || !waitForIncomingAttack || !request["direction"].is_string())
            fail("invalid_request", "direction is supported only as a string by combat_dodge with wait_for_attack:true");
        dodgeDirection = request["direction"].get<std::string>();
        if (dodgeDirection != "backward" && dodgeDirection != "strafe_left" && dodgeDirection != "strafe_right")
            fail("invalid_request", "direction must be backward, strafe_left, or strafe_right");
    }
    if (request.contains("wait_for_attack_timeout_ms")) {
        if (!waitForIncomingAttack)
            fail("invalid_request", "wait_for_attack_timeout_ms requires wait_for_attack:true");
        waitForAttackTimeoutMs = boundedRequestInt(request, "wait_for_attack_timeout_ms", 5000, 100, 10000);
    }
    oCNpc* target = nullptr;
    std::string targetId;
    if (command == "combat_attack" || command == "combat_block" || command == "combat_dodge" ||
        (command == "weapon_draw" && request.contains("target_vob_id"))) {
        if (request.contains("target_vob_id")) {
            if (!request["target_vob_id"].is_string()) fail("invalid_request", "target_vob_id must be a string");
            targetId = request["target_vob_id"].get<std::string>();
            zCVob* targetVob = resolveVobHandle(targetId, world);
            if (!targetVob || !classIsOrDerives(targetVob, oCNpc::classDef) || targetVob == player)
                fail("combat_target_unavailable", "target_vob_id does not identify a live NPC in the active world");
            target = static_cast<oCNpc*>(targetVob);
        } else if (player->enemy) {
            target = player->enemy;
            targetId = vobHandle(target);
            if (resolveVobHandle(targetId, world) != target) target = nullptr;
        }
        if (!target) fail("combat_target_unavailable", "this action requires an NPC target from current diagnostics or the player's enemy focus");
        if (target->IsDead() || target->IsUnconscious()) fail("combat_target_unavailable", "target NPC is already dead or unconscious");
        if (request.contains("target_vob_id")) {
            player->SetEnemy(target);
            player->SetFocusVob(target);
            player->TurnToEnemy();
        } else if (target != player->enemy && target != player->GetFocusVob())
            fail("combat_target_not_focused", "single combat actions require the target to be the active enemy or current focus; use combat_engage to maintain a selected target");
    }
    unsigned short key = 0;
    unsigned short secondaryKey = 0;
    bool combatBlockMessageSubmitted = false;
    if (command == "weapon_draw" || command == "weapon_sheath") {
        int drawTargetMode = 0;
        if (request.contains("weapon_type")) {
            if (command != "weapon_draw" || !request["weapon_type"].is_string())
                fail("invalid_request", "weapon_type is only supported as a string for weapon_draw");
            const std::string type = request["weapon_type"].get<std::string>();
            oCItem* ranged = player->GetEquippedRangedWeapon();
            if (type == "fist") drawTargetMode = NPC_WEAPON_FIST;
            else if (type == "bow") drawTargetMode = NPC_WEAPON_BOW;
            else if (type == "crossbow") drawTargetMode = NPC_WEAPON_CBOW;
            else fail("invalid_request", "weapon_type must be bow, crossbow, or fist");
            const int flag = type == "bow" ? ITM_FLAG_BOW : ITM_FLAG_CROSSBOW;
            if (type != "fist" && (!ranged || !ranged->HasFlag(flag)))
                fail("weapon_unavailable", "the requested ranged weapon is not equipped");
        }
        oCItem* equippedWeapon = player->GetEquippedMeleeWeapon();
        if (!equippedWeapon) equippedWeapon = player->GetEquippedRangedWeapon();
        if (!equippedWeapon && npcWeaponModeIsDrawn(player->GetWeaponMode())) equippedWeapon = npcHeldWeapon(player);
        // Fists and a ready spell are stances without a weapon. Only this command ends them.
        const bool fists = drawTargetMode == NPC_WEAPON_FIST || (command == "weapon_sheath" &&
            (player->GetWeaponMode() == NPC_WEAPON_FIST || player->GetWeaponMode() == NPC_WEAPON_MAG));
        if (!equippedWeapon && !fists) fail("weapon_unavailable", "player has no equipped weapon for this action");
        oCAniCtrl_Human* animationController = player->GetAnictrl();
        if (!animationController) fail("input_unavailable", "player animation controller is unavailable");
        const int weaponMode = player->GetWeaponMode();
        if (command == "weapon_draw" && (npcWeaponModeIsDrawn(weaponMode) || (fists && weaponMode == NPC_WEAPON_FIST)))
            fail("weapon_action_unavailable", "a weapon is drawn or its draw animation is already in progress");
        if (command == "weapon_sheath" && !fists && !npcWeaponModeIsDrawn(weaponMode))
            fail("weapon_action_unavailable", "player weapon animation mode is not the normal drawn-weapon stance");
        zCEventManager* eventManager = player->GetEM();
        if (!eventManager) fail("event_manager_unavailable", "player event manager is unavailable");
        const int weaponModeBefore = player->GetWeaponMode();
        const int animationModeBefore = animationController->wmode;
        const auto subtype = command == "weapon_draw" ? oCMsgWeapon::EV_DRAWWEAPON : oCMsgWeapon::EV_REMOVEWEAPON;
        auto* message = zNEW(oCMsgWeapon(subtype, drawTargetMode, 0));
        eventManager->OnMessage(message, player);
        lastCombatActionResult = {{"id", requestState.id}, {"command", command}, {"status", "message_submitted"},
            {"source", command == "weapon_draw" ? "oCMsgWeapon::EV_DRAWWEAPON" : "oCMsgWeapon::EV_REMOVEWEAPON"},
            {"target_mode_requested", drawTargetMode},
            {"message_submitted", true}, {"weapon_mode_before", weaponModeBefore},
            {"animation_mode_before", animationModeBefore}, {"input_released", true}, {"effect_confirmed", false}};
        appendRuntimeEvent("combat.weapon_message_submitted", lastCombatActionResult);
        return {{"ok", true}, {"action_id", requestState.id}, {"command", command},
            {"status", "submitted"}, {"source", lastCombatActionResult["source"]},
            {"target_mode_requested", drawTargetMode},
            {"message_submitted", true}, {"weapon_mode_before", weaponModeBefore},
            {"animation_mode_before", animationModeBefore}, {"input_released", true},
            {"result_confirmed", false}, {"result_requires_observation", true}};
    } else if (command == "combat_attack") {
        key = GAME_ACTION; secondaryKey = GAME_UP;
    } else if (command == "combat_block") {
        player->TurnToEnemy();
        if (!waitForIncomingAttack) {
            zCEventManager* eventManager = player->GetEM();
            if (!eventManager) fail("event_manager_unavailable", "player event manager is unavailable");
            auto* message = zNEW(oCMsgAttack(oCMsgAttack::EV_PARADE, target, 0.0f));
            eventManager->OnMessage(message, player);
            combatBlockMessageSubmitted = true;
            appendRuntimeEvent("combat.block_message_submitted", {
                {"id", requestState.id}, {"command", command}, {"source", "oCMsgAttack::EV_PARADE"},
                {"target_vob_id", targetId}, {"target_fight_move_id", target->GetCurrentFightMove()},
                {"message_submitted", true}, {"input_released", true},
                {"trigger_phase", "single_action"}});
        }
        // EV_PARADE alone only queues the animation. Also provide the normal
        // gameplay guard key through the PendingCombatAction window below.
        key = GAME_PARADE;
    } else if (command == "combat_dodge") {
        key = GAME_DOWN;
        if (dodgeDirection == "strafe_left") secondaryKey = GAME_STRAFELEFT;
        else if (dodgeDirection == "strafe_right") secondaryKey = GAME_STRAFERIGHT;
    } else {
        fail("unknown_command", "unknown combat action");
    }
    PendingCombatAction action;
    action.active = true;
    action.id = requestState.id;
    action.command = command;
    action.targetVobId = targetId;
    action.direction = command == "combat_dodge" ? dodgeDirection : command == "combat_block" ? "guard" : "backward";
    action.world = world;
    action.player = player;
    action.target = target;
    action.blockAttackCycleActive = command == "combat_block" && waitForIncomingAttack && target &&
        isIncomingAttackFightMove(target->GetCurrentFightMove());
    action.blockAttackCyclesObserved = action.blockAttackCycleActive ? 1 : 0;
    action.inputKey = key;
    action.secondaryInputKey = secondaryKey;
    if (command == "combat_attack" &&
        (player->GetWeaponMode() == NPC_WEAPON_BOW || player->GetWeaponMode() == NPC_WEAPON_CBOW)) {
        // Aim before pressing forward. A single simultaneous input frame can
        // finish before ZenGin enters its ranged aiming state.
        action.rangedAimPending = true;
        action.secondaryInputKey = 0;
    }
    action.blockMessageSubmitted = combatBlockMessageSubmitted;
    action.waitForIncomingAttack = waitForIncomingAttack;
    action.inputFramesRemaining = waitForIncomingAttack ? 0 : command == "combat_block" ? 4 : 1;
    action.submittedAtMs = unixTimeMs();
    action.waitForAttackDeadlineMs = waitForIncomingAttack ?
        action.submittedAtMs + static_cast<std::uint64_t>(waitForAttackTimeoutMs) : 0;
    action.deadlineMs = action.submittedAtMs + (waitForIncomingAttack ?
        static_cast<std::uint64_t>(waitForAttackTimeoutMs + 1500) : 3000);
    action.damageEventIdBefore = nextCombatDamageEventId - 1;
    action.playerHealthBefore = player->GetAttribute(NPC_ATR_HITPOINTS);
    action.targetHealthBefore = target ? target->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    action.weaponModeBefore = player->GetWeaponMode();
    pendingCombatAction = action;
    lastCombatActionResult = {{"id", action.id}, {"command", command},
        {"status", waitForIncomingAttack ? "waiting_for_target_attack" : "submitted"},
        {"target_vob_id", targetId.empty() ? json(nullptr) : json(targetId)},
        {"input", key}, {"secondary_input", secondaryKey ? json(secondaryKey) : json(nullptr)},
        {"direction", action.direction},
        {"movement_method", combatActionInputMethod(action)},
        {"control_ai_frames", 0}, {"wait_for_attack", waitForIncomingAttack},
        {"wait_for_attack_timeout_ms", waitForIncomingAttack ? waitForAttackTimeoutMs : 0},
        {"input_released", !pendingCombatAction.blockInputStateSaved}, {"result_confirmed", false}};
    if (command == "combat_block") {
        lastCombatActionResult["message_submitted"] = combatBlockMessageSubmitted;
        lastCombatActionResult["defend_message_submitted"] = pendingCombatAction.blockDefendMessageSubmitted;
        lastCombatActionResult["input_frames"] = waitForIncomingAttack ? 0 : action.inputFramesRemaining;
    }
    appendRuntimeEvent("combat.action_submitted", lastCombatActionResult);
    json response = {{"ok", true}, {"action_id", action.id}, {"command", command},
        {"status", waitForIncomingAttack ? "waiting_for_target_attack" : "submitted"},
        {"target_vob_id", targetId.empty() ? json(nullptr) : json(targetId)},
        {"weapon_mode_before", action.weaponModeBefore}, {"input", key},
        {"direction", action.direction},
        {"movement_method", combatActionInputMethod(action)},
        {"secondary_input", secondaryKey ? json(secondaryKey) : json(nullptr)},
        {"control_ai_frames", 0}, {"wait_for_attack", waitForIncomingAttack},
        {"wait_for_attack_timeout_ms", waitForIncomingAttack ? waitForAttackTimeoutMs : 0},
        {"input_released", !pendingCombatAction.blockInputStateSaved}, {"result_confirmed", false}};
    if (command == "combat_block") {
        response["source"] = "oCMsgAttack::EV_PARADE";
        response["message_submitted"] = combatBlockMessageSubmitted;
        response["defend_message_submitted"] = pendingCombatAction.blockDefendMessageSubmitted;
        response["input_frames"] = action.inputFramesRemaining;
        response["input_key"] = "GAME_PARADE";
        response["wait_for_attack_timeout_ms"] = waitForIncomingAttack ? waitForAttackTimeoutMs : 0;
        response["result_requires_observation"] = true;
    }
    return response;
}

bool isIncomingAttackFightMove(int fightMove);

void processPendingCombatAction() {
    if (!pendingCombatAction.active) return;
    const std::uint64_t now = unixTimeMs();
    const auto finishUnconfirmed = [now](const std::string& reason, int playerHealthAfter = -1) {
        const PendingCombatAction action = pendingCombatAction;
        lastCombatActionResult = {{"id", action.id}, {"command", action.command},
            {"status", "input_not_processed"}, {"reason", reason},
            {"control_ai_frames", action.controlAiFrames}, {"input_released", true},
            {"direction", action.direction},
            {"movement_method", combatActionInputMethod(action)},
            {"effect_confirmed", false}, {"wait_for_attack", action.waitForIncomingAttack}};
        if (action.command == "combat_block") {
            lastCombatActionResult["message_submitted"] = action.blockMessageSubmitted;
            lastCombatActionResult["defend_message_submitted"] = action.blockDefendMessageSubmitted;
            lastCombatActionResult["parade_message_submitted"] = action.blockParadeMessageSubmitted;
            lastCombatActionResult["defense_state_observed"] = action.playerDefendingObserved;
            lastCombatActionResult["attack_cycles_observed"] = action.blockAttackCyclesObserved;
            if (action.waitForIncomingAttack)
                lastCombatActionResult["player_can_parade_frames"] = action.playerCanParadeFrames;
        }
        if (action.waitForIncomingAttack) {
            lastCombatActionResult["player_damage_before_input"] = action.preInputDamageObserved;
            lastCombatActionResult["attack_move_observed"] = action.targetAttackMoveObserved;
            lastCombatActionResult["attack_distance_observed"] = action.targetAttackDistanceObserved >= 0.0f ?
                json(action.targetAttackDistanceObserved) : json(nullptr);
            lastCombatActionResult["threat_wait_ms"] = now > action.submittedAtMs ? now - action.submittedAtMs : 0;
            lastCombatActionResult["attack_windows_missed"] = action.attackWindowsMissed;
            lastCombatActionResult["attack_move_rejected_before_input"] = action.lastAttackMoveRejected;
        }
        if (playerHealthAfter >= 0) {
            lastCombatActionResult["player_health_before"] = action.playerHealthBefore;
            lastCombatActionResult["player_health_after"] = playerHealthAfter;
        }
        appendRuntimeEvent("combat.action_unconfirmed", lastCombatActionResult);
        releaseCombatActionBlockInput(pendingCombatAction);
        pendingCombatAction = PendingCombatAction{};
    };

    if (pendingCombatAction.waitForIncomingAttack) {
        oCNpc* activePlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        const bool playerUnavailable = currentWorld() != pendingCombatAction.world ||
            !activePlayer || activePlayer != pendingCombatAction.player ||
            activePlayer->IsDead() || activePlayer->IsUnconscious();
        if (playerUnavailable) {
            const int healthAfter = activePlayer && activePlayer == pendingCombatAction.player ?
                activePlayer->GetAttribute(NPC_ATR_HITPOINTS) : -1;
            finishUnconfirmed("player_unavailable", healthAfter);
            return;
        }
        zCVob* liveTarget = resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world);
        if (!liveTarget || liveTarget != pendingCombatAction.target ||
            !classIsOrDerives(liveTarget, oCNpc::classDef)) {
            finishUnconfirmed("target_unavailable");
            return;
        }
        auto* activeTarget = static_cast<oCNpc*>(liveTarget);
        if (activeTarget->IsDead() || activeTarget->IsUnconscious()) {
            finishUnconfirmed("target_unavailable");
            return;
        }
        if (pendingCombatAction.command == "combat_block" &&
            pendingCombatAction.attackWindowValidatedForInput && pendingCombatAction.blockGuardInputActive) {
            const bool attackStillIncoming = activeTarget->enemy == activePlayer &&
                isIncomingAttackFightMove(activeTarget->GetCurrentFightMove());
            if (!attackStillIncoming) {
                releaseCombatActionBlockInput(pendingCombatAction);
                appendRuntimeEvent("combat.block_guard_input_released", {
                    {"id", pendingCombatAction.id}, {"target_vob_id", pendingCombatAction.targetVobId},
                    {"reason", "target_attack_cycle_ended"}, {"guard_was_active", true},
                    {"target_fight_move_id", activeTarget->GetCurrentFightMove()},
                    {"input_released", !pendingCombatAction.blockInputStateSaved}});
            }
        }
    }

    if (pendingCombatAction.waitForIncomingAttack && pendingCombatAction.inputFramesRemaining == 0) {
        PendingCombatAction& action = pendingCombatAction;
        if (action.attackWindowValidatedForInput && action.controlAiFrames > 0) {
            recordPendingCombatActionCompletion();
            return;
        }
        oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        if (currentWorld() != action.world || !player || player != action.player || player->IsDead() ||
            player->IsUnconscious()) {
            finishUnconfirmed("player_unavailable");
            return;
        }
        zCVob* liveVob = resolveVobHandle(action.targetVobId, action.world);
        if (!liveVob || liveVob != action.target || !classIsOrDerives(liveVob, oCNpc::classDef)) {
            finishUnconfirmed("target_unavailable");
            return;
        }
        oCNpc* target = static_cast<oCNpc*>(liveVob);
        if (target->IsDead() || target->IsUnconscious()) {
            finishUnconfirmed("target_unavailable");
            return;
        }
        const int targetMove = target->GetCurrentFightMove();
        const bool targetHostile = target->IsHostile(player) != 0;
        // Some scripted humanoids retaliate with the player as their current
        // enemy while IsHostile(player) is still false (for example, guards
        // enforcing a trespass rule). The live enemy link plus an attack move
        // is direct evidence of an incoming strike; do not reject it using the
        // tactical hostility predicate or a smaller player-centered range
        // estimate than the engine's own authored attack/parry windows.
        const bool targetEngagedPlayer = target->enemy == player;
        const float distance = player->GetDistanceToVob(*target);
        const float maximumDistance = static_cast<float>(std::max(player->GetFightRange(), 100) + 50);
        const bool incomingAttackMove = isIncomingAttackFightMove(targetMove);
        if (!incomingAttackMove) action.lastAttackMoveRejected = -1;
        const bool playerDamagedByTarget = combatActionPlayerDamagedByTargetSinceSubmission(
            player, action.targetVobId, action.damageEventIdBefore);
        if (playerDamagedByTarget) {
            action.preInputDamageObserved = true;
            action.playerHealthBefore = player->GetAttribute(NPC_ATR_HITPOINTS);
            action.damageEventIdBefore = nextCombatDamageEventId - 1;
        }
        if (playerDamagedByTarget && incomingAttackMove && action.lastAttackMoveRejected < 0) {
            // A long lunge may resolve outside the player's current input range. Treat
            // that hit as consuming the whole active attack phase, so the same move
            // cannot become a late dodge window when the NPC closes the distance again.
            action.lastAttackMoveRejected = targetMove;
            ++action.attackWindowsMissed;
            lastCombatActionResult = {{"id", action.id}, {"command", action.command},
                {"status", "waiting_for_next_attack"}, {"reason", "target_damage_resolved_before_input"},
                {"target_vob_id", action.targetVobId}, {"attack_move_id", targetMove},
                {"attack_distance", distance}, {"player_damage_before_input", true},
                {"direction", action.direction}, {"wait_for_attack", true},
                {"input_released", true}};
            appendRuntimeEvent(action.command == "combat_block" ?
                "combat.block_attack_window_rejected" : "combat.dodge_attack_window_rejected", lastCombatActionResult);
        }
        const bool attackInActionRange = action.command == "combat_block" || distance <= maximumDistance;
        if (targetEngagedPlayer && incomingAttackMove && std::isfinite(distance) && attackInActionRange &&
            action.lastAttackMoveRejected < 0) {
            action.targetAttackMoveObserved = targetMove;
            action.targetAttackDistanceObserved = distance;
            action.targetHostileAtInput = targetHostile;
            action.threatObservedAtMs = now;
            action.attackWindowValidatedForInput = false;
            // The input is set once here, after the target's attack window has been
            // validated. Keeping the budget out of the per-frame hook avoids resetting
            // the counter on every AI frame and holding movement until timeout.
            action.inputFramesRemaining = action.command == "combat_block" ?
                kWaitForAttackBlockMaxAiFrames : kWaitForAttackDodgeAiFrames;
            lastCombatActionResult = {{"id", action.id}, {"command", action.command},
                {"status", "attack_window_observed"}, {"reason", "incoming_attack_observed"},
                {"target_vob_id", action.targetVobId}, {"attack_move_id", targetMove},
                {"attack_distance", distance}, {"target_hostile", targetHostile},
                {"target_engaged_player", targetEngagedPlayer},
                {"player_damage_before_input", action.preInputDamageObserved},
                {"direction", action.direction},
                {"movement_method", combatActionInputMethod(action)},
                {"threat_wait_ms", now - action.submittedAtMs}, {"wait_for_attack", true},
                {"control_ai_frames", action.controlAiFrames},
                {"input_released", !action.blockInputStateSaved}};
            appendRuntimeEvent(action.command == "combat_block" ?
                "combat.block_threat_observed" : "combat.dodge_threat_observed", lastCombatActionResult);
            return;
        }
        const bool playerDamagedWhileWaiting =
            player->GetAttribute(NPC_ATR_HITPOINTS) < action.playerHealthBefore ||
            combatActionPlayerDamagedSinceSubmission(player, action.damageEventIdBefore);
        if (playerDamagedWhileWaiting) {
            action.preInputDamageObserved = true;
            action.playerHealthBefore = player->GetAttribute(NPC_ATR_HITPOINTS);
            action.damageEventIdBefore = nextCombatDamageEventId - 1;
        }
        if (now < action.waitForAttackDeadlineMs) return;
        finishUnconfirmed(action.attackWindowsMissed > 0 ?
            "attack_window_missed_before_input" : "attack_window_not_observed");
        return;
    }
    if (pendingCombatAction.inputFramesRemaining == 0 || now < pendingCombatAction.deadlineMs) return;
    finishUnconfirmed("player_ai_did_not_process_input");
}

bool isIncomingAttackFightMove(int fightMove) {
    return fightMove == oCNpc::NPC_FIGHTMOVE_TURNTOHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_ATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_SIDEATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_FRONTATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_TRIPLEATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_WHIRLATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_MASTERATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_PREHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_COMBOZONE ||
        fightMove == oCNpc::NPC_FIGHTMOVE_STORMPREHIT;
}

bool isAdaptiveThreatToPlayer(oCNpc* npc, oCNpc* player) {
    return npc && player && devbridge::combat::isAdaptiveThreatToPlayer(
        npc->IsHostile(player) != 0, npc->enemy == player);
}

void pruneAdaptiveThreatPool(PendingCombatController& combat, oCNpc* player) {
    if (!player || !combat.world || currentWorld() != combat.world) return;
    std::vector<std::string> live;
    live.reserve(combat.extraTargetVobIds.size());
    std::unordered_set<std::string> seen;
    seen.reserve(combat.extraTargetVobIds.size());
    for (const std::string& id : combat.extraTargetVobIds) {
        if (id.empty() || id == combat.targetVobId || !seen.insert(id).second) continue;
        zCVob* vob = resolveVobHandle(id, combat.world);
        if (!vob || vob == player || !classIsOrDerives(vob, oCNpc::classDef)) continue;
        auto* npc = static_cast<oCNpc*>(vob);
        if (npc->IsDead() || npc->IsUnconscious() || !isAdaptiveThreatToPlayer(npc, player)) continue;
        live.push_back(id);
    }
    combat.extraTargetVobIds.swap(live);
}

float adaptiveThreatPriority(oCNpc* candidate, oCNpc* player) {
    if (!candidate || !player) return std::numeric_limits<float>::infinity();
    const float distance = player->GetDistanceToVob(*candidate);
    if (!std::isfinite(distance)) return std::numeric_limits<float>::infinity();
    float score = distance;
    if (candidate->enemy == player) score -= 300.0f;
    if (isIncomingAttackFightMove(candidate->GetCurrentFightMove())) score -= 700.0f;
    return score;
}

bool registerAdaptiveThreatTarget(PendingCombatController& combat, oCNpc* player,
                                  const std::string& id, const char* source) {
    if (id.empty()) return false;
    combat.trackedCombatTargetVobIds.insert(id);
    if (!player || !combat.world || currentWorld() != combat.world || id == combat.targetVobId)
        return false;

    pruneAdaptiveThreatPool(combat, player);
    if (std::find(combat.extraTargetVobIds.begin(), combat.extraTargetVobIds.end(), id) !=
        combat.extraTargetVobIds.end()) return false;

    zCVob* vob = resolveVobHandle(id, combat.world);
    if (!vob || vob == player || !classIsOrDerives(vob, oCNpc::classDef)) return false;
    auto* candidate = static_cast<oCNpc*>(vob);
    if (candidate->IsDead() || candidate->IsUnconscious() || !isAdaptiveThreatToPlayer(candidate, player))
        return false;

    std::string evictedId;
    if (combat.extraTargetVobIds.size() >= 16) {
        std::size_t worstIndex = combat.extraTargetVobIds.size();
        float worstScore = -std::numeric_limits<float>::infinity();
        for (std::size_t index = 0; index < combat.extraTargetVobIds.size(); ++index) {
            const std::string& activeId = combat.extraTargetVobIds[index];
            if (activeId == combat.targetVobId) continue;
            zCVob* activeVob = resolveVobHandle(activeId, combat.world);
            if (!activeVob || activeVob == player || !classIsOrDerives(activeVob, oCNpc::classDef)) continue;
            const float score = adaptiveThreatPriority(static_cast<oCNpc*>(activeVob), player);
            if (score > worstScore) {
                worstScore = score;
                worstIndex = index;
            }
        }
        if (worstIndex >= combat.extraTargetVobIds.size() ||
            adaptiveThreatPriority(candidate, player) >= worstScore) {
            appendRuntimeEvent("combat.threat_pool_full", {
                {"combat_id", combat.combatId}, {"target_vob_id", id},
                {"pool_size", combat.extraTargetVobIds.size()},
                {"source", source ? source : "unknown"}, {"status", "history_retained_not_active"}});
            return false;
        }
        evictedId = combat.extraTargetVobIds[worstIndex];
        combat.extraTargetVobIds.erase(combat.extraTargetVobIds.begin() +
                                       static_cast<std::ptrdiff_t>(worstIndex));
    }

    combat.extraTargetVobIds.push_back(id);
    appendRuntimeEvent("combat.threat_registered", {
        {"combat_id", combat.combatId}, {"target_vob_id", id},
        {"distance", player->GetDistanceToVob(*candidate)},
        {"fight_move_id", candidate->GetCurrentFightMove()},
        {"targets_player", candidate->enemy == player},
        {"source", source ? source : "unknown"}, {"pool_size", combat.extraTargetVobIds.size()},
        {"evicted_target_vob_id", evictedId.empty() ? json(nullptr) : json(evictedId)},
        {"status", "observed"}});
    return true;
}

int countNearbyHostileAttackers(PendingCombatController& combat, oCNpc* player, float maxDistance) {
    if (!player || !combat.world || currentWorld() != combat.world) return 0;
    std::vector<std::string> ids;
    ids.reserve(combat.extraTargetVobIds.size() + 1);
    ids.push_back(combat.targetVobId);
    ids.insert(ids.end(), combat.extraTargetVobIds.begin(), combat.extraTargetVobIds.end());
    std::unordered_set<std::string> seen;
    int count = 0;
    for (const std::string& id : ids) {
        if (id.empty() || !seen.insert(id).second) continue;
        zCVob* vob = resolveVobHandle(id, combat.world);
        if (!vob || vob == player || !classIsOrDerives(vob, oCNpc::classDef)) continue;
        auto* npc = static_cast<oCNpc*>(vob);
        if (npc->IsDead() || npc->IsUnconscious() || npc->enemy != player) continue;
        const float distance = player->GetDistanceToVob(*npc);
        if (std::isfinite(distance) && distance <= maxDistance) ++count;
    }
    return count;
}

bool calculateGroupRetreatHeading(PendingCombatController& combat, oCNpc* player, float maxDistance,
                                  zVEC3& heading) {
    if (!player || !combat.world || currentWorld() != combat.world) return false;
    const zVEC3 playerPosition = vobPosition(player);
    float towardX = 0.0f;
    float towardZ = 0.0f;
    std::vector<std::string> ids;
    ids.reserve(combat.extraTargetVobIds.size() + 1);
    ids.push_back(combat.targetVobId);
    ids.insert(ids.end(), combat.extraTargetVobIds.begin(), combat.extraTargetVobIds.end());
    std::unordered_set<std::string> seen;
    for (const std::string& id : ids) {
        if (id.empty() || !seen.insert(id).second) continue;
        zCVob* vob = resolveVobHandle(id, combat.world);
        if (!vob || vob == player || !classIsOrDerives(vob, oCNpc::classDef)) continue;
        auto* npc = static_cast<oCNpc*>(vob);
        if (npc->IsDead() || npc->IsUnconscious() || npc->enemy != player) continue;
        const float distance = player->GetDistanceToVob(*npc);
        if (!std::isfinite(distance) || distance > maxDistance) continue;
        const zVEC3 position = vobPosition(npc);
        towardX += position.n[0] - playerPosition.n[0];
        towardZ += position.n[2] - playerPosition.n[2];
    }
    // GAME_DOWN moves backward relative to the facing vector, so face the mean
    // threat direction to move physically away from the group.
    return unitHorizontalDirection(zVEC3(towardX, 0.0f, towardZ), heading);
}

bool eventManagerOwnsCombatBlockMessage(zCEventManager* eventManager,
    zCEventMessage* message, oCNpc* target, int messageSubtype) {
    if (!eventManager || !message) return false;
    const auto isOurMessage = [message, target, messageSubtype](zCEventMessage* candidate) {
        if (candidate != message || candidate->_GetClassDef() != oCMsgAttack::classDef ||
            candidate->GetSubType() != messageSubtype)
            return false;
        const auto* attack = static_cast<const oCMsgAttack*>(candidate);
        return attack->target == target;
    };
    if (isOurMessage(eventManager->GetActiveMessage())) return true;
    const int messageCount = eventManager->GetNumMessages();
    for (int index = 0; index < messageCount; ++index)
        if (isOurMessage(eventManager->GetEventMessage(index))) return true;
    return false;
}

bool submitCombatBlockMessage(PendingCombatController& combat, oCNpc* player,
    oCNpc* target, oCMsgAttack::TAttackSubType messageSubtype, const char* source,
    const char* triggerPhase, const char* framePhase, bool renewal = false) {
    if (!player || !target) return false;
    alignPlayerForCombatGuard(combat);
    const zVEC3 playerPosition = vobPosition(player);
    const zVEC3 targetPosition = vobPosition(target);
    zVEC3 targetDirectionUnit;
    const bool targetDirectionValid = unitHorizontalDirection(
        zVEC3(targetPosition.n[0] - playerPosition.n[0], 0.0f,
              targetPosition.n[2] - playerPosition.n[2]), targetDirectionUnit);
    oCAniCtrl_Human* animationController = player->GetAnictrl();
    const int playerFightMoveBeforeMessage = player->GetCurrentFightMove();
    const int canParadeAttackerBeforeMessage = animationController ? animationController->CanParade(target) : -1;
    json playerFacingDotToTargetBeforeMessage = nullptr;
    zVEC3 playerFacingUnit;
    if (targetDirectionValid && unitHorizontalDirection(player->GetAtVectorWorld(), playerFacingUnit)) {
        const float facingDot = playerFacingUnit.n[0] * targetDirectionUnit.n[0] +
            playerFacingUnit.n[2] * targetDirectionUnit.n[2];
        if (std::isfinite(facingDot)) playerFacingDotToTargetBeforeMessage = facingDot;
    }
    zCEventManager* eventManager = player->GetEM();
    if (!eventManager) return false;

    // Both attack messages describe a defense attempt; the player's ordinary
    // GAME_PARADE input must remain held for ZenGin to resolve the actual guard.
    // EV_DEFEND may select the overlay animation, but the overlay alone did not
    // prevent damage in the retained runtime trace.
    holdCombatGuardInput(combat);

    auto* message = zNEW(oCMsgAttack(messageSubtype, target, 0.0f));
    eventManager->OnMessage(message, player);
    ++combat.blockMessageSubmissions;
    ++combat.blockMessageSubmissionsThisAttempt;
    if (combat.adaptive && messageSubtype == oCMsgAttack::EV_PARADE)
        combat.adaptiveParadeMessageLatched = true;
    const bool isDefendOverlay = messageSubtype == oCMsgAttack::EV_DEFEND;
    if (isDefendOverlay) {
        ++combat.blockDefendOverlaySubmissions;
        ++combat.blockDefendOverlaySubmissionsThisAttempt;
    }
    const bool queued = eventManagerOwnsCombatBlockMessage(eventManager, message, target, messageSubtype);
    if (queued) {
        combat.blockQueuedMessageManager = eventManager;
        combat.blockQueuedMessage = message;
        combat.blockQueuedMessageTarget = target;
        combat.blockQueuedMessageSubtype = messageSubtype;
        combat.blockQueuedMessageSource = source ? source : "unknown";
    }
    appendRuntimeEvent("combat.block_message_submitted", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"source", source ? source : "unknown"}, {"message_subtype", messageSubtype},
        {"trigger_phase", triggerPhase ? triggerPhase : "unknown"},
        {"frame_phase", framePhase ? framePhase : "unknown"},
        {"player_fight_move_before_message", playerFightMoveBeforeMessage},
        {"player_can_parade_attacker_before_message", canParadeAttackerBeforeMessage >= 0 ?
            json(canParadeAttackerBeforeMessage != 0) : json(nullptr)},
        {"player_facing_dot_to_target_before_message", playerFacingDotToTargetBeforeMessage},
        {"message_submitted", true}, {"queued_after_submit", queued},
        {"queued_message_tracked", queued}, {"is_defend_overlay", isDefendOverlay},
        {"renewal", renewal}});
    return true;
}

oCMsgAttack::TAttackSubType combatGuardMessageSubtype(const PendingCombatController& combat,
                                                       oCNpc* player, oCNpc* target) {
    if (!combat.adaptive) return oCMsgAttack::EV_PARADE;
    oCAniCtrl_Human* animationController = player ? player->GetAnictrl() : nullptr;
    // EV_PARADE is only sent when ZenGin's live window query says the target can be
    // parried. Otherwise retain the adaptive EV_DEFEND overlay and its safe fallback.
    return animationController && target && animationController->CanParade(target) != 0 ?
        oCMsgAttack::EV_PARADE : oCMsgAttack::EV_DEFEND;
}

const char* combatGuardMessageSource(oCMsgAttack::TAttackSubType subtype) {
    return subtype == oCMsgAttack::EV_PARADE ?
        "oCMsgAttack::EV_PARADE" : "oCMsgAttack::EV_DEFEND";
}

void observeCombatBlockMessage(PendingCombatController& combat, oCNpc* player) {
    if (!combat.blockQueuedMessage) return;
    zCEventManager* currentManager = player ? player->GetEM() : nullptr;
    const bool sameManager = currentManager && currentManager == combat.blockQueuedMessageManager;
    const bool stillOwned = sameManager && eventManagerOwnsCombatBlockMessage(
        currentManager, combat.blockQueuedMessage, combat.blockQueuedMessageTarget,
        combat.blockQueuedMessageSubtype);
    if (stillOwned) return;
    appendRuntimeEvent("combat.block_message_no_longer_queued", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"source", combat.blockQueuedMessageSource}, {"message_subtype", combat.blockQueuedMessageSubtype},
        {"reason", sameManager ? "message_not_found" : "event_manager_changed"},
        {"parry_confirmed", false}});
    combat.blockQueuedMessageManager = nullptr;
    combat.blockQueuedMessage = nullptr;
    combat.blockQueuedMessageTarget = nullptr;
    combat.blockQueuedMessageSubtype = 0;
    combat.blockQueuedMessageSource.clear();
}

void cancelQueuedCombatMessage(PendingCombatController& combat, oCNpc* player,
    const char* reason) {
    zCEventManager* eventManager = player ? player->GetEM() : nullptr;
    const bool sameManager = eventManager && eventManager == combat.blockQueuedMessageManager;
    const bool stillOwned = sameManager && eventManagerOwnsCombatBlockMessage(
        eventManager, combat.blockQueuedMessage, combat.blockQueuedMessageTarget,
        combat.blockQueuedMessageSubtype);
    bool deleteCalled = false;
    bool removalConfirmed = false;
    if (stillOwned) {
        eventManager->Delete(combat.blockQueuedMessage);
        deleteCalled = true;
        removalConfirmed = !eventManagerOwnsCombatBlockMessage(
            eventManager, combat.blockQueuedMessage, combat.blockQueuedMessageTarget,
            combat.blockQueuedMessageSubtype);
        if (combat.blockQueuedMessageSubtype == oCMsgAttack::EV_DEFEND) {
            ++combat.blockDefendOverlayCancellations;
            ++combat.blockDefendOverlayCancellationsThisAttempt;
        }
    }
    if (combat.blockQueuedMessage) appendRuntimeEvent("combat.block_message_cleanup", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"source", combat.blockQueuedMessageSource},
        {"message_subtype", combat.blockQueuedMessageSubtype},
        {"reason", reason ? reason : "unknown"},
        {"same_event_manager", sameManager}, {"message_was_queued", stillOwned},
        {"delete_called", deleteCalled}, {"removal_confirmed", removalConfirmed}});
    combat.blockQueuedMessageManager = nullptr;
    combat.blockQueuedMessage = nullptr;
    combat.blockQueuedMessageTarget = nullptr;
    combat.blockQueuedMessageSubtype = 0;
    combat.blockQueuedMessageSource.clear();
}

void startAdaptiveDodge(PendingCombatController& combat, oCNpc* player, std::uint64_t now) {
    const bool left = combat.strafeSide < 0;
    oCAniCtrl_Human* animationController = player ? player->GetAnictrl() : nullptr;
    const int playerFightMoveBefore = player ? player->GetCurrentFightMove() : -1;
    const bool canStrafe = player && animationController && player->CanStrafe(left ? 1 : 0, -1) != 0;
    // Strafe animation alone did not move the hero in open runtime tests. Keep
    // the previously observed physical back-and-side input for the complete AI
    // frame budget; CanStrafe remains recorded for later refinement.
    combat.inputKey = GAME_DOWN;
    combat.secondaryInputKey = left ? GAME_STRAFELEFT : GAME_STRAFERIGHT;
    combat.inputFramesRemaining = kAdaptiveDodgeAiFrames;
    combat.actionState = "adaptive_dodge_diagonal_input";
    // Let the dodge input finish, then re-evaluate. The existing fight-move
    // check prevents a new attack while the player's animation is still active.
    combat.nextActionAtMs = now + kAdaptivePostDodgeActionDelayMs;
    combat.strafeSide = -combat.strafeSide;
    ++combat.tacticalDodges;
    appendRuntimeEvent("combat.adaptive_dodge_dispatched", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"direction", left ? "left" : "right"},
        {"movement_method", "diagonal_backward_strafe_input"},
        {"can_strafe", canStrafe}, {"player_fight_move_before", playerFightMoveBefore},
        {"player_fight_move_after", player ? player->GetCurrentFightMove() : -1},
        {"input_frames", combat.inputFramesRemaining},
        {"player_position", player ? vec(vobPosition(player)) : json(nullptr)}});
}

bool dispatchRecoveryCounterAtTargetAiFrame(PendingCombatController& combat, oCNpc* player, oCNpc* target,
                                             float distance, int targetFightMove, int playerFightMove,
                                             bool playerAlive, bool weaponReady, bool stateChanged,
                                             const char* framePhase, std::uint64_t now);
bool isPlayerCombatActionInProgress(int fightMove);

void observeCombatTargetAiFrame(oCAIHuman* self, zCVob* vob, const char* framePhase) {
    if (!self || !vob || pendingCombatController.autonomous) return;
    RuntimePerfScope timing(RuntimePerfMetric::TargetAiObserver, runtimePerfCombatActive, runtimePerfCombatActive);
    // The target list passed to combat_engage is an initial snapshot. During an adaptive
    // fight, learn about nearby hostile NPCs as ZenGin updates their AI, so an attacker
    // approaching from outside the initial list can enter the controller's target pool.
    if (pendingCombatController.active && pendingCombatController.adaptive &&
        framePhase && std::strcmp(framePhase, "before_engine_ai") == 0 &&
        currentWorld() == pendingCombatController.world) {
        oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
        if (player && player == pendingCombatController.player && vob != player &&
            classIsOrDerives(vob, oCNpc::classDef)) {
            auto* candidate = static_cast<oCNpc*>(vob);
            if (!candidate->IsDead() && !candidate->IsUnconscious() &&
                isAdaptiveThreatToPlayer(candidate, player)) {
                const float threatDistance = player->GetDistanceToVob(*candidate);
                if (std::isfinite(threatDistance) && threatDistance <= kAdaptiveThreatTrackDistance) {
                    registerAdaptiveThreatTarget(pendingCombatController, player,
                        vobHandle(candidate), "engine_ai_hostility_observation");
                }
            }
        }
    }
    const bool waitingCombatTargetFrame = pendingCombatAction.active &&
        pendingCombatAction.waitForIncomingAttack &&
        vob == pendingCombatAction.target && currentWorld() == pendingCombatAction.world;
    if (!pendingCombatController.active && !waitingCombatTargetFrame) return;
    // A standalone Wait-for-attack dodge used to notice the enemy phase only from the
    // render pump. React in the selected enemy's pre-AI hook so the player input can
    // be queued before that same engine attack frame is allowed to advance.
    if (waitingCombatTargetFrame && pendingCombatAction.inputFramesRemaining == 0 &&
        framePhase && std::strcmp(framePhase, "before_engine_ai") == 0)
        processPendingCombatAction();
    if (waitingCombatTargetFrame && pendingCombatAction.command == "combat_block" &&
        pendingCombatAction.inputFramesRemaining > 0 && framePhase &&
        std::strcmp(framePhase, "before_engine_ai") == 0) {
        oCNpc* actionPlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        zCVob* liveActionTarget = resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world);
        oCNpc* actionTarget = liveActionTarget && classIsOrDerives(liveActionTarget, oCNpc::classDef) ?
            static_cast<oCNpc*>(liveActionTarget) : nullptr;
        if (actionPlayer == pendingCombatAction.player && actionTarget == vob &&
            self == actionTarget->human_ai) {
            PendingCombatAction& action = pendingCombatAction;
            const int targetMove = actionTarget->GetCurrentFightMove();
            const bool attackMoveActive = isIncomingAttackFightMove(targetMove);
            if (!attackMoveActive && action.blockAttackCycleActive) {
                action.blockAttackCycleActive = false;
                action.blockNextAttackCyclePending = true;
                const bool guardWasActive = action.blockGuardInputActive;
                releaseCombatActionBlockInput(action);
                action.blockDefendPendingForAttackCycle = false;
                appendRuntimeEvent("combat.block_guard_input_released", {
                    {"id", action.id}, {"target_vob_id", action.targetVobId},
                    {"reason", "target_attack_cycle_ended"},
                    {"guard_was_active", guardWasActive},
                    {"target_fight_move_id", targetMove},
                    {"input_released", !action.blockInputStateSaved}});
            } else if (attackMoveActive && !action.blockAttackCycleActive) {
                action.blockAttackCycleActive = true;
                if (action.blockNextAttackCyclePending) {
                    ++action.blockAttackCyclesObserved;
                    action.blockDefendSubmittedForAttackCycle = false;
                    action.blockParadeSubmittedForAttackCycle = false;
                    action.blockDefendPendingForAttackCycle = false;
                    action.blockNextAttackCyclePending = false;
                    appendRuntimeEvent("combat.block_attack_cycle", {
                        {"id", action.id}, {"target_vob_id", action.targetVobId},
                        {"attack_cycle", action.blockAttackCyclesObserved},
                        {"attack_move_id", targetMove}, {"frame_phase", framePhase},
                        {"action", "rearm_guard_after_previous_attack_cycle"}});
                }
            }
            recordPendingBlockAnimationPhase(pendingCombatAction, actionPlayer, actionTarget, framePhase);
            if (attackMoveActive && !action.blockDefendSubmittedForAttackCycle) {
                action.blockDefendPendingForAttackCycle = true;
                action.blockGuardInputActive = true;
            }
        }
    }
    if (!pendingCombatController.active) return;
    PendingCombatController& combat = pendingCombatController;
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    // In a group fight, the selected victim is not necessarily the NPC that is
    // currently attacking the player. Promote a tracked attacker before that
    // NPC's engine AI frame is allowed to resolve its wind-up, so the existing
    // same-frame defense path can react to it instead of observing only the
    // current focus target.
    if (combat.adaptive && player && player == combat.player && vob != player &&
        classIsOrDerives(vob, oCNpc::classDef) &&
        (!framePhase || std::strcmp(framePhase, "before_engine_ai") == 0) &&
        !combat.blockAttemptPending && !combat.adaptiveDefenseActiveForAttackCycle) {
        auto* attacker = static_cast<oCNpc*>(vob);
        const int attackerMove = attacker->GetCurrentFightMove();
        const float attackerDistance = player->GetDistanceToVob(*attacker);
        const bool attackerIsTracked = vobHandle(attacker) == combat.targetVobId ||
            std::find(combat.extraTargetVobIds.begin(), combat.extraTargetVobIds.end(),
                      vobHandle(attacker)) != combat.extraTargetVobIds.end();
        const int defenseRange = std::max(100, player->GetFightRange()) + kCombatEarlyGuardRangeMargin;
        const bool incomingAttack = attackerMove == oCNpc::NPC_FIGHTMOVE_PREHIT ||
            attackerMove == oCNpc::NPC_FIGHTMOVE_STORMPREHIT ||
            attackerMove == oCNpc::NPC_FIGHTMOVE_COMBOZONE;
        if (attackerIsTracked && attacker != combat.target && !attacker->IsDead() &&
            !attacker->IsUnconscious() && attacker->enemy == player && incomingAttack &&
            std::isfinite(attackerDistance) &&
            attackerDistance <= static_cast<float>(defenseRange)) {
            const std::uint64_t observedAt = unixTimeMs();
            const bool recentTargetSwitch = combat.lastTargetSwitchAtMs != 0 &&
                observedAt >= combat.lastTargetSwitchAtMs &&
                observedAt - combat.lastTargetSwitchAtMs < kAdaptiveTargetSwitchCooldownMs;
            if (recentTargetSwitch) {
                const int nearbyHostiles = countNearbyHostileAttackers(
                    combat, player, kAdaptiveGroupRetreatRange);
                bool retreatQueued = false;
                if (nearbyHostiles >= 2 && combat.tacticalOptions.allowRetreat &&
                    combat.inputFramesRemaining == 0 &&
                    (combat.lastGroupRetreatAtMs == 0 || observedAt < combat.lastGroupRetreatAtMs ||
                        observedAt - combat.lastGroupRetreatAtMs >= kAdaptiveGroupRetreatCooldownMs)) {
                    combat.groupRetreatHeadingValid = calculateGroupRetreatHeading(
                        combat, player, kAdaptiveGroupRetreatRange, combat.groupRetreatHeading);
                    combat.inputKey = GAME_DOWN;
                    combat.secondaryInputKey = 0;
                    combat.inputFramesRemaining = kAdaptiveGroupRetreatAiFrames;
                    combat.actionState = "adaptive_group_retreat";
                    combat.nextActionAtMs = observedAt + 800;
                    combat.lastGroupRetreatAtMs = observedAt;
                    combat.adaptiveDefenseActiveForAttackCycle = true;
                    combat.lastDecision = "retreat";
                    combat.lastDecisionReason = "group_threat_during_target_lock";
                    combat.lastDecisionEventAtMs = observedAt;
                    ++combat.tacticalRetreats;
                    retreatQueued = true;
                }
                appendRuntimeEvent("combat.target_switch_deferred", {
                    {"combat_id", combat.combatId}, {"current_target_vob_id", combat.targetVobId},
                    {"incoming_target_vob_id", vobHandle(attacker)},
                    {"attacker_fight_move_id", attackerMove}, {"distance", attackerDistance},
                    {"target_switch_cooldown_ms", kAdaptiveTargetSwitchCooldownMs},
                    {"recent_target_switch_at_ms", combat.lastTargetSwitchAtMs},
                    {"nearby_hostile_attackers", nearbyHostiles},
                    {"group_retreat_queued", retreatQueued},
                {"retreat_input_frames", retreatQueued ? kAdaptiveGroupRetreatAiFrames : 0},
                    {"reason", "preserve_focus_during_group_attack"}});
                return;
            }
            const std::string previousTargetId = combat.targetVobId;
            combat.targetVobId = vobHandle(attacker);
            combat.target = attacker;
            registerAdaptiveThreatTarget(combat, player, previousTargetId, "target_switch_history");
            combat.lastTargetSwitchAtMs = observedAt;
            combat.lastTargetEvaluationAtMs = observedAt;
            ++combat.targetSwitches;
            combat.lastTargetHealth = attacker->GetAttribute(NPC_ATR_HITPOINTS);
            combat.lastDistance = attackerDistance;
            combat.lastProgressAtMs = combat.lastTargetSwitchAtMs;
            combat.deadlock.reset(combat.lastTargetSwitchAtMs, combat.targetHits,
                player->GetAttribute(NPC_ATR_HITPOINTS), combat.lastTargetHealth, attackerDistance);
            combat.targetAiSampleValid = false;
            combat.adaptiveDefenseActiveForAttackCycle = false;
            combat.approachRecoveryLevel = 0;
            combat.approachRouteWaypoints.clear();
            combat.approachRouteSuffixDistances.clear();
            combat.approachRouteIndex = 0;
            combat.approachRouteTargetVobId.clear();
            player->SetEnemy(attacker);
            player->SetFocusVob(attacker);
            appendRuntimeEvent("combat.target_switched", {
                {"combat_id", combat.combatId}, {"from_target_vob_id", previousTargetId},
                {"to_target_vob_id", combat.targetVobId},
                {"reason", "tracked_incoming_attacker"}, {"distance", attackerDistance},
                {"attacker_fight_move_id", attackerMove}, {"frame_phase", "before_engine_ai"},
                {"status", "runtime_observed"}});
        }
    }
    oCNpc* target = combat.target;
    if (!target || vob != target || currentWorld() != combat.world) return;
    const int targetFightMove = target->GetCurrentFightMove();
    const bool playerMatches = player && player == combat.player;
    const bool aiMatches = self == target->human_ai;
    const bool enemyIsPlayer = playerMatches && target->enemy == player;
    const bool hostileToPlayer = playerMatches && target->IsHostile(player) != 0;
    const bool adaptiveThreatToPlayer = playerMatches && isAdaptiveThreatToPlayer(target, player);
    const bool incomingAttackMove = targetFightMove == oCNpc::NPC_FIGHTMOVE_PREHIT ||
        targetFightMove == oCNpc::NPC_FIGHTMOVE_STORMPREHIT ||
        targetFightMove == oCNpc::NPC_FIGHTMOVE_COMBOZONE;
    if (combat.adaptive && !isIncomingAttackFightMove(targetFightMove)) {
        combat.adaptiveDefenseActiveForAttackCycle = false;
        combat.adaptiveParadeMessageLatched = false;
    }
    const bool playerAlive = playerMatches && !player->IsDead() && !player->IsUnconscious();
    const int playerFightMove = playerMatches ? player->GetCurrentFightMove() : -1;
    const bool playerDefending = playerMatches &&
        (player->isDefending != 0 || playerFightMove == oCNpc::NPC_FIGHTMOVE_PARADE);
    const int playerWeaponMode = playerMatches ? player->GetWeaponMode() : -1;
    bool meleeWeaponAvailable = playerMatches && player->GetEquippedMeleeWeapon() != nullptr;
    if (playerMatches && !meleeWeaponAvailable && npcWeaponModeIsMelee(playerWeaponMode))
        meleeWeaponAvailable = npcHeldMeleeWeapon(player) != nullptr;
    const bool weaponReady = meleeWeaponAvailable && npcWeaponModeIsMelee(playerWeaponMode);
    const float distance = playerMatches ? player->GetDistanceToVob(*target) : 0.0f;
    const int guardRange = playerMatches ? std::max(100, player->GetFightRange()) : 0;
    const int targetFightRange = playerMatches ? std::max(100, target->GetFightRange()) : 0;
    const bool inGuardRange = playerMatches && std::isfinite(distance) &&
        distance <= static_cast<float>(guardRange + 50);
    const float blockTriggerRangeLimit = static_cast<float>(guardRange) + kCombatEarlyGuardRangeMargin;
    const float adaptiveDefenseRangeLimit = static_cast<float>(std::max(guardRange, targetFightRange)) +
        kAdaptiveThreatRangeMargin;
    const bool inBlockTriggerRange = playerMatches && std::isfinite(distance) &&
        distance <= blockTriggerRangeLimit;
    const bool inAdaptiveDefenseRange = playerMatches && std::isfinite(distance) &&
        distance <= adaptiveDefenseRangeLimit;
    if (combat.blockAttemptPending && playerDefending && incomingAttackMove) {
        ++combat.blockIncomingAttackFramesWhileDefending;
        if (inGuardRange) ++combat.blockIncomingAttackFramesInGuardRange;
    }
    const bool stateChanged = !combat.targetAiSampleValid ||
        targetFightMove != combat.targetAiFightMoveLast ||
        playerFightMove != combat.playerAiFightMoveLast ||
        aiMatches != combat.targetAiSelfMatchesLast ||
        enemyIsPlayer != combat.targetEnemyIsPlayerLast ||
        hostileToPlayer != combat.targetHostileLast;
    if (stateChanged) appendRuntimeEvent("combat.target_ai_frame_observed", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"frame_phase", framePhase ? framePhase : "unknown"},
        {"target_fight_move_id", targetFightMove}, {"target_ai_matches", aiMatches},
        {"player_matches_controller", playerMatches}, {"target_enemy_is_player", enemyIsPlayer},
        {"target_hostile_to_player", hostileToPlayer}, {"target_dead", target->IsDead() != 0},
        {"incoming_attack_move", incomingAttackMove}, {"block_attempt_pending", combat.blockAttemptPending},
        {"player_alive", playerAlive}, {"player_defending", playerDefending},
        {"player_fight_move_id", playerMatches ? json(playerFightMove) : json(nullptr)},
        {"player_position", playerMatches ? vec(vobPosition(player)) : json(nullptr)},
        {"player_health", playerMatches ? json(player->GetAttribute(NPC_ATR_HITPOINTS)) : json(nullptr)},
        {"melee_weapon_available", meleeWeaponAvailable},
        {"player_weapon_mode_raw", playerWeaponMode}, {"weapon_ready", weaponReady},
        {"distance", playerMatches ? json(distance) : json(nullptr)},
        {"guard_range_limit", playerMatches ? json(guardRange + 50) : json(nullptr)},
        {"in_guard_range", inGuardRange},
        {"block_trigger_range_limit", playerMatches ? json(blockTriggerRangeLimit) : json(nullptr)},
        {"in_block_trigger_range", inBlockTriggerRange},
        {"adaptive_defense_range_limit", playerMatches ? json(adaptiveDefenseRangeLimit) : json(nullptr)},
        {"in_adaptive_defense_range", inAdaptiveDefenseRange}});
    combat.targetAiSampleValid = true;
    combat.targetAiFightMoveLast = targetFightMove;
    combat.playerAiFightMoveLast = playerFightMove;
    combat.targetAiSelfMatchesLast = aiMatches;
    combat.targetEnemyIsPlayerLast = enemyIsPlayer;
    combat.targetHostileLast = hostileToPlayer;

    const std::uint64_t now = unixTimeMs();
    // A hostile can interrupt the weapon draw before the normal adaptive decision path
    // considers defense (which requires WMODE_STAND). Retreat on this same pre-AI frame
    // while the engine continues its ordinary draw animation. This is movement only;
    // it does not alter combat state. The independent cooldown prevents repeated input.
    if (framePhase && std::strcmp(framePhase, "before_engine_ai") == 0 &&
        combat.active && combat.adaptive && combat.tacticalOptions.allowRetreat &&
        playerMatches && aiMatches && playerAlive && !target->IsDead() && !target->IsUnconscious() &&
        adaptiveThreatToPlayer && incomingAttackMove && !weaponReady &&
        (combat.lastGroupRetreatAtMs == 0 || now < combat.lastGroupRetreatAtMs ||
            now - combat.lastGroupRetreatAtMs >= kAdaptiveGroupRetreatCooldownMs)) {
        const int nearbyHostiles = countNearbyHostileAttackers(
            combat, player, kAdaptiveGroupRetreatRange);
        if (combat.inputFramesRemaining == 0) {
            combat.groupRetreatHeadingValid = calculateGroupRetreatHeading(
                combat, player, kAdaptiveGroupRetreatRange, combat.groupRetreatHeading);
            if (!combat.groupRetreatHeadingValid) {
                const zVEC3 playerPosition = vobPosition(player);
                const zVEC3 attackerPosition = vobPosition(target);
                combat.groupRetreatHeadingValid = unitHorizontalDirection(
                    zVEC3(attackerPosition.n[0] - playerPosition.n[0], 0.0f,
                          attackerPosition.n[2] - playerPosition.n[2]), combat.groupRetreatHeading);
            }
            combat.inputKey = GAME_DOWN;
            combat.secondaryInputKey = 0;
            combat.inputFramesRemaining = nearbyHostiles >= 2 ?
                kAdaptiveGroupRetreatAiFrames : kAdaptiveDrawRetreatAiFrames;
            combat.actionState = "adaptive_draw_retreat";
            combat.nextActionAtMs = now + (nearbyHostiles >= 2 ? 800 : 500);
            combat.lastGroupRetreatAtMs = now;
            combat.adaptiveDefenseActiveForAttackCycle = true;
            combat.lastDecision = "retreat";
            combat.lastDecisionReason = "attack_during_weapon_draw";
            combat.lastDecisionEventAtMs = now;
            ++combat.tacticalRetreats;
            appendRuntimeEvent("combat.draw_retreat_routed", {
                {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                {"incoming_target_vob_id", vobHandle(target)},
                {"target_fight_move_id", targetFightMove},
                {"player_fight_move_id", playerFightMove},
                {"player_weapon_mode_raw", playerWeaponMode}, {"nearby_hostile_attackers", nearbyHostiles},
                {"retreat_range", kAdaptiveGroupRetreatRange}, {"input", "GAME_DOWN"},
                {"input_frames", combat.inputFramesRemaining},
                {"group_retreat", nearbyHostiles >= 2},
                {"weapon_draw_continues", true}, {"damage_synthesized", false}});
            return;
        }
    }
    // POSTHIT can last less than one render-pump interval. On the observed Wolf
    // trace the normal controller woke ~125 ms after the AI hook and saw WAIT.
    // Submit one ordinary attack input on this target's pre-AI frame instead.
    if (dispatchRecoveryCounterAtTargetAiFrame(combat, player, target, distance, targetFightMove,
            playerFightMove, playerAlive, weaponReady, stateChanged, framePhase, now))
        return;
    // Keep the same-frame guard for legacy. Adaptive selects native EV_PARADE
    // only inside ZenGin's live parade window; otherwise it retains EV_DEFEND.
    if (combat.adaptive && playerMatches && aiMatches && playerAlive && !target->IsDead() &&
        adaptiveThreatToPlayer && incomingAttackMove && weaponReady && inAdaptiveDefenseRange) {
        oCAniCtrl_Human* animationController = player->GetAnictrl();
        const bool canParade = !animationController || animationController->CanParade(target) != 0;
        auto profile = devbridge::combat::profileFor(
            combatPlayerWeaponClass(player), combatEnemyClass(target));
        profile.preferDodge = profile.preferDodge || combat.adaptiveDodgeFallback;
        const int lowHealthThreshold = std::max(1, player->GetAttribute(NPC_ATR_HITPOINTSMAX) / 4);
        // CanParade is a live animation/window query; a false value before the
        // player's defense animation has started does not mean the incoming
        // enemy strike is intrinsically unparryable. Use the engine EV_DEFEND
        // overlay by default and reserve dodge for explicit enemy/weapon profiles.
        const bool dodgeOutsideGuardRange = devbridge::combat::shouldDodgeOutsideGuardRange(
            combat.adaptive, incomingAttackMove, canParade, inGuardRange,
            combat.tacticalOptions.allowDodge);
        const bool selectDodge = combat.tacticalOptions.allowDodge &&
            (profile.preferDodge || dodgeOutsideGuardRange);
        const bool lowHealthRetreatCoolingDown = combat.lastLowHealthRetreatAtMs != 0 &&
            now >= combat.lastLowHealthRetreatAtMs &&
            now - combat.lastLowHealthRetreatAtMs < kLowHealthRetreatCooldownMs;
        const bool groupRetreatCoolingDown = combat.lastGroupRetreatAtMs != 0 &&
            now >= combat.lastGroupRetreatAtMs &&
            now - combat.lastGroupRetreatAtMs < kAdaptiveGroupRetreatCooldownMs;
        const int closeHostileAttackers = countNearbyHostileAttackers(
            combat, player, kAdaptiveGroupRetreatRange);
        const bool multipleCloseHostiles = closeHostileAttackers >= 2;
        const bool selectRetreat = combat.tacticalOptions.allowRetreat &&
            ((multipleCloseHostiles && !groupRetreatCoolingDown) ||
             (player->GetAttribute(NPC_ATR_HITPOINTS) <= lowHealthThreshold &&
              !lowHealthRetreatCoolingDown));
        if (selectDodge || selectRetreat) {
            if (combat.blockAttemptPending) {
                cancelQueuedCombatMessage(combat, player, "adaptive_defense_routed_away_from_guard");
                restoreCombatGuardInput(combat);
                combat.blockAttemptPending = false;
                combat.blockWindowUntilMs = 0;
                combat.nextBlockMessageAtMs = 0;
                combat.nextActionAtMs = std::min(combat.nextActionAtMs, now);
                combat.blockWindowReleaseReason = "adaptive_defense_routed_away_from_guard";
            }

            // Dispatch the defensive input from the target-AI observation hook. Waiting for the
            // next controller-pump tick can miss the remaining PREHIT/COMBOZONE window. Do not
            // restart an already queued defensive input on every AI frame while that move persists.
            const bool defensiveInputAlreadyActive =
                (combat.actionState == "adaptive_dodge" ||
                    combat.actionState == "adaptive_dodge_engine_strafe" ||
                    combat.actionState == "adaptive_dodge_engine_strafe_input" ||
                    combat.actionState == "adaptive_retreat" ||
                    combat.actionState == "adaptive_group_retreat" ||
                    combat.actionState == "adaptive_draw_retreat") &&
                (combat.inputFramesRemaining > 0 || now < combat.nextActionAtMs);
            const bool attackMoveAlreadyHandled = combat.adaptiveDefenseActiveForAttackCycle;
            const bool queueDefenseNow = !defensiveInputAlreadyActive && !attackMoveAlreadyHandled;
            const bool retreat = selectRetreat;
            const char* choice = retreat ? "retreat" : "dodge";
            const char* decisionReason = retreat ? (multipleCloseHostiles ?
                "multiple_close_hostiles" : "low_health_under_threat") :
                dodgeOutsideGuardRange ? "attack_outside_guard_range" :
                "target_attack_profile_prefer_dodge";
            int queuedInputFrames = 0;
            const char* queuedAction = queueDefenseNow ? choice : attackMoveAlreadyHandled ?
                "already_defended" : combat.actionState.c_str();
            if (queueDefenseNow) {
                combat.postAttackGuardAtMs = 0;
                combat.inputKey = GAME_DOWN;
                if (retreat) {
                    combat.groupRetreatHeadingValid = multipleCloseHostiles &&
                        calculateGroupRetreatHeading(combat, player, kAdaptiveGroupRetreatRange,
                            combat.groupRetreatHeading);
                    combat.secondaryInputKey = 0;
                    combat.inputFramesRemaining = multipleCloseHostiles ?
                        kAdaptiveGroupRetreatAiFrames : 10;
                    combat.actionState = multipleCloseHostiles ? "adaptive_group_retreat" : "adaptive_retreat";
                    combat.nextActionAtMs = now + (multipleCloseHostiles ? 800 : 500);
                    if (multipleCloseHostiles) combat.lastGroupRetreatAtMs = now;
                    else combat.lastLowHealthRetreatAtMs = now;
                    ++combat.tacticalRetreats;
                } else {
                    startAdaptiveDodge(combat, player, now);
                }
                combat.adaptiveDefenseActiveForAttackCycle = true;
                queuedInputFrames = combat.inputFramesRemaining;
                combat.lastDecision = choice;
                combat.lastDecisionReason = decisionReason;
                combat.lastDecisionEventAtMs = now;
            } else if (!attackMoveAlreadyHandled) {
                // The active dodge/retreat covers the newly observed phase. Remember it so the
                // controller tick cannot issue a second defensive input after this one expires.
                combat.adaptiveDefenseActiveForAttackCycle = true;
            }
            if (stateChanged) appendRuntimeEvent("combat.adaptive_defense_routed", {
                {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                {"target_fight_move_id", targetFightMove}, {"distance", distance},
                {"adaptive_defense_range_limit", adaptiveDefenseRangeLimit},
                {"target_can_be_parried", canParade}, {"choice", choice},
                {"decision_reason", decisionReason}, {"input_queued", queueDefenseNow},
                {"close_hostile_attackers", closeHostileAttackers},
                {"group_retreat_range", kAdaptiveGroupRetreatRange},
                {"low_health_retreat_cooldown_active", lowHealthRetreatCoolingDown},
                {"input_suppressed_reason", attackMoveAlreadyHandled ? "attack_move_already_defended" :
                    defensiveInputAlreadyActive ? "defensive_input_active" : ""},
                {"queued_action", queuedAction}, {"queued_input_frames", queuedInputFrames},
                {"player_health", player->GetAttribute(NPC_ATR_HITPOINTS)}});
            return;
        }
    }
    if (combat.blockAttemptPending) {
        const bool targetStillThreatening = combat.adaptive ? adaptiveThreatToPlayer :
            (enemyIsPlayer && hostileToPlayer);
        if (!playerMatches || !aiMatches || !playerAlive || target->IsDead() ||
            !targetStillThreatening || !incomingAttackMove ||
            !weaponReady || !inBlockTriggerRange)
            return;
        oCAniCtrl_Human* animationController = player->GetAnictrl();
        const bool liveCanParade = animationController && animationController->CanParade(target) != 0;
        if (now < combat.nextBlockMessageAtMs && !liveCanParade) return;
        observeCombatBlockMessage(combat, player);
        const bool promoteDefendOverlay = devbridge::combat::shouldPromoteAdaptiveDefendToParade(
            combat.adaptive, combat.blockAttemptPending, liveCanParade,
            combat.blockQueuedMessageSubtype == oCMsgAttack::EV_DEFEND,
            combat.adaptiveParadeMessageLatched);
        if (promoteDefendOverlay) {
            // EV_DEFEND can remain queued as an animation overlay after the live
            // parade window opens. Replace it on this pre-AI frame so ZenGin can
            // process its native EV_PARADE before resolving the incoming strike.
            cancelQueuedCombatMessage(combat, player, "native_parade_window_open");
            combat.blockAttemptMessageSource = "oCMsgAttack::EV_PARADE";
            const std::string triggerPhase = combatBlockTriggerPhase(combat);
            if (!submitCombatBlockMessage(combat, player, target, oCMsgAttack::EV_PARADE,
                "oCMsgAttack::EV_PARADE", triggerPhase.c_str(), framePhase, true)) {
                finishCombatController(false, "event_manager_unavailable");
                return;
            }
            combat.nextBlockMessageAtMs = now + kCombatBlockRenewIntervalMs;
            return;
        }
        if (!combat.blockQueuedMessage && !combat.adaptiveParadeMessageLatched) {
            const auto guardMessageSubtype = liveCanParade ? oCMsgAttack::EV_PARADE :
                combatGuardMessageSubtype(combat, player, target);
            submitCombatBlockMessage(combat, player, target,
                guardMessageSubtype, combatGuardMessageSource(guardMessageSubtype),
                combat.blockAttemptTriggerPhase.c_str(), framePhase, true);
        }
        combat.nextBlockMessageAtMs = now + kCombatBlockRenewIntervalMs;
        return;
    }
    if (combat.adaptive && combat.adaptiveDefenseActiveForAttackCycle)
        return;
    const bool targetCanTriggerGuard = combat.adaptive ? adaptiveThreatToPlayer :
        (enemyIsPlayer && hostileToPlayer);
    if (!playerMatches || !aiMatches || !playerAlive || target->IsDead() ||
        !targetCanTriggerGuard || !incomingAttackMove)
        return;

    // Keep an enemy's repeated windups from trapping the controller in guard mode.
    // A fresh automatic guard becomes available after the next player attack attempt.
    if (!combat.adaptive && combat.attackAttempts <= combat.lastBlockAttackAttemptCount)
        return;

    // Deliver the selected guard message before the target's next AI frame can resolve its hit.
    if (!weaponReady || !inBlockTriggerRange)
        return;

    zCEventManager* eventManager = player->GetEM();
    if (!eventManager) return;
    ++combat.blockAttempts;
    combat.lastBlockAttackAttemptCount = combat.attackAttempts;
    combat.blockMessageSubmissionsThisAttempt = 0;
    combat.adaptiveParadeMessageLatched = false;
    combat.blockDefendOverlaySubmissionsThisAttempt = 0;
    combat.blockParryEffectsThisAttempt = 0;
    combat.blockDefendOverlayCancellationsThisAttempt = 0;
    combat.blockInputSubmissionsThisAttempt = 0;
    combat.blockAttemptPending = true;
    combat.blockAttemptDefendingObserved = false;
    combat.blockAttemptTriggerPhase = "incoming_attack_or_windup";
    const auto guardMessageSubtype = combatGuardMessageSubtype(combat, player, target);
    const char* guardMessageSource = combatGuardMessageSource(guardMessageSubtype);
    combat.blockAttemptMessageSource = guardMessageSource;
    combat.blockInputFramesObserved = 0;
    combat.blockInputStateFrames = 0;
    combat.blockDefendingFrames = 0;
    combat.blockPlayerFightMoveStart = -1;
    combat.blockPlayerFightMoveLast = -1;
    combat.blockParadeFightMoveFrames = 0;
    const std::uint64_t guardWindowMs = combat.adaptive ? kAdaptiveGuardWindowMs : kCombatGuardWindowMs;
    combat.blockWindowDurationMs = static_cast<int>(guardWindowMs);
    combat.blockWindowUntilMs = now + guardWindowMs;
    combat.blockTargetLastIncomingAttackAtMs = now;
    combat.blockWindowReleaseReason = "guard_window_elapsed";
    combat.nextBlockMessageAtMs = now + kCombatBlockRenewIntervalMs;
    combat.nextActionAtMs = std::max(combat.nextActionAtMs, combat.blockWindowUntilMs);
    combat.postAttackGuardAtMs = 0;
    if (!submitCombatBlockMessage(combat, player, target, guardMessageSubtype,
        guardMessageSource, "incoming_attack_or_windup", framePhase)) {
        combat.blockAttemptPending = false;
        combat.blockWindowUntilMs = 0;
        combat.nextBlockMessageAtMs = 0;
        combat.blockAttemptTriggerPhase.clear();
        combat.blockAttemptMessageSource.clear();
        return;
    }
    if (combat.adaptive) combat.adaptiveDefenseActiveForAttackCycle = true;
    if (combat.blockAttempts <= 64) appendRuntimeEvent("combat.block_submitted", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"attempt", combat.blockAttempts}, {"source", guardMessageSource},
        {"trigger_phase", "incoming_attack_or_windup"}, {"detection_hook", "target_ai_frame"},
        {"frame_phase", framePhase ? framePhase : "unknown"},
        {"target_fight_move_id", targetFightMove}, {"distance", distance},
        {"player_health", player->GetAttribute(NPC_ATR_HITPOINTS)},
        {"message_submitted", true}, {"input_frames", 0},
        {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
        {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
        {"input_submissions", combat.blockInputSubmissionsThisAttempt},
        {"block_trigger_range_limit", blockTriggerRangeLimit},
        {"renew_interval_ms", kCombatBlockRenewIntervalMs},
        {"observation_window_ms", kCombatGuardWindowMs}});
}

bool isPlayerCombatActionInProgress(int fightMove) {
    return fightMove == oCNpc::NPC_FIGHTMOVE_ATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_SIDEATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_FRONTATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_TRIPLEATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_WHIRLATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_MASTERATTACK ||
        fightMove == oCNpc::NPC_FIGHTMOVE_PREHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_COMBOZONE ||
        fightMove == oCNpc::NPC_FIGHTMOVE_POSTHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_TURNTOHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_STORMPREHIT ||
        fightMove == oCNpc::NPC_FIGHTMOVE_PARADE ||
        fightMove == oCNpc::NPC_FIGHTMOVE_STANDUP ||
        fightMove == oCNpc::NPC_FIGHTMOVE_ONGROUND ||
        fightMove == oCNpc::NPC_FIGHTMOVE_STUMBLE;
}

// ---- v0.4.5 adaptive tactics adapter (experimental, enabled only by tactics=adaptive) ----
// Maps oCNpc::NPC_FIGHTMOVE_* to portable categories. Runtime damage hooks observed Goblin and
// Wolf damage resolving while the attacker reports COMBOZONE, so targets map that move to Strike.
devbridge::combat::FightMoveKind combatFightMoveKind(int move, bool forTarget) {
    using Kind = devbridge::combat::FightMoveKind;
    switch (move) {
        case oCNpc::NPC_FIGHTMOVE_RUN:
        case oCNpc::NPC_FIGHTMOVE_RUNBACK:
        case oCNpc::NPC_FIGHTMOVE_JUMPBACK:
        case oCNpc::NPC_FIGHTMOVE_TURN:
        case oCNpc::NPC_FIGHTMOVE_STRAFE: return Kind::Locomotion;
        case oCNpc::NPC_FIGHTMOVE_TURNTOHIT:
        case oCNpc::NPC_FIGHTMOVE_PREHIT:
        case oCNpc::NPC_FIGHTMOVE_STORMPREHIT: return Kind::Windup;
        case oCNpc::NPC_FIGHTMOVE_ATTACK:
        case oCNpc::NPC_FIGHTMOVE_SIDEATTACK:
        case oCNpc::NPC_FIGHTMOVE_FRONTATTACK:
        case oCNpc::NPC_FIGHTMOVE_TRIPLEATTACK:
        case oCNpc::NPC_FIGHTMOVE_WHIRLATTACK:
        case oCNpc::NPC_FIGHTMOVE_MASTERATTACK: return Kind::Strike;
        case oCNpc::NPC_FIGHTMOVE_COMBOZONE: return forTarget ? Kind::Strike : Kind::ComboWindow;
        case oCNpc::NPC_FIGHTMOVE_POSTHIT: return Kind::Recovery;
        case oCNpc::NPC_FIGHTMOVE_PARADE: return Kind::Parade;
        case oCNpc::NPC_FIGHTMOVE_STUMBLE: return Kind::Stumble;
        case oCNpc::NPC_FIGHTMOVE_STANDUP:
        case oCNpc::NPC_FIGHTMOVE_ONGROUND: return Kind::Downed;
        case oCNpc::NPC_FIGHTMOVE_WAIT:
        case oCNpc::NPC_FIGHTMOVE_WAIT_LONG:
        case oCNpc::NPC_FIGHTMOVE_WAIT_EXT:
        case oCNpc::NPC_FIGHTMOVE_SKIP: return Kind::Wait;
        default: return Kind::Unknown;
    }
}

devbridge::combat::WeaponClass combatPlayerWeaponClass(oCNpc* player) {
    using Weapon = devbridge::combat::WeaponClass;
    oCItem* melee = player->GetEquippedMeleeWeapon();
    if (!melee && npcWeaponModeIsMelee(player->GetWeaponMode())) melee = npcHeldMeleeWeapon(player);
    if (melee) {
        return (melee->flags & (ITM_FLAG_2HD_SWD | ITM_FLAG_2HD_AXE)) != 0 ? Weapon::TwoHanded : Weapon::OneHanded;
    }
    if (player->GetEquippedRangedWeapon()) return Weapon::Ranged;
    return Weapon::None;
}

devbridge::combat::EnemyClass combatEnemyClass(oCNpc* target) {
    using Enemy = devbridge::combat::EnemyClass;
    if (target->IsMonster()) return Enemy::Beast;
    if (target->IsHuman()) return Enemy::Humanoid;
    return Enemy::Other;
}

unsigned short combatAdaptiveAttackKey(PendingCombatController& combat) {
    if (!combat.adaptive || combat.attackStyle == "forward") return GAME_UP;
    if (combat.attackStyle == "left") return GAME_LEFT;
    if (combat.attackStyle == "right") return GAME_RIGHT;
    combat.styleToggle ^= 1;  // alternate
    return combat.styleToggle ? GAME_LEFT : GAME_RIGHT;
}

// Switches the controller to a better live candidate. Returns true when the target changed.
bool adaptiveRetarget(PendingCombatController& combat, oCNpc* player, std::uint64_t now) {
    if (!player || !combat.world || currentWorld() != combat.world) return false;
    pruneAdaptiveThreatPool(combat, player);
    // Never inspect the cached raw combat.target pointer here: its Vob may already have
    // been removed. Resolve the generation-checked handle before reading NPC state.
    zCVob* focusVob = resolveVobHandle(combat.targetVobId, combat.world);
    oCNpc* focus = focusVob && focusVob != player && classIsOrDerives(focusVob, oCNpc::classDef) ?
        static_cast<oCNpc*>(focusVob) : nullptr;
    const bool focusNeedsImmediateRetarget = !focus || focus->IsDead() || focus->IsUnconscious();
    if (devbridge::combat::shouldKeepAdaptiveGuard(
            combat.blockAttemptPending, focusNeedsImmediateRetarget)) {
        return false;
    }
    if (combat.blockAttemptPending) {
        // Keep the focus locked while its guard is still valid. If that focus has
        // disappeared or been neutralized, release the stale guard before picking
        // another opponent so an old EV_DEFEND/EV_PARADE cannot pin the controller.
        const std::string staleTargetId = combat.targetVobId;
        cancelQueuedCombatMessage(combat, player, "guard_target_unavailable");
        restoreCombatGuardInput(combat);
        appendRuntimeEvent("combat.block_unconfirmed", { {"combat_id", combat.combatId},
            {"target_vob_id", staleTargetId}, {"reason", "guard_target_unavailable"},
            {"block_message_source", combat.blockAttemptMessageSource},
            {"trigger_phase", combatBlockTriggerPhase(combat)},
            {"player_health", player->GetAttribute(NPC_ATR_HITPOINTS)},
            {"target_fight_move_id", nullptr},
            {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
            {"parry_effects", combat.blockParryEffectsThisAttempt},
            {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
            {"defend_overlay_cancellations", combat.blockDefendOverlayCancellationsThisAttempt},
            {"input_submissions", combat.blockInputSubmissionsThisAttempt},
            {"input_released", !combat.blockInputStateSaved}});
        combat.blockAttemptPending = false;
        combat.blockAttemptDefendingObserved = false;
        combat.blockWindowUntilMs = 0;
        combat.nextBlockMessageAtMs = 0;
        combat.blockTargetLastIncomingAttackAtMs = 0;
        combat.blockWindowDurationMs = 0;
        combat.blockWindowReleaseReason = "guard_target_unavailable";
        combat.blockAttemptTriggerPhase.clear();
        combat.blockAttemptMessageSource.clear();
        combat.postAttackGuardAtMs = 0;
        combat.adaptiveDefenseActiveForAttackCycle = false;
        combat.adaptiveDodgeFallback = false;
        combat.nextActionAtMs = std::min(combat.nextActionAtMs, now);
        if (combat.actionState == "block_attempt") {
            combat.inputKey = 0;
            combat.secondaryInputKey = 0;
            combat.inputFramesRemaining = 0;
        }
        appendRuntimeEvent("combat.block_abandoned", { {"combat_id", combat.combatId},
            {"target_vob_id", staleTargetId}, {"reason", "guard_target_unavailable"},
            {"input_released", !combat.blockInputStateSaved}});
    }
    if (combat.extraTargetVobIds.empty()) return false;
    if (!focusNeedsImmediateRetarget && combat.lastTargetEvaluationAtMs != 0 &&
        now >= combat.lastTargetEvaluationAtMs &&
        now - combat.lastTargetEvaluationAtMs < kAdaptiveTargetEvaluationIntervalMs)
        return false;
    combat.lastTargetEvaluationAtMs = now;
    std::vector<std::string> ids;
    ids.push_back(combat.targetVobId);
    ids.insert(ids.end(), combat.extraTargetVobIds.begin(), combat.extraTargetVobIds.end());
    std::vector<devbridge::combat::TargetCandidate> candidates;
    std::vector<oCNpc*> npcs;
    int currentIndex = -1;
    for (const std::string& id : ids) {
        zCVob* vob = resolveVobHandle(id, combat.world);
        if (!vob || !classIsOrDerives(vob, oCNpc::classDef) || vob == player) continue;
        oCNpc* npc = static_cast<oCNpc*>(vob);
        devbridge::combat::TargetCandidate candidate;
        candidate.id = id;
        candidate.distance = player->GetDistanceToVob(*npc);
        candidate.health = npc->GetAttribute(NPC_ATR_HITPOINTS);
        candidate.alive = !npc->IsDead() && !npc->IsUnconscious();
        candidate.targetsPlayer = npc->enemy == player;
        candidate.hostileToPlayer = npc->IsHostile(player) != 0;
        candidate.move = combatFightMoveKind(npc->GetCurrentFightMove(), true);
        if (id != combat.targetVobId && (!candidate.alive ||
            !devbridge::combat::isAdaptiveThreatToPlayer(candidate.hostileToPlayer, candidate.targetsPlayer)))
            continue;
        if (id == combat.targetVobId) currentIndex = static_cast<int>(candidates.size());
        candidates.push_back(candidate);
        npcs.push_back(npc);
    }
    const devbridge::combat::TargetSelection selection =
        devbridge::combat::selectTarget(candidates, currentIndex, now, combat.lastTargetSwitchAtMs);
    if (selection.index < 0 || !selection.switched) return false;
    oCNpc* next = npcs[static_cast<std::size_t>(selection.index)];
    const std::string previousTargetId = combat.targetVobId;
    appendRuntimeEvent("combat.target_switched", {{"combat_id", combat.combatId},
        {"from_target_vob_id", previousTargetId},
        {"to_target_vob_id", candidates[static_cast<std::size_t>(selection.index)].id},
        {"reason", std::string(selection.reason)}, {"candidates", candidates.size()},
        {"status", "experimental_unverified"}});
    // Keep the former focus in the live threat pool. Otherwise a once-selected
    // attacker disappears as soon as the controller changes focus, so its next
    // wind-up is invisible to the group-defense observer.
    combat.targetVobId = candidates[static_cast<std::size_t>(selection.index)].id;
    combat.target = next;
    registerAdaptiveThreatTarget(combat, player, previousTargetId, "target_switch_history");
    combat.lastTargetSwitchAtMs = now;
    ++combat.targetSwitches;
    combat.lastTargetHealth = next->GetAttribute(NPC_ATR_HITPOINTS);
    combat.lastDistance = player->GetDistanceToVob(*next);
    combat.lastProgressAtMs = now;
    combat.deadlock.reset(now, combat.targetHits, player->GetAttribute(NPC_ATR_HITPOINTS),
                          combat.lastTargetHealth, combat.lastDistance);
    combat.targetAiSampleValid = false;
    combat.adaptiveDefenseActiveForAttackCycle = false;
    combat.adaptiveDodgeFallback = false;
    combat.approachRecoveryLevel = 0;
    combat.approachRouteWaypoints.clear();
    combat.approachRouteSuffixDistances.clear();
    combat.approachRouteIndex = 0;
    combat.approachRouteTargetVobId.clear();
    combat.approachRouteLastDistance = std::numeric_limits<float>::infinity();
    combat.approachRouteBestRemainingDistance = std::numeric_limits<float>::infinity();
    combat.approachRouteProgressBaselineDistance = std::numeric_limits<float>::infinity();
    planAdaptiveApproachRoute(combat, player, next, now);
    player->SetEnemy(next);
    player->SetFocusVob(next);
    return true;
}

void submitAdaptiveAttack(PendingCombatController& combat, oCNpc* player, oCNpc* target, const char* label,
                          int delayMs, float distance, int playerHealth, int targetHealth, std::uint64_t now) {
    combat.inputKey = GAME_ACTION;
    combat.secondaryInputKey = combatAdaptiveAttackKey(combat);
    combat.inputFramesRemaining = 1;
    combat.actionState = label;
    ++combat.attackAttempts;
    appendRuntimeEvent("combat.attack_submitted", {{"combat_id", combat.combatId},
        {"target_vob_id", combat.targetVobId}, {"attempt", combat.attackAttempts},
        {"source", "GAME_ACTION+direction"}, {"tactical_action", label}, {"attack_style", combat.attackStyle},
        {"player_fight_move_id", player->GetCurrentFightMove()},
        {"target_fight_move_id", target->GetCurrentFightMove()}, {"distance", distance},
        {"player_health", playerHealth}, {"target_health", targetHealth},
        {"weapon_mode", player->GetWeaponMode()}, {"input_frames", 1}});
    combat.nextActionAtMs = now + static_cast<std::uint64_t>(combat.attackAttempts >= combat.maxAttackAttempts ?
        kCombatGuardWindowMs : static_cast<std::uint64_t>(delayMs));
    combat.postAttackGuardAtMs = now + 300;
}

bool dispatchRecoveryCounterAtTargetAiFrame(PendingCombatController& combat, oCNpc* player, oCNpc* target,
                                             float distance, int targetFightMove, int playerFightMove,
                                             bool playerAlive, bool weaponReady, bool stateChanged,
                                             const char* framePhase, std::uint64_t now) {
    if (!framePhase || std::strcmp(framePhase, "before_engine_ai") != 0) return false;

    const int fightRange = player ? std::max(0, player->GetFightRange()) : 0;
    if (!combat.active || !combat.adaptive || !player || !target || !playerAlive ||
        target->IsDead() || target->IsUnconscious() || !isAdaptiveThreatToPlayer(target, player))
        return false;

    namespace dc = devbridge::combat;
    dc::TacticalInput tactical;
    tactical.nowMs = now;
    tactical.distance = distance;
    tactical.fightRange = fightRange;
    tactical.weaponReady = weaponReady;
    tactical.playerMove = combatFightMoveKind(playerFightMove, false);
    tactical.targetMove = combatFightMoveKind(targetFightMove, true);
    tactical.playerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    tactical.guardActive = combat.blockAttemptPending || combat.adaptiveDefenseActiveForAttackCycle;
    tactical.options = combat.tacticalOptions;
    tactical.profile = dc::profileFor(combatPlayerWeaponClass(player), combatEnemyClass(target));
    const dc::Decision decision = dc::decide(tactical);
    const bool runtimeBlocked = combat.inputFramesRemaining > 0 ||
        (combat.lastRecoveryCounterAtMs != 0 && now >= combat.lastRecoveryCounterAtMs &&
         now - combat.lastRecoveryCounterAtMs < 900) ||
        combat.attackAttempts >= combat.maxAttackAttempts;
    if (decision.action != dc::Action::Counterattack || runtimeBlocked) {
        const char* rejected = decision.action != dc::Action::Counterattack ?
            decision.reason.data() : combat.inputFramesRemaining > 0 ? "controller_input_pending" :
            combat.lastRecoveryCounterAtMs != 0 && now >= combat.lastRecoveryCounterAtMs &&
                now - combat.lastRecoveryCounterAtMs < 900 ? "counter_cooldown" : "attack_budget_exhausted";
        if (stateChanged) appendRuntimeEvent("combat.counter_window_rejected", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"frame_phase", framePhase}, {"target_fight_move_id", targetFightMove},
            {"player_fight_move_id", playerFightMove}, {"distance", distance},
            {"fight_range", fightRange}, {"counter_envelope", static_cast<float>(fightRange) + 200.0f},
            {"attack_attempts", combat.attackAttempts},
            {"input_frames_remaining", combat.inputFramesRemaining},
            {"next_action_in_ms", now < combat.nextActionAtMs ? combat.nextActionAtMs - now : 0},
            {"reason", rejected ? rejected : "counter_not_selected"}});
        return false;
    }

    const int playerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    const int targetHealth = target->GetAttribute(NPC_ATR_HITPOINTS);
    combat.comboStep = 1;
    combat.lastRecoveryCounterAtMs = now;
    ++combat.tacticalCounters;
    submitAdaptiveAttack(combat, player, target, "counterattack", 750,
                         distance, playerHealth, targetHealth, now);
    appendRuntimeEvent("combat.counter_window_attack_routed", {
        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
        {"target_fight_move_id", targetFightMove}, {"player_fight_move_id", playerFightMove},
        {"frame_phase", framePhase}, {"distance", distance}, {"fight_range", fightRange},
        {"counter_envelope", static_cast<float>(fightRange) + 200.0f}, {"attack_attempt", combat.attackAttempts},
        {"ordinary_engine_input", true}, {"damage_synthesized", false}});
    return true;
}

// Applies the portable tactical decision. Approach/block/wait retain the existing controller
// path; movement and chain actions are handled here, and adaptive attacks are submitted directly
// so they cannot fall through to the legacy opening-guard wait.
bool runAdaptiveCombatTick(PendingCombatController& combat, oCNpc* player, oCNpc* target, float distance,
                           int fightRange, int playerHealth, int targetHealth, std::uint64_t now) {
    namespace dc = devbridge::combat;
    dc::TacticalInput input;
    input.nowMs = now;
    input.distance = distance;
    input.fightRange = fightRange;
    const int targetFightMove = target->GetCurrentFightMove();
    if (!isIncomingAttackFightMove(targetFightMove)) {
        combat.adaptiveDefenseActiveForAttackCycle = false;
        combat.adaptiveParadeMessageLatched = false;
    }
    const int targetFightRange = std::max(100, target->GetFightRange());
    input.threatRange = static_cast<float>(std::max(fightRange, targetFightRange) +
        static_cast<int>(kAdaptiveThreatRangeMargin));
    input.weaponReady = npcWeaponModeIsMelee(player->GetWeaponMode());
    input.playerMove = combatFightMoveKind(player->GetCurrentFightMove(), false);
    input.targetMove = combatFightMoveKind(targetFightMove, true);
    if (oCAniCtrl_Human* animationController = player->GetAnictrl())
        input.targetCanBeParried = animationController->CanParade(target) != 0;
    input.playerHealth = playerHealth;
    input.guardActive = combat.blockAttemptPending || combat.adaptiveDefenseActiveForAttackCycle;
    input.comboStep = combat.comboStep;
    input.deadlockLevel = combat.lastDeadlockLevel;
    input.strafeSide = combat.strafeSide;
    input.profile = dc::profileFor(combatPlayerWeaponClass(player), combatEnemyClass(target));
    input.profile.preferDodge = input.profile.preferDodge || combat.adaptiveDodgeFallback;
    input.profile.lowHealthThreshold = std::max(1, player->GetAttribute(NPC_ATR_HITPOINTSMAX) / 4);
    const bool lowHealthRetreatCoolingDown = combat.lastLowHealthRetreatAtMs != 0 &&
        now >= combat.lastLowHealthRetreatAtMs &&
        now - combat.lastLowHealthRetreatAtMs < kLowHealthRetreatCooldownMs;
    if (lowHealthRetreatCoolingDown) input.profile.lowHealthThreshold = 0;
    input.options = combat.tacticalOptions;
    dc::Decision decision = dc::decide(input);
    if ((decision.action == dc::Action::Dodge || decision.action == dc::Action::Retreat) &&
        combat.adaptiveDefenseActiveForAttackCycle)
        decision = {dc::Action::Wait, "target_attack_move_already_defended"};
    const std::string action(dc::toString(decision.action));
    const std::string reason(decision.reason);
    if (action != combat.lastDecision || reason != combat.lastDecisionReason) {
        combat.lastDecision = action;
        combat.lastDecisionReason = reason;
        if (now - combat.lastDecisionEventAtMs >= 100) {
            combat.lastDecisionEventAtMs = now;
            appendRuntimeEvent("combat.tactical_decision", {{"combat_id", combat.combatId},
                {"action", action}, {"reason", reason}, {"distance", distance},
                {"player_fight_range", fightRange}, {"target_fight_range", targetFightRange},
                {"threat_range", input.threatRange},
                {"player_move", std::string(dc::toString(input.playerMove))},
                {"target_move", std::string(dc::toString(input.targetMove))},
                {"target_can_be_parried", input.targetCanBeParried},
                {"low_health_retreat_cooldown_active", lowHealthRetreatCoolingDown},
                {"deadlock_level", combat.lastDeadlockLevel}, {"status", "experimental_unverified"}});
        }
    }
    switch (decision.action) {
        case dc::Action::Approach:
            if (combat.approachRouteTargetVobId == combat.targetVobId) {
                const zVEC3 playerPosition = vobPosition(player);
                while (combat.approachRouteIndex < combat.approachRouteWaypoints.size()) {
                    zCWaypoint* waypoint = combat.approachRouteWaypoints[combat.approachRouteIndex];
                    const float waypointTolerance = adaptiveRouteWaypointTolerance(combat);
                    if (!waypoint || distanceBetween(playerPosition, waypoint->GetPositionWorld()) >
                        waypointTolerance) break;
                    ++combat.approachRouteIndex;
                    combat.approachRouteLastDistance = std::numeric_limits<float>::infinity();
                    combat.approachRouteWaypointLastProgressAtMs = now;
                    combat.approachRouteLastPlayerProgressAtMs = now;
                    combat.lastProgressAtMs = now;
                }
                if (combat.approachRouteIndex < combat.approachRouteWaypoints.size()) {
                    zCWaypoint* waypoint = combat.approachRouteWaypoints[combat.approachRouteIndex];
                    const float waypointDistance = waypoint ?
                        distanceBetween(playerPosition, waypoint->GetPositionWorld()) :
                        std::numeric_limits<float>::infinity();
                    const float playerRouteRemainingDistance =
                        adaptivePlayerRouteRemainingDistance(combat, playerPosition);
                    const float totalRemainingDistance = adaptiveRouteRemainingDistance(
                        combat, playerPosition, vobPosition(target));
                    if (std::isfinite(totalRemainingDistance) &&
                        totalRemainingDistance + 20.0f < combat.approachRouteBestRemainingDistance)
                        combat.approachRouteBestRemainingDistance = totalRemainingDistance;
                    if (std::isfinite(playerRouteRemainingDistance) &&
                        (!std::isfinite(combat.approachRouteProgressBaselineDistance) ||
                         playerRouteRemainingDistance + 20.0f < combat.approachRouteProgressBaselineDistance)) {
                        combat.approachRouteProgressBaselineDistance = playerRouteRemainingDistance;
                        combat.approachRouteWaypointLastProgressAtMs = now;
                        combat.approachRouteLastPlayerProgressAtMs = now;
                        combat.lastProgressAtMs = now;
                        // Only the player's route distance resets the movement watchdog.
                        // Target distance is tracked separately because a moving NPC can
                        // make that value improve or worsen without player movement.
                        combat.approachRouteTargetDivergingSinceMs = 0;
                    }
                    if (std::isfinite(waypointDistance)) {
                        if (combat.approachRouteWaypointLastProgressAtMs == 0)
                            combat.approachRouteWaypointLastProgressAtMs = now;
                        if (combat.approachRouteLastDistance == std::numeric_limits<float>::infinity()) {
                            combat.approachRouteLastDistance = waypointDistance;
                            combat.approachRouteWaypointLastProgressAtMs = now;
                        } else if (waypointDistance + 10.0f < combat.approachRouteLastDistance) {
                            combat.approachRouteLastDistance = waypointDistance;
                            combat.approachRouteWaypointLastProgressAtMs = now;
                            combat.approachRouteLastPlayerProgressAtMs = now;
                            combat.lastProgressAtMs = now;
                        } else if (now >= combat.approachRouteWaypointLastProgressAtMs &&
                            now - combat.approachRouteWaypointLastProgressAtMs >=
                                kAdaptiveRouteWaypointStallMs) {
                            const std::string waypointName = waypoint ?
                                transcode(waypoint->name.ToChar(), 1250, CP_UTF8) : std::string{};
                            if (combat.approachRouteStallSkips == 0 &&
                                combat.approachRouteIndex + 1 < combat.approachRouteWaypoints.size()) {
                                appendRuntimeEvent("combat.waynet_waypoint_skipped", {
                                    {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                    {"waypoint", waypointName}, {"waypoint_index", combat.approachRouteIndex},
                                    {"distance_to_waypoint", waypointDistance},
                                    {"waypoint_tolerance", adaptiveRouteWaypointTolerance(combat)},
                                    {"reason", "waypoint_stalled"}, {"skips_for_route", 1},
                                    {"counts_as_movement_progress", false}});
                                ++combat.approachRouteIndex;
                                ++combat.approachRouteStallSkips;
                                combat.approachRouteLastDistance =
                                    std::numeric_limits<float>::infinity();
                                // Skipping a blocked node is a recovery action, not movement.
                                // Rebase telemetry after the route index change so its shorter
                                // suffix cannot be mistaken for player progress on the next tick.
                                const float rebasedPlayerRouteDistance =
                                    adaptivePlayerRouteRemainingDistance(combat, playerPosition);
                                if (std::isfinite(rebasedPlayerRouteDistance))
                                    combat.approachRouteProgressBaselineDistance = rebasedPlayerRouteDistance;
                                combat.approachRouteWaypointLastProgressAtMs = now;
                                return true;
                            }
                            const float targetDistance = distanceBetween(playerPosition, vobPosition(target));
                            const float targetVerticalGap =
                                std::abs(playerPosition.n[1] - vobPosition(target).n[1]);
                            if (combat.approachRouteReplans == 0 && targetDistance > 500.0f) {
                                const std::string stalledRouteWaypoint = waypointName;
                                const std::size_t stalledRouteIndex = combat.approachRouteIndex;
                                appendRuntimeEvent("combat.waynet_approach_replan_requested", {
                                    {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                    {"reason", "waypoint_stalled_after_skip"},
                                    {"waypoint", stalledRouteWaypoint}, {"route_index", stalledRouteIndex},
                                    {"distance_to_waypoint", waypointDistance},
                                    {"distance_to_target", targetDistance}, {"replan_limit", 1}});
                                planAdaptiveApproachRoute(combat, player, target, now, true, true);
                                if (combat.approachRouteTargetVobId == combat.targetVobId &&
                                    combat.approachRouteIndex < combat.approachRouteWaypoints.size()) {
                                    combat.lastProgressAtMs = now;
                                    const zCWaypoint* newFirstWaypoint =
                                        combat.approachRouteWaypoints[combat.approachRouteIndex];
                                    appendRuntimeEvent("combat.waynet_approach_replan_result", {
                                        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                        {"reason", "waypoint_stalled_after_skip"}, {"replanned", true},
                                        {"previous_waypoint", stalledRouteWaypoint},
                                        {"previous_route_index", stalledRouteIndex},
                                        {"route_waypoints", combat.approachRouteWaypoints.size()},
                                        {"new_first_waypoint", newFirstWaypoint ? transcode(
                                            newFirstWaypoint->name.ToChar(), 1250, CP_UTF8) : std::string{}}});
                                    return true;
                                }
                                appendRuntimeEvent("combat.waynet_approach_replan_result", {
                                    {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                    {"reason", "waypoint_stalled_after_skip"}, {"replanned", false},
                                    {"previous_waypoint", stalledRouteWaypoint},
                                    {"previous_route_index", stalledRouteIndex},
                                    {"fallback", "direct_approach"}});
                            }
                            appendRuntimeEvent("combat.waynet_approach_abandoned", {
                                {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                {"waypoint", waypointName}, {"waypoint_index", combat.approachRouteIndex},
                                {"distance_to_waypoint", waypointDistance},
                                {"reason", "route_stalled_after_bounded_recovery"}});
                            combat.approachRouteWaypoints.clear();
                            combat.approachRouteSuffixDistances.clear();
                            combat.approachRouteIndex = 0;
                            combat.approachRouteTargetVobId.clear();
                        }
                    }
                    if (combat.approachRouteTargetVobId != combat.targetVobId) {
                        // The bounded route recovery was exhausted; fall through to the
                        // existing normal/diagonal approach and its no-progress deadline.
                    } else {
                    zVEC3 heading;
                    if (waypoint && unitHorizontalDirection(
                        zVEC3(waypoint->GetPositionWorld().n[0] - playerPosition.n[0], 0.0f,
                              waypoint->GetPositionWorld().n[2] - playerPosition.n[2]), heading)) {
                        player->SetHeadingAtWorld(heading);
                        combat.inputKey = GAME_UP;
                        combat.secondaryInputKey = 0;
                        combat.inputFramesRemaining = 8;
                        combat.actionState = "adaptive_waynet_approach";
                        combat.nextActionAtMs = now + 150;
                        if (combat.approachRouteLastEventAtMs == 0 ||
                            now - combat.approachRouteLastEventAtMs >= 500) {
                            combat.approachRouteLastEventAtMs = now;
                            appendRuntimeEvent("combat.waynet_approach_step", {
                                {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                                {"waypoint", transcode(waypoint->name.ToChar(), 1250, CP_UTF8)},
                                {"waypoint_index", combat.approachRouteIndex},
                                {"waypoint_count", combat.approachRouteWaypoints.size()},
                                {"distance_to_waypoint", distanceBetween(playerPosition, waypoint->GetPositionWorld())},
                                {"distance_to_target", distance},
                                {"estimated_remaining_route_distance", totalRemainingDistance},
                                {"estimated_player_route_distance", playerRouteRemainingDistance},
                                {"best_remaining_route_distance", combat.approachRouteBestRemainingDistance},
                                {"player_route_progress_baseline", combat.approachRouteProgressBaselineDistance},
                                {"waypoint_tolerance", adaptiveRouteWaypointTolerance(combat)},
                                {"movement", "normal_forward_input"}});
                        }
                        return true;
                    }
                    }
                }
            }
            // A straight approach can stall against a wall or a bad angle after a target
            // switch. Use one bounded forward+side input at each deadlock escalation, then
            // let the normal distance/progress detector decide whether it helped.
            if (combat.lastDeadlockLevel > 0 && combat.tacticalOptions.allowStrafe &&
                combat.approachRecoveryLevel < combat.lastDeadlockLevel) {
                combat.approachRecoveryLevel = combat.lastDeadlockLevel;
                combat.inputKey = GAME_UP;
                combat.secondaryInputKey = combat.strafeSide < 0 ? GAME_STRAFELEFT : GAME_STRAFERIGHT;
                combat.inputFramesRemaining = 12;
                combat.actionState = "adaptive_diagonal_approach";
                combat.nextActionAtMs = now + 450;
                ++combat.tacticalStrafes;
                appendRuntimeEvent("combat.diagonal_approach_dispatched", {
                    {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                    {"deadlock_level", combat.lastDeadlockLevel}, {"distance", distance},
                    {"side", combat.strafeSide < 0 ? "left" : "right"}, {"input_frames", 12},
                    {"movement", "forward_plus_strafe"}, {"status", "experimental_unverified"}});
                combat.strafeSide = -combat.strafeSide;
                return true;
            }
            combat.inputKey = GAME_UP;
            combat.secondaryInputKey = 0;
            combat.inputFramesRemaining = 8;
            combat.actionState = "adaptive_approaching";
            combat.nextActionAtMs = now + 150;
            return true;
        case dc::Action::ComboAttack:
            ++combat.comboStep;
            ++combat.tacticalCombos;
            submitAdaptiveAttack(combat, player, target, "combo_attack", 250, distance, playerHealth, targetHealth, now);
            return true;
        case dc::Action::Counterattack:
            ++combat.tacticalCounters;
            combat.comboStep = 1;
            combat.lastEffectiveBlockAtMs = 0;
            submitAdaptiveAttack(combat, player, target, "counterattack", input.profile.attackDelayMs, distance,
                                 playerHealth, targetHealth, now);
            return true;
        case dc::Action::Dodge:
            startAdaptiveDodge(combat, player, now);
            combat.adaptiveDefenseActiveForAttackCycle = true;
            return true;
        case dc::Action::Retreat:
            combat.inputKey = GAME_DOWN;
            combat.secondaryInputKey = 0;
            combat.inputFramesRemaining = 10;
            combat.actionState = "adaptive_retreat";
            combat.nextActionAtMs = now + 500;
            if (reason == "low_health_under_threat") combat.lastLowHealthRetreatAtMs = now;
            combat.adaptiveDefenseActiveForAttackCycle = true;
            ++combat.tacticalRetreats;
            return true;
        case dc::Action::Wait:
            if (reason == "target_attack_move_already_defended") {
                combat.actionState = "waiting_for_target_recovery";
                combat.nextActionAtMs = now + 50;
                return true;
            }
            if (reason == "waiting_for_player_recovery")
                combat.actionState = "waiting_for_player_recovery";
            else if (reason == "waiting_for_target_recovery" || reason == "block_disabled_waiting")
                combat.actionState = "waiting_for_target_recovery";
            else if (reason == "weapon_not_ready")
                combat.actionState = "waiting_for_weapon_ready";
            else
                combat.actionState = "adaptive_waiting";
            // Adaptive owns its Wait decisions. Falling through to the legacy branch could start
            // the 8-second opening windup wait before checking whether the player was recovering.
            combat.nextActionAtMs = now + 50;
            return true;
        case dc::Action::StrafeLeft:
        case dc::Action::StrafeRight:
            combat.inputKey = decision.action == dc::Action::StrafeLeft ? GAME_STRAFELEFT : GAME_STRAFERIGHT;
            combat.secondaryInputKey = 0;
            combat.inputFramesRemaining = 10;
            combat.actionState = "adaptive_strafe";
            combat.nextActionAtMs = now + 400;
            ++combat.tacticalStrafes;
            if (combat.tacticalStrafes % 4 == 0) combat.strafeSide = -combat.strafeSide;
            return true;
        case dc::Action::Attack:
            // Handle adaptive attack decisions here so they do not fall through into the legacy
            // opening-guard wait. That wait caused adaptive to signal "attack" then idle 8 seconds.
            submitAdaptiveAttack(combat, player, target, "attack", input.profile.attackDelayMs,
                                 distance, playerHealth, targetHealth, now);
            return true;
        default:
            return false;
    }
}

void processPendingCombatController() {
    RuntimePerfScope timing(RuntimePerfMetric::CombatController, pendingCombatController.active);
    if (!pendingCombatController.active) return;
    PendingCombatController& combat = pendingCombatController;
    const std::uint64_t now = unixTimeMs();
    if (currentWorld() != combat.world) { finishCombatController(false, "world_changed"); return; }
    oCNpc* player = oCNpc::player;
    if (!player || player != combat.player) { finishCombatController(false, "player_changed"); return; }
    if (player->IsDead()) { finishCombatController(false, "player_dead"); return; }
    if (player->IsUnconscious()) { finishCombatController(false, "player_unconscious"); return; }
    if (ogame && (ogame->IsOnPause() || ogame->pause_screen || ogame->inLoadSaveGame || ogame->inLevelChange ||
        ogame->array_view_visible[oCGame::GAME_VIEW_CINEMA])) { finishCombatController(false, "game_state_blocked"); return; }
    if (activeMenu() || conversationViewVisible() || dialogueIsActive(activeInformationManager()) || player->IsInGlobalCutscene()) {
        finishCombatController(false, "game_state_blocked"); return;
    }
    if (combat.autonomous) { processAutonomousCombat(combat, player, now); return; }
    zCVob* targetVob = resolveVobHandle(combat.targetVobId, combat.world);
    const bool targetHandleValid = targetVob && targetVob != player &&
        classIsOrDerives(targetVob, oCNpc::classDef);
    if (targetHandleValid && combat.adaptive && !combat.continueAfterTargetNeutralized) {
        // Check the selected duel target before adaptiveRetarget() can replace it
        // with an incidental nearby threat. Explicit target_vob_ids opt into
        // group continuation; automatically observed threats alone do not.
        auto* currentTarget = static_cast<oCNpc*>(targetVob);
        if (currentTarget->IsDead() ||
            (combat.stopCondition == "target_neutralized" && currentTarget->IsUnconscious())) {
            finishCombatController(true, currentTarget->IsDead() ? "target_dead" : "target_unconscious");
            return;
        }
    }
    if (!targetHandleValid && combat.adaptive && adaptiveRetarget(combat, player, now)) return;
    if (!targetHandleValid) { finishCombatController(false, "target_lost"); return; }
    oCNpc* target = static_cast<oCNpc*>(targetVob);
    combat.target = target;
    if (combat.adaptive && adaptiveRetarget(combat, player, now)) return;
    const int playerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    const int targetHealth = target->GetAttribute(NPC_ATR_HITPOINTS);
    const std::string playerId = vobHandle(player);
    // Hit counting and progress rules live in the portable core (src/combat/CombatControllerCore).
    std::vector<devbridge::combat::DamageRecord> damageRecords;
    const auto firstUnprocessedDamage = std::upper_bound(combatDamageIndex.begin(), combatDamageIndex.end(),
        combat.lastDamageEventId, [](std::uint64_t eventId, const devbridge::combat::DamageRecord& record) {
            return eventId < record.eventId;
        });
    damageRecords.reserve(static_cast<size_t>(std::distance(firstUnprocessedDamage, combatDamageIndex.end())));
    for (auto damage = firstUnprocessedDamage; damage != combatDamageIndex.end(); ++damage)
        damageRecords.push_back(*damage);
    devbridge::combat::HitScan hitScan;
    if (combat.adaptive && !combat.trackedCombatTargetVobIds.empty()) {
        std::unordered_set<std::string> trackedTargets;
        trackedTargets.reserve(combat.trackedCombatTargetVobIds.size() + 1);
        trackedTargets.insert(combat.trackedCombatTargetVobIds.begin(),
                              combat.trackedCombatTargetVobIds.end());
        trackedTargets.insert(combat.targetVobId);
        for (const auto& record : damageRecords) {
            if (record.eventId <= combat.lastDamageEventId || !record.attackerVobId ||
                *record.attackerVobId != playerId || record.actualHpLoss <= 0)
                continue;
            if (trackedTargets.count(record.victimVobId)) ++hitScan.newHits;
        }
        hitScan.lastEventId = nextCombatDamageEventId > 0 ? nextCombatDamageEventId - 1 : 0;
    } else {
        hitScan = devbridge::combat::scanPlayerHits(
            damageRecords.data(), damageRecords.size(), combat.lastDamageEventId, nextCombatDamageEventId,
            combat.targetVobId, playerId);
    }
    if (hitScan.newHits > 0) {
        combat.targetHits += hitScan.newHits;
        combat.lastProgressAtMs = now;
    }
    combat.lastDamageEventId = hitScan.lastEventId;
    const float distance = player->GetDistanceToVob(*target);
    const bool followingWayNetRoute = combat.adaptive &&
        combat.approachRouteTargetVobId == combat.targetVobId &&
        combat.approachRouteIndex < combat.approachRouteWaypoints.size();
    if (devbridge::combat::registerDistanceProgress(combat.lastDistance, distance) && !followingWayNetRoute)
        combat.lastProgressAtMs = now;
    if (devbridge::combat::isTargetHealthProgress(combat.lastTargetHealth, targetHealth)) combat.lastProgressAtMs = now;
    if (combat.adaptive && combat.approachRouteTargetVobId == combat.targetVobId &&
        combat.approachRouteIndex < combat.approachRouteWaypoints.size()) {
        const float playerRouteRemainingDistance = adaptivePlayerRouteRemainingDistance(
            combat, vobPosition(player));
        const float totalRouteRemainingDistance = adaptiveRouteRemainingDistance(
            combat, vobPosition(player), vobPosition(target));
        bool routeProgressedThisTick = false;
        if (std::isfinite(totalRouteRemainingDistance) &&
            totalRouteRemainingDistance + 20.0f < combat.approachRouteBestRemainingDistance)
            combat.approachRouteBestRemainingDistance = totalRouteRemainingDistance;
        if (std::isfinite(playerRouteRemainingDistance) &&
            (!std::isfinite(combat.approachRouteProgressBaselineDistance) ||
             playerRouteRemainingDistance + 20.0f < combat.approachRouteProgressBaselineDistance)) {
            combat.approachRouteProgressBaselineDistance = playerRouteRemainingDistance;
            combat.lastProgressAtMs = now;
            combat.approachRouteWaypointLastProgressAtMs = now;
            combat.approachRouteLastPlayerProgressAtMs = now;
            combat.approachRouteTargetDivergingSinceMs = 0;
            routeProgressedThisTick = true;
        }
        if (std::isfinite(distance)) {
            if (!std::isfinite(combat.approachRouteBestTargetDistance)) {
                combat.approachRouteBestTargetDistance = distance;
            } else if (distance + 40.0f < combat.approachRouteBestTargetDistance) {
                combat.approachRouteBestTargetDistance = distance;
                combat.approachRouteTargetDivergingSinceMs = 0;
            } else if (distance >= combat.approachRouteBestTargetDistance +
                                      kAdaptiveRouteTargetDivergenceDistance) {
                if (combat.approachRouteTargetDivergingSinceMs == 0)
                    combat.approachRouteTargetDivergingSinceMs = now;
                const bool routeRecentlyProgressed = routeProgressedThisTick ||
                    (combat.approachRouteLastPlayerProgressAtMs != 0 &&
                     now >= combat.approachRouteLastPlayerProgressAtMs &&
                     now - combat.approachRouteLastPlayerProgressAtMs <
                         kAdaptiveRouteWaypointStallMs);
                if (!routeRecentlyProgressed && combat.approachRouteReplans == 0 &&
                    now >= combat.approachRouteTargetDivergingSinceMs &&
                    now - combat.approachRouteTargetDivergingSinceMs >=
                        kAdaptiveRouteTargetDivergenceGraceMs) {
                    appendRuntimeEvent("combat.waynet_approach_replan_requested", {
                        {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                        {"reason", "target_distance_diverging"},
                        {"best_target_distance", combat.approachRouteBestTargetDistance},
                        {"current_target_distance", distance},
                        {"estimated_remaining_route_distance", totalRouteRemainingDistance},
                        {"estimated_player_route_distance", playerRouteRemainingDistance},
                        {"best_remaining_route_distance", combat.approachRouteBestRemainingDistance},
                        {"player_route_progress_baseline", combat.approachRouteProgressBaselineDistance},
                        {"route_index", combat.approachRouteIndex},
                        {"route_waypoints", combat.approachRouteWaypoints.size()},
                        {"replan_limit", 1}});
                    planAdaptiveApproachRoute(combat, player, target, now, true);
                }
            } else if (distance <= combat.approachRouteBestTargetDistance + 100.0f) {
                combat.approachRouteTargetDivergingSinceMs = 0;
            }
        }
    }
    combat.lastPlayerHealth = playerHealth;
    combat.lastTargetHealth = targetHealth;
    if (combat.adaptive) {
        const int deadlockLevel = combat.deadlock.observe(now, combat.targetHits, playerHealth, targetHealth, distance);
        if (deadlockLevel == 0) combat.approachRecoveryLevel = 0;
        if (deadlockLevel > combat.lastDeadlockLevel) {
            ++combat.deadlockEscalations;
            appendRuntimeEvent("combat.deadlock_suspected", {{"combat_id", combat.combatId},
                {"level", deadlockLevel}, {"distance", distance}, {"player_health", playerHealth},
                {"target_health", targetHealth}, {"target_hits", combat.targetHits},
                {"action_state", combat.actionState}, {"status", "experimental_unverified"}});
        }
        combat.lastDeadlockLevel = deadlockLevel;
    }
    if (combat.blockAttemptPending) {
        observeCombatBlockMessage(combat, player);
        const int playerFightMove = player->GetCurrentFightMove();
        const int targetFightMove = target->GetCurrentFightMove();
        if (isIncomingAttackFightMove(targetFightMove)) {
            combat.blockTargetLastIncomingAttackAtMs = now;
        } else if (combat.blockTargetLastIncomingAttackAtMs != 0 &&
            now >= combat.blockTargetLastIncomingAttackAtMs &&
            now - combat.blockTargetLastIncomingAttackAtMs >= (combat.adaptive ?
                kAdaptiveGuardRecoveryQuietMs : kCombatGuardRecoveryQuietMs) &&
            now < combat.blockWindowUntilMs) {
            cancelQueuedCombatMessage(combat, player, "target_attack_recovered");
            combat.blockWindowUntilMs = now;
            // Keep the quiet interval for releasing this guard only. Reapplying it as an
            // action delay would leave the player unable to respond to the target's next wind-up.
            combat.nextActionAtMs = std::min(combat.nextActionAtMs, now + kCombatPostGuardActionDelayMs);
            combat.blockWindowReleaseReason = "target_attack_recovered";
        }
        if (player->isDefending != 0 || playerFightMove == oCNpc::NPC_FIGHTMOVE_PARADE) {
            combat.blockAttemptDefendingObserved = true;
            ++combat.blockDefendingFrames;
            if (playerFightMove == oCNpc::NPC_FIGHTMOVE_PARADE) ++combat.blockParadeFightMoveFrames;
        }
        if (now >= combat.blockWindowUntilMs) {
            cancelQueuedCombatMessage(combat, player, "guard_window_elapsed");
            restoreCombatGuardInput(combat);
            if (combat.blockAttemptDefendingObserved) {
                ++combat.blockDefendingObservations;
                appendRuntimeEvent("combat.block_observed", {{"combat_id", combat.combatId},
                    {"target_vob_id", combat.targetVobId}, {"source", "oCNpc::isDefending"},
                    {"block_message_source", combat.blockAttemptMessageSource},
                    {"trigger_phase", combatBlockTriggerPhase(combat)},
                    {"player_defending", true}, {"player_health", playerHealth},
                    {"target_fight_move_id", targetFightMove}, {"distance", distance},
                    {"input_frames_observed", combat.blockInputFramesObserved},
                    {"input_state_frames", combat.blockInputStateFrames},
                    {"defending_frames", combat.blockDefendingFrames},
                    {"incoming_attack_frames_while_defending", combat.blockIncomingAttackFramesWhileDefending},
                    {"incoming_attack_frames_in_guard_range", combat.blockIncomingAttackFramesInGuardRange},
                    {"guard_release_reason", combat.blockWindowReleaseReason},
                    {"player_fight_move_start", combat.blockPlayerFightMoveStart},
                    {"player_fight_move_last", combat.blockPlayerFightMoveLast},
                    {"parade_fight_move_frames", combat.blockParadeFightMoveFrames},
                    {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
                    {"parry_effects", combat.blockParryEffectsThisAttempt},
                    {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
                    {"defend_overlay_cancellations", combat.blockDefendOverlayCancellationsThisAttempt},
                    {"input_submissions", combat.blockInputSubmissionsThisAttempt},
                    {"observation_window_ms", combat.blockWindowDurationMs}});
            } else {
                appendRuntimeEvent("combat.block_unconfirmed", {{"combat_id", combat.combatId},
                    {"target_vob_id", combat.targetVobId}, {"reason", "defending_state_not_observed"},
                    {"block_message_source", combat.blockAttemptMessageSource},
                    {"trigger_phase", combatBlockTriggerPhase(combat)},
                    {"player_health", playerHealth}, {"target_fight_move_id", targetFightMove},
                    {"distance", distance},
                    {"input_frames_observed", combat.blockInputFramesObserved},
                    {"input_state_frames", combat.blockInputStateFrames},
                    {"defending_frames", combat.blockDefendingFrames},
                    {"incoming_attack_frames_while_defending", combat.blockIncomingAttackFramesWhileDefending},
                    {"incoming_attack_frames_in_guard_range", combat.blockIncomingAttackFramesInGuardRange},
                    {"guard_release_reason", combat.blockWindowReleaseReason},
                    {"player_fight_move_start", combat.blockPlayerFightMoveStart},
                    {"player_fight_move_last", combat.blockPlayerFightMoveLast},
                    {"parade_fight_move_frames", combat.blockParadeFightMoveFrames},
                    {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
                    {"parry_effects", combat.blockParryEffectsThisAttempt},
                    {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
                    {"defend_overlay_cancellations", combat.blockDefendOverlayCancellationsThisAttempt},
                    {"input_submissions", combat.blockInputSubmissionsThisAttempt},
                    {"observation_window_ms", combat.blockWindowDurationMs}});
            }
            combat.blockAttemptPending = false;
            combat.blockAttemptDefendingObserved = false;
            combat.blockAttemptTriggerPhase.clear();
            combat.blockAttemptMessageSource.clear();
            combat.blockWindowDurationMs = 0;
            combat.nextBlockMessageAtMs = 0;
            combat.blockTargetLastIncomingAttackAtMs = 0;
            combat.blockWindowReleaseReason.clear();
            combat.blockDefendOverlaySubmissionsThisAttempt = 0;
            combat.blockParryEffectsThisAttempt = 0;
            combat.blockDefendOverlayCancellationsThisAttempt = 0;
            combat.blockInputSubmissionsThisAttempt = 0;
        }
    }
    {
        devbridge::combat::TerminalInputs terminalInputs;
        terminalInputs.targetDead = target->IsDead();
        terminalInputs.targetUnconscious = target->IsUnconscious();
        terminalInputs.stopCondition = combat.stopCondition;
        terminalInputs.targetHits = combat.targetHits;
        terminalInputs.requiredHits = combat.requiredHits;
        terminalInputs.playerHealth = playerHealth;
        terminalInputs.minimumPlayerHealth = combat.minimumPlayerHealth;
        terminalInputs.nowMs = now;
        terminalInputs.deadlineMs = combat.deadlineMs;
        terminalInputs.lastProgressAtMs = combat.lastProgressAtMs;
        terminalInputs.noProgressLimitMs = combat.noProgressLimitMs;
        const devbridge::combat::TerminalReason terminalReason = devbridge::combat::evaluateTerminal(terminalInputs);
        if (terminalReason != devbridge::combat::TerminalReason::None) {
            finishCombatController(devbridge::combat::isSuccessfulTerminal(terminalReason),
                std::string(devbridge::combat::toReasonString(terminalReason)));
            return;
        }
    }
    if (combat.postAttackGuardAtMs != 0 && now >= combat.postAttackGuardAtMs) {
        const int guardRange = std::max(100, player->GetFightRange());
        const int targetFightMove = target->GetCurrentFightMove();
        const bool actionPending = combat.nextActionAtMs > now;
        const bool inBlockTriggerRange = std::isfinite(distance) &&
            distance <= static_cast<float>(guardRange) + kCombatEarlyGuardRangeMargin;
        // Only spend a post-attack guard when the target has actually started an incoming move.
        if (actionPending && inBlockTriggerRange && !combat.blockAttemptPending &&
            combat.attackAttempts > combat.lastBlockAttackAttemptCount && isIncomingAttackFightMove(targetFightMove)) {
            combat.postAttackGuardAtMs = 0;
            ++combat.blockAttempts;
            combat.lastBlockAttackAttemptCount = combat.attackAttempts;
            combat.blockMessageSubmissionsThisAttempt = 0;
            combat.adaptiveParadeMessageLatched = false;
            combat.blockDefendOverlaySubmissionsThisAttempt = 0;
            combat.blockParryEffectsThisAttempt = 0;
            combat.blockDefendOverlayCancellationsThisAttempt = 0;
            combat.blockAttemptPending = true;
            combat.blockAttemptDefendingObserved = false;
            combat.blockAttemptTriggerPhase = "post_attack_guard";
            const auto guardMessageSubtype = combatGuardMessageSubtype(combat, player, target);
            const char* guardMessageSource = combatGuardMessageSource(guardMessageSubtype);
            combat.blockAttemptMessageSource = guardMessageSource;
            combat.blockInputFramesObserved = 0;
            combat.blockInputStateFrames = 0;
            combat.blockDefendingFrames = 0;
            combat.blockPlayerFightMoveStart = -1;
            combat.blockPlayerFightMoveLast = -1;
            combat.blockParadeFightMoveFrames = 0;
            const std::uint64_t guardWindowMs = combat.adaptive ?
                kAdaptiveGuardWindowMs : kCombatGuardWindowMs;
            combat.blockWindowDurationMs = static_cast<int>(guardWindowMs);
            combat.blockWindowUntilMs = now + guardWindowMs;
            combat.blockTargetLastIncomingAttackAtMs = now;
            combat.blockWindowReleaseReason = "guard_window_elapsed";
            combat.nextBlockMessageAtMs = now + kCombatBlockRenewIntervalMs;
            combat.nextActionAtMs = std::max(combat.nextActionAtMs, combat.blockWindowUntilMs);
            if (!submitCombatBlockMessage(combat, player, target, guardMessageSubtype,
                guardMessageSource, "post_attack_guard", "combat_controller_tick")) {
                finishCombatController(false, "event_manager_unavailable");
                return;
            }
            if (combat.adaptive) combat.adaptiveDefenseActiveForAttackCycle = true;
            if (combat.blockAttempts <= 64) appendRuntimeEvent("combat.block_submitted", {
                {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
                {"attempt", combat.blockAttempts}, {"source", guardMessageSource},
                {"target_fight_move_id", targetFightMove}, {"trigger_phase", "post_attack_guard"},
                {"distance", distance}, {"player_health", playerHealth}, {"message_submitted", true},
                {"input_frames", 0}, {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
                {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
                {"input_submissions", combat.blockInputSubmissionsThisAttempt},
                {"block_trigger_range_limit", static_cast<float>(guardRange) + kCombatEarlyGuardRangeMargin},
                {"renew_interval_ms", kCombatBlockRenewIntervalMs},
                {"observation_window_ms", kCombatGuardWindowMs}});
            return;
        }
        if (actionPending && now + 20 < combat.nextActionAtMs) {
            combat.postAttackGuardAtMs = now + 20;
        } else {
            combat.postAttackGuardAtMs = 0;
        }
    }
    if (combat.attackAttempts >= combat.maxAttackAttempts && combat.inputFramesRemaining == 0 &&
        !combat.blockAttemptPending && combat.postAttackGuardAtMs == 0 && now >= combat.nextActionAtMs) {
        finishCombatController(false, "max_attack_attempts"); return;
    }
    if (combat.inputFramesRemaining > 0 || now < combat.nextActionAtMs) return;
    // The focus ray can be refreshed by the game between requests; keep the explicit
    // combat target selected and let the engine turn toward it before each action.
    if (player->enemy != target) player->SetEnemy(target);
    if (player->GetFocusVob() != target) player->SetFocusVob(target);
    player->TurnToEnemy();
    if (!combat.weaponDrawAttempted) {
        combat.weaponDrawAttempted = true;
        oCAniCtrl_Human* animationController = player->GetAnictrl();
        if ((player->GetEquippedMeleeWeapon() || player->GetEquippedRangedWeapon()) && animationController &&
            !npcWeaponModeIsDrawn(player->GetWeaponMode())) {
            zCEventManager* eventManager = player->GetEM();
            if (eventManager) {
                auto* message = zNEW(oCMsgWeapon(oCMsgWeapon::EV_DRAWWEAPON, 0, 0));
                eventManager->OnMessage(message, player);
                combat.inputKey = 0;
                combat.secondaryInputKey = 0;
                combat.inputFramesRemaining = 0;
                combat.actionState = "weapon_draw_message";
                appendRuntimeEvent("combat.weapon_message_submitted", {{"combat_id", combat.combatId},
                    {"target_vob_id", combat.targetVobId}, {"source", "oCMsgWeapon::EV_DRAWWEAPON"},
                    {"weapon_mode", player->GetWeaponMode()}, {"animation_mode", animationController->wmode}});
            }
            combat.nextActionAtMs = now + 800;
            return;
        }
    }
    const int fightRange = std::max(100, player->GetFightRange());
    if (!std::isfinite(distance)) { finishCombatController(false, "target_distance_unavailable"); return; }
    // Let adaptive observe a live incoming move before the legacy approach branch. Its separate
    // threatRange can trigger defense without treating the enemy's reach as the player's range.
    if (combat.adaptive && runAdaptiveCombatTick(combat, player, target, distance, fightRange, playerHealth, targetHealth, now))
        return;
    if (distance > static_cast<float>(fightRange + 50)) {
        combat.inputKey = GAME_UP;
        combat.secondaryInputKey = 0;
        combat.inputFramesRemaining = 8;
        combat.actionState = "approaching";
        combat.nextActionAtMs = now + 150;
        return;
    }
    const int targetFightMove = target->GetCurrentFightMove();
    if (isIncomingAttackFightMove(targetFightMove)) {
        if (!combat.adaptive && combat.attackAttempts <= combat.lastBlockAttackAttemptCount) {
            combat.actionState = "waiting_for_target_recovery";
            combat.nextActionAtMs = now + 50;
            return;
        }
        ++combat.blockAttempts;
        combat.lastBlockAttackAttemptCount = combat.attackAttempts;
        combat.blockMessageSubmissionsThisAttempt = 0;
        combat.adaptiveParadeMessageLatched = false;
        combat.blockDefendOverlaySubmissionsThisAttempt = 0;
        combat.blockParryEffectsThisAttempt = 0;
        combat.blockDefendOverlayCancellationsThisAttempt = 0;
        combat.blockAttemptPending = true;
        combat.blockAttemptDefendingObserved = false;
        combat.blockAttemptTriggerPhase = "incoming_attack_or_windup";
        const auto guardMessageSubtype = combatGuardMessageSubtype(combat, player, target);
        const char* guardMessageSource = combatGuardMessageSource(guardMessageSubtype);
        combat.blockAttemptMessageSource = guardMessageSource;
        combat.blockInputFramesObserved = 0;
        combat.blockInputStateFrames = 0;
        combat.blockDefendingFrames = 0;
        combat.blockPlayerFightMoveStart = -1;
        combat.blockPlayerFightMoveLast = -1;
        combat.blockParadeFightMoveFrames = 0;
        const std::uint64_t guardWindowMs = combat.adaptive ?
            kAdaptiveGuardWindowMs : kCombatGuardWindowMs;
        combat.blockWindowDurationMs = static_cast<int>(guardWindowMs);
        combat.blockWindowUntilMs = now + guardWindowMs;
        combat.blockTargetLastIncomingAttackAtMs = now;
        combat.blockWindowReleaseReason = "guard_window_elapsed";
        combat.nextBlockMessageAtMs = now + kCombatBlockRenewIntervalMs;
        if (!submitCombatBlockMessage(combat, player, target, guardMessageSubtype,
            guardMessageSource, "incoming_attack_or_windup", "combat_controller_tick")) {
            finishCombatController(false, "event_manager_unavailable");
            return;
        }
        if (combat.adaptive) combat.adaptiveDefenseActiveForAttackCycle = true;
        if (combat.blockAttempts <= 64) appendRuntimeEvent("combat.block_submitted", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"attempt", combat.blockAttempts}, {"source", guardMessageSource},
            {"target_fight_move_id", targetFightMove}, {"trigger_phase", "incoming_attack_or_windup"},
            {"distance", distance},
            {"player_health", playerHealth}, {"message_submitted", true}, {"input_frames", 0},
            {"message_submissions", combat.blockMessageSubmissionsThisAttempt},
            {"defend_overlay_submissions", combat.blockDefendOverlaySubmissionsThisAttempt},
            {"input_submissions", combat.blockInputSubmissionsThisAttempt},
            {"renew_interval_ms", kCombatBlockRenewIntervalMs},
            {"observation_window_ms", kCombatGuardWindowMs}});
        combat.nextActionAtMs = combat.blockWindowUntilMs;
        return;
    }
    const int playerWeaponMode = player->GetWeaponMode();
    bool meleeWeaponAvailable = player->GetEquippedMeleeWeapon() != nullptr;
    if (!meleeWeaponAvailable && npcWeaponModeIsMelee(playerWeaponMode))
        meleeWeaponAvailable = npcHeldMeleeWeapon(player) != nullptr;
    const int guardRange = std::max(100, player->GetFightRange());
    const bool weaponReady = meleeWeaponAvailable && npcWeaponModeIsMelee(playerWeaponMode);
    const bool inGuardRange = distance <= static_cast<float>(guardRange + 50);
    if (!combat.openingGuardWaitStarted && combat.attackAttempts == 0 && combat.blockAttempts == 0 &&
        weaponReady && inGuardRange) {
        combat.openingGuardWaitStarted = true;
        combat.openingGuardWaitUntilMs = now + kCombatOpeningGuardWaitMs;
        combat.actionState = "waiting_for_target_windup";
        combat.nextActionAtMs = now + 50;
        appendRuntimeEvent("combat.opening_guard_wait_started", {
            {"combat_id", combat.combatId}, {"target_vob_id", combat.targetVobId},
            {"wait_window_ms", kCombatOpeningGuardWaitMs}, {"distance", distance},
            {"player_health", playerHealth}, {"weapon_ready", weaponReady},
            {"trigger_phase", "before_first_attack"}});
        return;
    }
    if (combat.openingGuardWaitStarted && combat.attackAttempts == 0 && combat.blockAttempts == 0 &&
        now < combat.openingGuardWaitUntilMs) {
        combat.actionState = "waiting_for_target_windup";
        combat.nextActionAtMs = now + 50;
        return;
    }
    const int playerFightMove = player->GetCurrentFightMove();
    if (isPlayerCombatActionInProgress(playerFightMove)) {
        combat.actionState = "waiting_for_player_recovery";
        combat.nextActionAtMs = now + 50;
        return;
    }
    combat.inputKey = GAME_ACTION;
    combat.secondaryInputKey = combatAdaptiveAttackKey(combat);
    combat.inputFramesRemaining = 1;
    if (combat.adaptive) combat.comboStep = 1;
    combat.actionState = "attack_attempt";
    ++combat.attackAttempts;
    appendRuntimeEvent("combat.attack_submitted", {{"combat_id", combat.combatId},
        {"target_vob_id", combat.targetVobId}, {"attempt", combat.attackAttempts},
        {"source", "GAME_ACTION+GAME_UP"}, {"player_fight_move_id", player->GetCurrentFightMove()},
        {"target_fight_move_id", target->GetCurrentFightMove()}, {"distance", distance},
        {"player_health", playerHealth}, {"target_health", targetHealth},
        {"weapon_mode", player->GetWeaponMode()}, {"input_frames", 1}});
    combat.nextActionAtMs = now + (combat.attackAttempts >= combat.maxAttackAttempts ?
        kCombatGuardWindowMs : 750);
    combat.postAttackGuardAtMs = now + 300;
}

LifecycleSample captureLifecycleSample() {
    LifecycleSample sample;
    sample.initialized = true;
    sample.world = currentWorld();
    sample.player = oCNpc::player;
    sample.playerDead = sample.player && sample.player->IsDead();
    if (runtimeEventRecording && sample.player)
        sample.playerHealth = sample.player->GetAttribute(NPC_ATR_HITPOINTS);
    if (runtimeEventRecording && sample.player)
        sample.inventoryState = playerInventorySnapshot(sample.player);
    sample.menu = activeMenuName();
    sample.paused = ogame && (ogame->IsOnPause() || ogame->pause_screen != nullptr);
    sample.loading = ogame && ogame->inLoadSaveGame != 0;
    sample.transitioning = ogame && ogame->inLevelChange != 0;
    oCInformationManager* manager = activeInformationManager();
    const std::uint64_t session = observeDialogueSession(manager);
    const bool engineSessionActive = dialogueEngineSessionActive(manager);
    sample.dialogue = dialogueIsActive(manager) || conversationViewVisible();
    if (runtimeEventRecording && sample.dialogue) {
        sample.dialogueTopic = dialogueTopicName(manager);
        if (engineSessionActive) {
            sample.dialogueText = dialogueViewText(manager);
            sample.dialogueTextSource = dialogueViewTextSource(manager);
            if (sample.dialogueTextSource == "game_conversation_view")
                sample.dialogueSpeaker = dialogueGameConversationSpeaker(manager);
        }
        sample.dialogueSessionId = "d" + std::to_string(session);
        if (manager && manager->Npc)
            sample.dialogueNpc = transcode(manager->Npc->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (manager && manager->Player)
            sample.dialoguePlayer = transcode(manager->Player->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (sample.dialogueNpc.empty() && sample.player && sample.player->state.parOther)
            sample.dialogueNpc = transcode(sample.player->state.parOther->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (sample.dialoguePlayer.empty() && sample.player)
            sample.dialoguePlayer = transcode(sample.player->GetObjectName().ToChar(), 1250, CP_UTF8);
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
    if (current.world == lastLifecycleSample.world && current.player == lastLifecycleSample.player &&
        current.inventoryState.is_object() && lastLifecycleSample.inventoryState.is_object()) {
        const json& before = lastLifecycleSample.inventoryState;
        const json& after = current.inventoryState;
        if (before.value("items", json::object()) != after.value("items", json::object()))
            appendRuntimeEvent("player.inventory_changed", {{"source", "sampled_state_comparison"},
                {"items_before", before["items"]}, {"items_after", after["items"]},
                {"truncated_before", before.value("truncated", false)},
                {"truncated_after", after.value("truncated", false)}});
        if (before.value("equipment", json::object()) != after.value("equipment", json::object()))
            appendRuntimeEvent("player.equipment_changed", {{"source", "sampled_state_comparison"},
                {"equipment_before", before["equipment"]}, {"equipment_after", after["equipment"]}});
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
                               {"manager_active", dialogueManagerSessionActive(activeInformationManager())},
                               {"conversation_view_visible", conversationViewVisible()},
                               {"topic", current.dialogueTopic}, {"npc", current.dialogueNpc},
                               {"player", current.dialoguePlayer}} :
                               json{{"dialogue_id", lastLifecycleSample.dialogueSessionId.empty() ? json(nullptr) : json(lastLifecycleSample.dialogueSessionId)},
                                    {"npc", lastLifecycleSample.dialogueNpc},
                                    {"player", lastLifecycleSample.dialoguePlayer}});
    }
    if (current.dialogue && current.dialogueTopic != lastLifecycleSample.dialogueTopic)
        appendRuntimeEvent("dialogue.topic", {{"dialogue_id", current.dialogueSessionId},
                                                {"topic", current.dialogueTopic}});
    bool selectedPlayerResponse = false;
    if (current.dialogue && !current.dialogueText.empty() && current.dialogueSpeaker.empty()) {
        const std::uint64_t now = unixTimeMs();
        for (auto event = runtimeEvents.rbegin(); event != runtimeEvents.rend(); ++event) {
            if (event->value("type", std::string{}) != "dialogue.choice_selected") continue;
            const json details = event->value("details", json::object());
            if (!details.is_object()) continue;
            const std::uint64_t choiceTime = event->value("time_unix_ms", std::uint64_t{0});
            if (details.value("dialogue_id", std::string{}) == current.dialogueSessionId &&
                details.value("choice_text", std::string{}) == current.dialogueText &&
                choiceTime != 0 && now >= choiceTime && now - choiceTime <= 30000) {
                selectedPlayerResponse = true;
                break;
            }
        }
    }
    if (current.dialogue && !current.dialogueText.empty() &&
        current.dialogueText != lastLifecycleSample.dialogueText && !selectedPlayerResponse) {
        appendRuntimeEvent("dialogue.utterance", {{"dialogue_id", current.dialogueSessionId},
                           {"text", current.dialogueText}, {"npc", current.dialogueNpc},
                           {"player", current.dialoguePlayer},
                           {"speaker", current.dialogueSpeaker.empty() ? json(nullptr) : json(current.dialogueSpeaker)},
                           {"speaker_available", !current.dialogueSpeaker.empty()},
                           {"source", current.dialogueTextSource.empty() ? "engine_conversation_view" : current.dialogueTextSource}});
    }
    lastLifecycleSample = std::move(current);
}

void processPendingNpcInteraction() {
    if (!pendingNpcInteraction.active) return;

    const std::uint64_t now = unixTimeMs();
    zCWorld* world = currentWorld();
    oCNpc* activePlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    bool sameContext = world == pendingNpcInteraction.world &&
        activePlayer == pendingNpcInteraction.player && activePlayer &&
        !activePlayer->IsDead() && !activePlayer->IsUnconscious();

    oCNpc* liveTarget = nullptr;
    if (sameContext && pendingNpcInteraction.target) {
        zCVob* resolved = resolveVobHandleFresh(pendingNpcInteraction.targetVobId, world);
        if (resolved != pendingNpcInteraction.target || !classIsOrDerives(resolved, oCNpc::classDef))
            sameContext = false;
        else
            liveTarget = static_cast<oCNpc*>(resolved);
    }

    if (sameContext) {
        oCInformationManager* manager = activeInformationManager();
        const bool managerParticipants = manager && manager->Npc == liveTarget &&
            (!manager->Player || manager->Player == pendingNpcInteraction.player);
        const bool targetInTalkState = liveTarget &&
            (liveTarget->state.parOther == pendingNpcInteraction.player ||
             liveTarget->talkOther == pendingNpcInteraction.player);
        if (dialogueIsActive(manager) && (managerParticipants || targetInTalkState)) {
            appendRuntimeEvent("dialogue.interaction_confirmed", {
                {"interaction_id", pendingNpcInteraction.interactionId},
                {"target_vob_id", pendingNpcInteraction.targetVobId},
                {"target_name", pendingNpcInteraction.targetName},
                {"dialogue_id", "d" + std::to_string(observeDialogueSession(manager))},
                {"input", "GAME_ACTION"}, {"control_ai_frames", pendingNpcInteraction.controlAiFrames},
                {"input_released", true}});
            pendingNpcInteraction = PendingNpcInteraction{};
            return;
        }
    }

    if (!sameContext || now >= pendingNpcInteraction.resultDeadlineMs) {
        appendRuntimeEvent("dialogue.interaction_unconfirmed", {
            {"interaction_id", pendingNpcInteraction.interactionId},
            {"target_vob_id", pendingNpcInteraction.targetVobId},
            {"target_name", pendingNpcInteraction.targetName},
            {"reason", !sameContext ? "world_or_player_changed" :
                (pendingNpcInteraction.inputInjected ? "engine_did_not_start_dialogue" : "player_ai_did_not_process_input")},
            {"input", "GAME_ACTION"}, {"control_ai_frames", pendingNpcInteraction.controlAiFrames},
            {"input_released", true}});
        pendingNpcInteraction = PendingNpcInteraction{};
    }
}

void processPendingDialogueAdvance() {
    if (!pendingDialogueAdvance.active) return;

    const PendingDialogueAdvance advance = pendingDialogueAdvance;
    const std::uint64_t now = unixTimeMs();
    zCWorld* world = currentWorld();
    oCNpc* activePlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    const bool sameContext = world == advance.world && activePlayer == advance.player && activePlayer &&
        !activePlayer->IsDead() && !activePlayer->IsUnconscious();
    oCInformationManager* manager = sameContext ? activeInformationManager() : nullptr;
    const bool active = manager && dialogueIsActive(manager);
    const std::uint64_t sessionAfter = active ? observeDialogueSession(manager) : 0;
    const std::string textAfter = active ? dialogueViewText(manager) : std::string{};
    const std::string topicAfter = active ? dialogueTopicName(manager) : std::string{};
    const bool waitingForScriptAfter = active && manager->IsWaitingForScript != 0;
    const bool waitingForSelectionAfter = active && manager->IsWaitingForSelection != 0;
    const std::string& comparisonText = advance.inputInjected ? advance.textAtInput : advance.textBefore;
    const std::string& comparisonTopic = advance.inputInjected ? advance.topicAtInput : advance.topicBefore;
    const bool comparisonWaitingForScript = advance.inputInjected ?
        advance.waitingForScriptAtInput : advance.waitingForScriptBefore;
    const bool comparisonWaitingForSelection = advance.inputInjected ?
        advance.waitingForSelectionAtInput : advance.waitingForSelectionBefore;
    const bool progressed = !active || textAfter != comparisonText || topicAfter != comparisonTopic ||
        waitingForScriptAfter != comparisonWaitingForScript ||
        waitingForSelectionAfter != comparisonWaitingForSelection || sessionAfter != advance.dialogueSession;
    const bool supersededBeforeInput = !active || sessionAfter != advance.dialogueSession ||
        topicAfter != advance.topicBefore || waitingForScriptAfter != advance.waitingForScriptBefore ||
        waitingForSelectionAfter;

    if (sameContext && progressed && advance.inputInjected) {
        appendRuntimeEvent("dialogue.advance_confirmed", {
            {"operation_id", advance.operationId}, {"dialogue_id", advance.dialogueId},
            {"input", "GAME_ACTION"}, {"advance_route", "player_human_ai"},
            {"control_ai_frames", advance.controlAiFrames}, {"input_released", true},
            {"result_confirmed", true}, {"dialogue_active_after", active},
            {"topic_before", advance.topicAtInput}, {"topic_after", topicAfter},
            {"text_before", advance.textAtInput}, {"text_after", textAfter},
            {"session_after", sessionAfter},
            {"waiting_for_script_before", advance.waitingForScriptAtInput},
            {"waiting_for_script_after", waitingForScriptAfter},
            {"waiting_for_selection_before", advance.waitingForSelectionAtInput},
            {"waiting_for_selection_after", waitingForSelectionAfter}});
        pendingDialogueAdvance = PendingDialogueAdvance{};
        return;
    }

    if (sameContext && supersededBeforeInput && !advance.inputInjected) {
        appendRuntimeEvent("dialogue.advance_unconfirmed", {
            {"operation_id", advance.operationId}, {"dialogue_id", advance.dialogueId},
            {"reason", "dialogue_changed_before_input"}, {"input", "GAME_ACTION"},
            {"advance_route", "player_human_ai"}, {"control_ai_frames", advance.controlAiFrames},
            {"input_released", true}, {"result_confirmed", false},
            {"dialogue_active_after", active}, {"topic_before", advance.topicBefore},
            {"topic_after", topicAfter}, {"text_before", advance.textBefore}, {"text_after", textAfter},
            {"session_after", sessionAfter},
            {"waiting_for_script_before", advance.waitingForScriptBefore},
            {"waiting_for_script_after", waitingForScriptAfter},
            {"waiting_for_selection_before", advance.waitingForSelectionBefore},
            {"waiting_for_selection_after", waitingForSelectionAfter}});
        pendingDialogueAdvance = PendingDialogueAdvance{};
        return;
    }

    if (!sameContext || now >= advance.resultDeadlineMs) {
        appendRuntimeEvent("dialogue.advance_unconfirmed", {
            {"operation_id", advance.operationId}, {"dialogue_id", advance.dialogueId},
            {"reason", !sameContext ? "world_or_player_changed" :
                (advance.inputInjected ? "engine_did_not_advance" : "player_ai_did_not_process_input")},
            {"input", "GAME_ACTION"}, {"advance_route", "player_human_ai"},
            {"control_ai_frames", advance.controlAiFrames}, {"input_released", true},
            {"result_confirmed", false}, {"dialogue_active_after", active},
            {"topic_before", advance.topicBefore}, {"topic_after", topicAfter},
            {"text_before", advance.textBefore}, {"text_after", textAfter},
            {"session_after", sessionAfter},
            {"waiting_for_script_before", advance.waitingForScriptBefore},
            {"waiting_for_script_after", waitingForScriptAfter},
            {"waiting_for_selection_before", advance.waitingForSelectionBefore},
            {"waiting_for_selection_after", waitingForSelectionAfter}});
        pendingDialogueAdvance = PendingDialogueAdvance{};
    }
}

// The outcome of the last interaction, for a request that waits for it.
struct VobInteractionOutcome { std::string id; bool started = false; std::string reason; };
VobInteractionOutcome lastVobInteraction;

void processPendingVobInteraction() {
    if (!pendingVobInteraction.active) return;

    const std::uint64_t now = unixTimeMs();
    zCWorld* world = currentWorld();
    oCNpc* activePlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    bool sameContext = world == pendingVobInteraction.world &&
        activePlayer == pendingVobInteraction.player && activePlayer &&
        !activePlayer->IsDead() && !activePlayer->IsUnconscious();

    oCMobInter* liveTarget = nullptr;
    if (sameContext && pendingVobInteraction.target) {
        zCVob* resolved = resolveVobHandleFresh(pendingVobInteraction.targetVobId, world);
        if (resolved != static_cast<zCVob*>(pendingVobInteraction.target) ||
            !classIsOrDerives(resolved, oCMobInter::classDef))
            sameContext = false;
        else
            liveTarget = static_cast<oCMobInter*>(resolved);
    }

    if (sameContext && liveTarget) {
        oCMobInter* target = liveTarget;
        const int mobState = target->GetState();
        const int mobStateTarget = target->state_target;
        const int bodyState = activePlayer->GetBodyState();
        const int npcCount = target->npcsCurrent;
        oCMobInter* interactMob = activePlayer->GetInteractMob();
        const bool playerBoundToMob = interactMob == target || target->inUseVob == activePlayer;
        const bool interactionObserved = mobState != pendingVobInteraction.initialMobState ||
            mobStateTarget != pendingVobInteraction.initialMobStateTarget ||
            npcCount != pendingVobInteraction.initialNpcCount ||
            target->inUseVob != pendingVobInteraction.initialInUseVob ||
            (interactMob == target && pendingVobInteraction.initialInteractMob != target) ||
            (playerBoundToMob && bodyState != pendingVobInteraction.initialPlayerBodyState);
        if (interactionObserved) {
            appendRuntimeEvent("world.vob_interaction_confirmed", {
                {"interaction_id", pendingVobInteraction.interactionId},
                {"vob_id", pendingVobInteraction.targetVobId},
                {"name", pendingVobInteraction.targetName},
                {"input", "GAME_ACTION"},
                {"control_ai_frames", pendingVobInteraction.controlAiFrames},
                {"input_released", true},
                {"mob_state_before", pendingVobInteraction.initialMobState},
                {"mob_state_after", mobState},
                {"mob_state_target_before", pendingVobInteraction.initialMobStateTarget},
                {"mob_state_target_after", mobStateTarget},
                {"player_body_state_before", pendingVobInteraction.initialPlayerBodyState},
                {"player_body_state_after", bodyState},
                {"player_bound_to_mob", playerBoundToMob},
                {"in_use_vob_changed", target->inUseVob != pendingVobInteraction.initialInUseVob},
                {"npcs_current_before", pendingVobInteraction.initialNpcCount},
                {"npcs_current_after", npcCount}});
            lastVobInteraction = {pendingVobInteraction.interactionId, true, {}};
            pendingVobInteraction = PendingVobInteraction{};
            return;
        }
    }

    if (!sameContext || now >= pendingVobInteraction.resultDeadlineMs) {
        lastVobInteraction = {pendingVobInteraction.interactionId, false, !sameContext ? "world_or_player_changed" :
            pendingVobInteraction.inputInjected ? "engine_did_not_start_interaction" : "player_ai_did_not_process_input"};
        appendRuntimeEvent("world.vob_interaction_unconfirmed", {
            {"interaction_id", pendingVobInteraction.interactionId},
            {"vob_id", pendingVobInteraction.targetVobId},
            {"name", pendingVobInteraction.targetName},
            {"reason", !sameContext ? "world_or_player_changed" :
                (pendingVobInteraction.inputInjected ? "engine_did_not_start_interaction" :
                                                       "player_ai_did_not_process_input")},
            {"input", "GAME_ACTION"},
            {"control_ai_frames", pendingVobInteraction.controlAiFrames},
            {"input_released", true}});
        pendingVobInteraction = PendingVobInteraction{};
    }
}

// The engine accepts keyboard state only while one of its windows is in the foreground.
bool gameWindowActive() {
    DWORD owner = 0;
    const HWND foreground = GetForegroundWindow();
    if (foreground) GetWindowThreadProcessId(foreground, &owner);
    return owner == GetCurrentProcessId();
}

// zCInput_Win32 rejects simulated keys unless GetFocus() names the game window.
// A window can come to the foreground without receiving the keyboard focus.
bool gameHasKeyboardFocus() {
    return hWndApp && GetFocus() == hWndApp;
}

// Union leaves its splash window open, and that window can take the foreground from
// the game. Move the foreground and focus only between windows of this process, so
// another program is never covered. A disabled game window has a dialog in front of it.
bool restoreKeyboardFocus() {
    if (!hWndApp || gameHasKeyboardFocus() || !gameWindowActive() || !IsWindowEnabled(hWndApp)) return false;
    if (GetForegroundWindow() != hWndApp && !SetForegroundWindow(hWndApp)) return false;
    SetFocus(hWndApp);
    return gameHasKeyboardFocus();
}
json gameTimeJson();
json weatherJson(zCWorld* world);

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
            {"player_ready", playerReady}, {"paused", paused}, {"window_active", gameWindowActive()},
            {"keyboard_focus", gameHasKeyboardFocus()}, {"dialogue_active", dialogue},
            {"cinematic_active", cinematic}, {"save_load_active", loading},
            {"world_transition_active", transitioning}, {"inventory_open", inventoryOpen},
            {"player_dead", dead}, {"player_unconscious", unconscious},
            {"player_movement_locked", movementLocked}, {"active_menu", !menuId.empty()},
            {"menu_id", menuId}, {"menu_kind", menuKind},
            {"normal_control_likely_available", likelyControl},
            {"normal_control_state", likelyControl ? "likely_available" : "blocked_or_unavailable"},
            {"control_blockers", std::move(blocked)}, {"states", std::move(states)},
            {"time", running && world ? gameTimeJson() : json(nullptr)},
            {"weather", running && world ? weatherJson(world) : json(nullptr)}};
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

void requireNoOpenWindow(oCNpc* player);

json menuOpenResponse(const json& request) {
    requireMenuControl();
    zCMenu* menu = activeMenu();
    if (request.contains("open_main_menu")) {
        if (!request["open_main_menu"].is_boolean() || !request["open_main_menu"].get<bool>() ||
            !request.contains("confirm_open_main_menu") || !request["confirm_open_main_menu"].is_boolean() ||
            !request["confirm_open_main_menu"].get<bool>())
            fail("menu_action_confirmation_required", "opening the main menu requires explicit confirmation");
        zCWorld* world = currentWorld();
        // A dead hero needs the menu most: loading a save is the only way on.
        if (menu || !gameMan || !gameMan->IsGameRunning() || !world || !ogame || ogame->inLoadSaveGame ||
            !oCNpc::player || oCNpc::player->IsUnconscious())
            fail("menu_unavailable", "main menu can only be opened in an active, stable game");
        if (!oCNpc::player->IsDead()) requireNoOpenWindow(oCNpc::player);
        if (pendingMainMenuWorld) fail("operation_in_progress", "main menu opening is already pending");
        pendingMainMenuWorld = world;
        return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
                {"result_requires_observation", true}};
    }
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
        upper == "MENUITEM_LEAVE_GAME_YES" ||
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
    saveOperations.store(operation.value("operation_id", std::string{}), operation);
}

// Returns the earlier result when the same operation is asked for again. An ID that was used
// for another kind, slot, name or overwrite decision is refused before anything changes.
const json* repeatedSaveOperation(const std::string& id, const json& intent) {
    using Match = devbridge::ipc::OperationLedger::Match;
    switch (saveOperations.match(id, intent)) {
    case Match::New: return nullptr;
    case Match::Conflict:
        fail("operation_id_conflict", "operation_id was already used for a different save operation");
    case Match::Same: break;
    }
    return saveOperations.result(id);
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
    const json* const found = saveOperations.result(pendingLoadOperationId);
    if (!found) return;
    json operation = *found;
    const std::string id = pendingLoadOperationId;
    if (loading) {
        pendingLoadSawTransition = true;
        operation["status"] = "loading";
        operation["transition_observed"] = true;
    } else if (gameMan && gameMan->IsGameRunning() && currentWorld() && oCNpc::player &&
               (currentWorld() != pendingLoadStartWorld || oCNpc::player != pendingLoadStartPlayer ||
                engineLoadCompletedSerial != pendingLoadStartSerial)) {
        operation["status"] = "completed";
        operation["completed_at_unix_ms"] = unixTimeMs();
        operation["world_ready"] = currentWorld() != nullptr;
        operation["transition_observed"] = pendingLoadSawTransition;
        operation["engine_load_returned"] = engineLoadCompletedSerial != pendingLoadStartSerial;
        if (engineLoadCompletedSerial != pendingLoadStartSerial) operation["engine_load_method"] = lastEngineLoadMethod;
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
    if (request.contains("overwrite") && !request["overwrite"].is_boolean())
        fail("invalid_request", "overwrite must be a boolean");
    const bool overwrite = request.value("overwrite", false);
    std::string newName;
    if (request.contains("name")) {
        if (!request["name"].is_string()) fail("invalid_request", "save name must be a string");
        const std::string name = request["name"].get<std::string>();
        if (name.empty() || name.size() > 64 || name.find('\0') != std::string::npos)
            fail("invalid_request", "save name must contain 1..64 UTF-8 bytes");
        newName = transcode(name, CP_UTF8, 1250);
    }
    const json intent = {{"type", "save_create"}, {"slot", slot}, {"overwrite", overwrite},
                         {"name", newName.empty() ? json(nullptr) : request["name"]}};
    if (const json* const earlier = repeatedSaveOperation(id, intent)) return *earlier;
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
    if (exists && (!overwrite || !request.contains("confirm_overwrite_slot") ||
        boundedRequestInt(request, "confirm_overwrite_slot", -1, 0, kSaveSlotLimit - 1) != slot))
        fail("overwrite_confirmation_required", "occupied save slots require overwrite=true and confirm_overwrite_slot matching the slot");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    json operation = {{"operation_id", id}, {"type", "save_create"}, {"status", "running"},
                      {"slot", slot}, {"started_at_unix_ms", unixTimeMs()}, {"overwrite", exists}};
    saveOperations.begin(id, intent);
    storeSaveOperation(operation);
    appendRuntimeEvent("save_create.started", {{"operation_id", id}, {"slot", slot}});
    // The slot gets its new name only for the write itself. Nothing can refuse the request
    // between this line and the engine call.
    const std::string beforeName = info->m_Name.ToChar() ? info->m_Name.ToChar() : "";
    if (!newName.empty()) info->m_Name = zSTRING(newName.c_str());
    gameMan->Write_Savegame(slot);
    oCSavegameInfo* updatedInfo = manager->GetSavegame(slot);
    const bool slotExistsAfter = updatedInfo && updatedInfo->DoesSavegameExist() != 0;
    if (!newName.empty() && updatedInfo && !slotExistsAfter) updatedInfo->m_Name = zSTRING(beforeName.c_str());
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
    const json intent = {{"type", "save_load"}, {"slot", slot}};
    if (const json* const earlier = repeatedSaveOperation(id, intent)) return *earlier;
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
    // A load can reuse the same world or parser address. Invalidate diagnostic
    // state before the engine begins replacing their contents.
    stopScriptTrace("save_load");
    stopDiagnosticWatch("save_load");
    if (pendingMonitor.active) finishMonitor(false, "save_load");
    pendingLoadOperationId = id;
    pendingLoadStartWorld = currentWorld();
    pendingLoadStartPlayer = oCNpc::player;
    pendingLoadStartSerial = engineLoadCompletedSerial;
    pendingLoadSawTransition = false;
    pendingLoadStartedMs = unixTimeMs();
    json operation = {{"operation_id", id}, {"type", "save_load"}, {"status", "loading"},
                      {"slot", slot}, {"started_at_unix_ms", pendingLoadStartedMs},
                      {"pre_load_world_ready", pendingLoadStartWorld != nullptr},
                      {"transition_observed", false},
                      {"result_confirmed", false}};
    saveOperations.begin(id, intent);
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
    const json* const stored = saveOperations.result(id);
    return stored ? *stored : operation;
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
    const bool managerActive = dialogueManagerSessionActive(manager);
    const bool infoActive = dialogueManagerInfoActive(manager);
    const bool statusViewActive = dialogueStatusViewActive(manager);
    const bool choiceViewActive = dialogueChoiceViewActive(manager);
    const bool viewVisible = conversationViewVisible();
    if (!manager && !viewVisible)
        return {{"ok", true}, {"available", false}, {"active", false},
                {"reason", "world or information manager is unavailable"}};
    const bool active = dialogueIsActive(manager) || viewVisible;
    json result = {{"ok", true}, {"available", true}, {"active", active},
                   {"manager_active", managerActive}, {"conversation_view_visible", viewVisible},
                   {"manager_info_active", infoActive},
                   {"status_view_active", statusViewActive}, {"choice_view_active", choiceViewActive}};
    if (manager) {
        result["waiting_for_end"] = manager->IsWaitingForEnd != 0;
        result["waiting_for_script"] = manager->IsWaitingForScript != 0;
        result["waiting_for_selection"] = manager->IsWaitingForSelection != 0;
        result["mode"] = static_cast<int>(manager->Mode);
        result["choice_count"] = dialogueChoiceRows(manager).size();
        if (manager->DlgStatus) {
            result["status_view_is_active"] = manager->DlgStatus->IsActive() != 0;
            result["status_view_is_activated"] = manager->DlgStatus->IsActivated != 0;
            result["status_view_is_done"] = manager->DlgStatus->IsDone != 0;
            result["status_view_line_count"] = std::clamp(manager->DlgStatus->ListTextLines.numInArray, 0, 64);
            result["status_view_text"] = dialogueViewLines(manager->DlgStatus);
        }
        if (choiceViewActive) {
            result["view_choice_count"] = std::clamp(manager->DlgChoice->Choices, 0, kMaximumDialogueChoices);
            result["view_selected_index"] = manager->DlgChoice->ChoiceSelected;
            result["view_line_start"] = manager->DlgChoice->LineStart;
            result["view_line_count"] = std::clamp(manager->DlgChoice->ListTextLines.numInArray, 0, 64);
        }
    }
    if (active) {
        result["topic"] = dialogueTopicName(manager);
        result["description"] = dialogueDescription(manager);
        oCNpc* npc = manager ? manager->Npc : nullptr;
        oCNpc* player = manager ? manager->Player : nullptr;
        if (!player && ogame) player = ogame->GetSelfPlayerVob();
        if (!npc && player && player->state.parOther) npc = player->state.parOther;
        if (npc)
            result["npc"] = transcode(npc->GetObjectName().ToChar(), 1250, CP_UTF8);
        if (player)
            result["player"] = transcode(player->GetObjectName().ToChar(), 1250, CP_UTF8);
        result["engine_text"] = dialogueViewText(manager);
        result["engine_text_source"] = dialogueViewTextSource(manager);
        const std::string speaker = dialogueGameConversationSpeaker(manager);
        result["engine_speaker"] = speaker.empty() ? json(nullptr) : json(speaker);
        result["speaker_available"] = !speaker.empty();
        result["conversation_view_text_lines"] = dialogueGameConversationTextLines();
        result["screen_text_lines"] = dialogueScreenTextLines();
    }
    return result;
}

json dialogueChoicesResponse() {
    oCInformationManager* manager = activeInformationManager();
    if (!manager || !dialogueIsActive(manager))
        return {{"ok", true}, {"available", manager != nullptr}, {"active", false}, {"choices", json::array()}};
    return {{"ok", true}, {"available", true}, {"active", true},
            // While a line is spoken, the engine still holds the previous list.
            {"waiting_for_selection", manager->IsWaitingForSelection != 0},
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

void requireActiveTrade(oCNpc*& playerNpc, zCWorld*& world, oCInformationManager*& manager,
                        oCViewDialogTrade*& dialog) {
    requireDialogueControl();
    requireWorldInteractions();
    if (pendingDialogueAdvance.active)
        fail("operation_busy", "a dialogue advance is waiting for its engine result");
    playerNpc = oCNpc::player;
    world = currentWorld();
    manager = activeInformationManager();
    if (!gameMan || !gameMan->IsGameRunning() || !ogame || !world || !playerNpc)
        fail("game_state_blocked", "trade operation requires an active game, world, and player");
    if (playerNpc->IsDead() || playerNpc->IsUnconscious())
        fail("game_state_blocked", "trade operation is unavailable while the player is dead or unconscious");
    if (!manager || manager->Mode != oCInformationManager::INFO_MGR_MODE_TRADE || !manager->DlgTrade)
        fail("trade_not_active", "trade operation requires the active trade view");
    dialog = manager->DlgTrade;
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
    if (pendingDialogueAdvance.active)
        fail("operation_busy", "a dialogue advance is waiting for its engine result");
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
    std::string selectedText;
    for (const json& choice : choices)
        if (choice.value("index", -1) == choiceIndex) selectedText = choice.value("text", std::string{});
    bool informationManagerChoice = false;
    for (const json& choice : choices)
        if (choice.value("index", -1) == choiceIndex)
            informationManagerChoice = choice.value("source", std::string{}) == "information_manager";
    zCViewDialogChoice* view = manager->DlgChoice;
    const bool viewUsable = view && view->IsActive() && choiceIndex < view->Choices;
    if (!viewUsable && !informationManagerChoice)
        fail("stale_dialogue_choice", "the engine choice view changed before selection");

    bool engineHandled = false;
    if (viewUsable) {
        // The same way as the player's Enter key. The view ends its selection, and the manager
        // then starts the chosen line. Calling OnInfo or OnChoice directly left the view open and
        // the manager waiting, so the talk was stuck for ever after a trade.
        view->Select(choiceIndex);
        if (view->ChoiceSelected != choiceIndex)
            fail("dialogue_selection_failed", "the engine did not select the requested choice row");
        engineHandled = view->HandleEvent(KEY_RETURN) != 0;
        // The game does this once per frame. Doing it now lets the response state the result.
        if (engineHandled) manager->Update();
    } else {
        manager->OnChoice(choiceIndex);
        engineHandled = true;
    }
    const bool activeAfter = dialogueEngineSessionActive(manager);
    const std::string topicAfter = dialogueTopicName(manager);
    appendRuntimeEvent("dialogue.choice_selected", {{"dialogue_id", dialogueId},
        {"topic_before", topic}, {"choice_id", request["choice_id"]},
        {"choice_index", choiceIndex}, {"choice_text", selectedText}, {"topic_after", topicAfter},
        {"source", informationManagerChoice ? "information_manager" : "engine_choice_view"},
        {"route", viewUsable ? "choice_view_enter" : "oCInformationManager::OnChoice"},
        {"engine_handled", engineHandled}, {"active_after", activeAfter}});
    return {{"ok", true}, {"choice_id", request["choice_id"]}, {"choice_index", choiceIndex},
            {"choice_text", selectedText}, {"engine_handled", engineHandled}, {"topic_before", topic},
            {"topic_after", topicAfter}, {"dialogue_active_after", activeAfter},
            {"result_confirmed", engineHandled &&
                (!activeAfter || topicAfter != topic || manager->IsWaitingForSelection == 0)}};
}

json dialogueAdvanceResponse() {
    requireDialogueControl();
    oCInformationManager* manager = activeInformationManager();
    if (!manager || !dialogueIsActive(manager)) fail("dialogue_not_active", "there is no active dialogue");
    if (manager->IsWaitingForSelection) fail("dialogue_choice_required", "select an available choice before advancing");
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    zCWorld* world = currentWorld();
    if (!gameMan || !gameMan->IsGameRunning() || !ogame || !world || !player ||
        player->IsDead() || player->IsUnconscious() || ogame->inLoadSaveGame || ogame->inLevelChange ||
        ogame->IsOnPause() || ogame->pause_screen ||
        ogame->array_view_visible[oCGame::GAME_VIEW_CINEMA] || player->IsInGlobalCutscene())
        fail("game_state_blocked", "dialogue advance requires a live, unpaused dialogue session");
    if (!zinput || !player->human_ai)
        fail("input_unavailable", "player AI or game input is unavailable");
    if (pendingDialogueAdvance.active || pendingNpcInteraction.active || pendingVobInteraction.active ||
        pendingPlayerControl.active || pendingCombatController.active || pendingCombatAction.active ||
        pendingMonitor.active || pendingScan.active)
        fail("operation_busy", "another player action, interaction, controller, or scan is active");
    zCViewDialogChoice* view = manager->DlgStatus && manager->DlgStatus->IsActive()
        ? manager->DlgStatus : (dialogueChoiceViewActive(manager) ? manager->DlgChoice : nullptr);
    if (!manager->IsWaitingForScript && (!view || !view->IsActive()))
        fail("dialogue_view_unavailable", "engine dialogue view is unavailable");
    PendingDialogueAdvance advance;
    advance.active = true;
    advance.operationId = requestState.id;
    advance.dialogueSession = observeDialogueSession(manager);
    advance.dialogueId = "d" + std::to_string(advance.dialogueSession);
    advance.textBefore = dialogueViewText(manager);
    advance.topicBefore = dialogueTopicName(manager);
    advance.waitingForScriptBefore = manager->IsWaitingForScript != 0;
    advance.waitingForSelectionBefore = manager->IsWaitingForSelection != 0;
    advance.world = world;
    advance.player = player;
    advance.startedMs = unixTimeMs();
    advance.resultDeadlineMs = advance.startedMs + 3000;
    pendingDialogueAdvance = advance;
    appendRuntimeEvent("dialogue.advance_requested", {{"dialogue_id", advance.dialogueId},
        {"operation_id", advance.operationId}, {"input", "GAME_ACTION"},
        {"advance_route", "player_human_ai"}, {"waiting_for_script", advance.waitingForScriptBefore},
        {"text_before", advance.textBefore}, {"dispatch", "submitted"}});
    return {{"ok", true}, {"status", "submitted"}, {"operation_id", advance.operationId},
            {"dialogue_id", advance.dialogueId}, {"engine_handled", false},
            {"input", "GAME_ACTION"}, {"control_ai_frames", 0}, {"text_before", advance.textBefore},
            {"text_after", advance.textBefore}, {"dialogue_active_after", true},
            {"result_confirmed", false}, {"advance_route", "player_human_ai"}};
}

void requireSheathedWeapon(oCNpc* player);

json npcInteractResponse(const json& request, zCWorld* world) {
    requireDialogueControl();
    requireWorldInteractions();
    oCNpc* playerNpc = nullptr;
    zCWorld* current = nullptr;
    requireInteractivePlayer(playerNpc, current);
    if (current != world) fail("world_changed", "active world changed during the request");
    if (pendingNpcInteraction.active || pendingVobInteraction.active || pendingDialogueAdvance.active ||
        pendingPlayerControl.active || pendingMonitor.active)
        fail("operation_busy", "another player interaction, movement, or monitoring operation is active");
    zCVob* targetVob = requireVobHandle(request, world);
    if (!classIsOrDerives(targetVob, oCNpc::classDef)) fail("invalid_target", "vob_id does not identify an NPC");
    oCNpc* target = static_cast<oCNpc*>(targetVob);
    if (target->IsDead() || target->IsUnconscious())
        fail("target_not_talkable", "a dead or unconscious character cannot talk; use npc_loot to search the body");
    const float distance = playerNpc->GetDistanceToVob(*target);
    if (!std::isfinite(distance)) fail("interaction_unavailable", "NPC distance is unavailable");
    if (!target->CanBeTalkedTo() || !target->CanTalk() || !playerNpc->FreeLineOfSight(target))
        fail("interaction_unavailable", "engine reports that this NPC cannot currently be talked to");
    if (distance > 300.0f) fail("target_too_far", "NPC is outside the normal interaction distance");
    requireSheathedWeapon(playerNpc);
    if (!zinput) fail("input_unavailable", "game input system is unavailable");

    PendingNpcInteraction interaction;
    interaction.active = true;
    interaction.interactionId = requestState.id;
    interaction.targetVobId = request.at("vob_id").get<std::string>();
    interaction.targetName = vobNameUtf8(target);
    interaction.world = world;
    interaction.player = playerNpc;
    interaction.target = target;
    interaction.startedMs = unixTimeMs();
    interaction.resultDeadlineMs = interaction.startedMs + 3000;
    playerNpc->SetFocusVob(target);
    pendingNpcInteraction = interaction;
    appendRuntimeEvent("dialogue.interaction_submitted", {{"target_vob_id", request["vob_id"]},
        {"target_name", interaction.targetName}, {"distance", distance},
        {"interaction_id", interaction.interactionId}, {"input", "GAME_ACTION"},
        {"dispatch", "player_human_ai"}});
    return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
            {"target_vob_id", interaction.targetVobId}, {"target_name", interaction.targetName},
            {"distance", distance}, {"input", "GAME_ACTION"}, {"dialogue_state", dialogueStateResponse()}};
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

// With a weapon, fists or a spell ready, the action key attacks instead of using or talking.
void requireSheathedWeapon(oCNpc* player) {
    if (player->GetWeaponMode() != NPC_WEAPON_NONE)
        fail("weapon_drawn", "sheathe the weapon first; the engine uses the action key for fighting now");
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
    requireSheathedWeapon(playerNpc);
    if (!mob->CanInteractWith(playerNpc)) fail("interaction_unavailable", "engine rejected interaction with this mob");
    if (pendingVobInteraction.active || pendingNpcInteraction.active || pendingDialogueAdvance.active ||
        pendingPlayerControl.active || pendingMonitor.active)
        fail("operation_busy", "another player interaction, movement, or monitoring operation is active");
    if (!zinput) fail("input_unavailable", "game input system is unavailable");

    PendingVobInteraction interaction;
    interaction.active = true;
    interaction.interactionId = requestState.id;
    interaction.targetVobId = request.at("vob_id").get<std::string>();
    interaction.targetName = vobNameUtf8(mob);
    interaction.world = world;
    interaction.player = playerNpc;
    interaction.target = mob;
    interaction.startedMs = unixTimeMs();
    interaction.resultDeadlineMs = interaction.startedMs + 3000;
    interaction.initialMobState = mob->GetState();
    interaction.initialMobStateTarget = mob->state_target;
    interaction.initialPlayerBodyState = playerNpc->GetBodyState();
    interaction.initialNpcCount = mob->npcsCurrent;
    interaction.initialInteractMob = playerNpc->GetInteractMob();
    interaction.initialInUseVob = mob->inUseVob;

    playerNpc->SetFocusVob(mob);
    pendingVobInteraction = interaction;
    appendRuntimeEvent("world.vob_interaction_submitted", {{"vob_id", request["vob_id"]},
        {"name", interaction.targetName}, {"distance", distance}, {"input", "GAME_ACTION"},
        {"dispatch", "player_human_ai"}, {"result_confirmed", false}});
    return {{"ok", true}, {"status", "submitted"}, {"result_confirmed", false},
            {"vob_id", request["vob_id"]}, {"name", interaction.targetName},
            {"distance", distance}, {"state_before", mob->GetState()},
            {"state_target", mob->state_target}, {"input", "GAME_ACTION"},
            {"result_requires_observation", true}};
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

json itemRow(oCItem* item, oCNpc* owner);
int itemSpellSlot(oCNpc* owner, oCItem* item);

json inventoryListResponse(const json& request) {
    oCNpc* playerNpc = oCNpc::player;
    if (!playerNpc) return {{"ok", true}, {"available", false}, {"items", json::array()},
                         {"reason", "player is unavailable"}};
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int limit = boundedRequestInt(request, "limit", 50, 1, 100);
    if (playerNpc->inventory2.GetNumItemsInPackString() > 0) playerNpc->inventory2.UnpackAllItems();
    zCListSort<oCItem>* node = &playerNpc->inventory2.inventory;
    std::vector<json> all;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item) continue;
        json row = itemRow(item, playerNpc);
        row["category"] = playerNpc->inventory2.GetCategory(item);
        all.push_back(std::move(row));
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
    if (playerNpc->inventory2.GetNumItemsInPackString() > 0) playerNpc->inventory2.UnpackAllItems();
    zCListSort<oCItem>* node = &playerNpc->inventory2.inventory;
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
    if (request.value("ready_spell", false)) {
        oCMag_Book* book = playerNpc->GetSpellBook();
        int spellIndex = -1;
        oCSpell* spell = book ? book->GetSpell(item, spellIndex) : nullptr;
        if (!spell || spellIndex < 0 || !spell->spellEnabled)
            fail("spell_not_registered", "requested item is not an enabled spell in the player's spell book");
        const int spellId = spell->spellID;
        // ReadySpell selects by spell ID, so reject ambiguous inventory entries.
        zCListSort<oCItem>* other = &playerNpc->inventory2.inventory;
        for (int count = 0; other && count < 4096; ++count, other = other->next) {
            if (other->data && other->data != item && other->data->spell == spellId &&
                playerNpc->inventory2.GetCategory(other->data) == 3)
                fail("ambiguous_spell", "multiple magic items share this spell ID");
        }
        if (other) fail("inventory_limit_exceeded", "inventory exceeds the supported scan limit");
        const int accepted = playerNpc->ReadySpell(spellId, 0);
        appendRuntimeEvent("world.spell_ready_submitted", {{"instance_id", instanceId},
            {"spell_id", spellId}, {"engine_accepted", accepted != 0}, {"result_confirmed", false}});
        return {{"ok", accepted != 0}, {"status", accepted ? "submitted" : "rejected"},
            {"engine_accepted", accepted != 0}, {"result_confirmed", false},
            {"instance_id", instanceId}, {"spell_id", spellId}, {"result_requires_observation", true}};
    }
    // Items with an interaction scheme (potions, food, documents) are used the way the engine's
    // own inventory does it: oCNpcInventory::HandleEvent sends EV_USEITEMTOSTATE with the next
    // interaction state. That plays the animation, runs the item script and consumes the item.
    // oCNpc::UseItem knows only torches and the "nutrition" field. It reports success for a
    // potion without doing anything, so it is left to items without a scheme.
    const zSTRING scheme = item->GetSchemeName();
    const bool usesScheme = scheme.Length() > 0;
    bool accepted = false;
    const char* route = "oCNpc::UseItem";
    std::string reason;
    if (usesScheme) {
        route = "oCMsgManipulate::EV_USEITEMTOSTATE";
        zCEventManager* const events = playerNpc->GetEM();
        if (!events) fail("event_manager_unavailable", "player event manager is unavailable");
        if (playerNpc->interactItem) reason = "item_interaction_active";
        else if (!playerNpc->CanUse(item)) reason = "engine_can_use_rejected";
        else {
            events->OnMessage(zNEW(oCMsgManipulate(oCMsgManipulate::EV_USEITEMTOSTATE, static_cast<zCVob*>(item),
                playerNpc->interactItemCurrentState + 1)), item);
            accepted = true;
        }
    } else {
        accepted = playerNpc->UseItem(item) != 0;
        if (!accepted) reason = "engine_can_use_rejected";
    }
    appendRuntimeEvent("world.inventory_use_submitted", {{"instance_id", instanceId},
        {"name_id", expectedName}, {"amount_before", amountBefore}, {"source", route},
        {"engine_accepted", accepted}, {"result_confirmed", false}});
    json result = {{"ok", accepted}, {"status", accepted ? "submitted" : "rejected"},
            {"engine_accepted", accepted}, {"result_confirmed", false}, {"source", route},
            {"instance_id", instanceId}, {"name_id", expectedName},
            {"amount_before", amountBefore}, {"result_requires_observation", true}};
    if (!accepted) result["reason"] = reason;
    return result;
}

// The engine drops a whole inventory entry and finds it by instance, so the rest of the stack
// leaves the inventory for the moment of the drop and returns to it afterwards.
json dropPartOfStack(oCNpc* player, oCItem* item, int amount, const std::string& instance, const std::string& name) {
    if (item->HasFlag(ITM_FLAG_ACTIVE)) fail("item_equipped", "take the item off before dropping it");
    const int instanceId = item->instanz;
    const int before = item->amount;
    oCItem* rest = player->RemoveFromInv(item, before - amount);
    if (!rest || rest == item) fail("item_drop_rejected", "the engine did not split the stack");
    const bool dropped = player->DoDropVob(item) != 0;
    player->PutInInv(rest);
    int after = 0;
    zCListSort<oCItem>* node = &player->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next)
        if (node->data && node->data->instanz == instanceId) after += node->data->amount;
    const bool confirmed = dropped && after == before - amount;
    appendRuntimeEvent("player.item_drop_submitted", {{"instance_id", instanceId}, {"name_id", name},
        {"amount_before", before}, {"amount", amount}, {"amount_after", after},
        {"source", "oCNpc::DoDropVob"}, {"result_confirmed", confirmed}});
    json result = {{"ok", confirmed}, {"status", confirmed ? "completed" : "unconfirmed"}, {"engine_accepted", dropped},
        {"result_confirmed", confirmed}, {"instance_id", instanceId}, {"instance", instance}, {"name_id", name},
        {"amount", amount}, {"amount_before", before}, {"amount_after", after}, {"result_requires_observation", !confirmed},
        {"world_matched", true}};
    if (!confirmed) {
        result["error_code"] = "item_drop_unconfirmed";
        result["error"] = "the inventory amount after the drop does not match the request";
    }
    return result;
}

json inventoryActionResponse(const json& request, const std::string& command) {
    requireWorldInteractions();
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    requireInteractivePlayer(player, world);
    if (!request.contains("instance_id") || !request["instance_id"].is_number_integer())
        fail("invalid_request", command + " requires integer instance_id");
    const int instanceId = request["instance_id"].get<int>();
    std::string expectedName = request.value("name_id", std::string{});
    if (expectedName.size() > 128 || expectedName.find('\0') != std::string::npos)
        fail("invalid_request", "name_id exceeds the supported length");
    if (player->inventory2.GetNumItemsInPackString() > 0) player->inventory2.UnpackAllItems();
    zCListSort<oCItem>* node = &player->inventory2.inventory;
    oCItem* item = nullptr;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        if (node->data && node->data->instanz == instanceId &&
            (expectedName.empty() || transcode(node->data->nameID.ToChar(), 1250, CP_UTF8) == expectedName)) {
            item = node->data;
            break;
        }
    }
    if (!item) fail("inventory_item_not_found", "requested item is not currently present in player inventory");
    if (command == "item_drop") {
        // ZenGin's drop path removes by instance, even when the message contains
        // a pointer. With duplicate entries it can free a different entry while
        // continuing to use the message pointer.
        int matches = 0;
        zCListSort<oCItem>* scan = &player->inventory2.inventory;
        for (int count = 0; scan && count < 4096; ++count, scan = scan->next) {
            if (scan->data && scan->data->instanz == instanceId && ++matches > 1)
                fail("ambiguous_inventory_item", "drop requires a unique inventory entry for this instance");
        }
        if (scan) fail("inventory_scan_limit", "inventory could not be checked safely");
    }
    if (!gameMan || !gameMan->IsGameRunning() || !player->human_ai || player->IsDead() || player->IsUnconscious())
        fail("game_state_blocked", "inventory action requires an interactive player");
    zCEventManager* eventManager = player->GetEM();
    if (!eventManager) fail("event_manager_unavailable", "player event manager is unavailable");

    const int amountBefore = item->amount;
    const std::string instance = transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8);
    const std::string name = transcode(item->nameID.ToChar(), 1250, CP_UTF8);
    bool resultConfirmed = false;
    if (request.contains("amount") && command != "item_drop") fail("invalid_request", "amount is supported only by item_drop");
    if (command == "item_drop" && request.contains("amount")) {
        const int amount = boundedRequestInt(request, "amount", 1, 1, 32767);
        if (amount > amountBefore) fail("insufficient_items", "the stack is smaller than amount");
        if (amount < amountBefore) return dropPartOfStack(player, item, amount, instance, name);
    }
    if (command == "inventory_equip") {
        if (!player->CanUse(item))
            return {{"ok", false}, {"status", "rejected"}, {"reason", "engine_can_use_rejected"},
                {"engine_accepted", false}, {"result_confirmed", true}, {"instance_id", instanceId},
                {"name_id", name}, {"amount_before", amountBefore}};
        // The engine message toggles: sent for an equipped item, it would take the item off.
        if (item->HasFlag(ITM_FLAG_ACTIVE) || itemSpellSlot(player, item) >= 0)
            return {{"ok", true}, {"status", "already_equipped"}, {"engine_accepted", true}, {"result_confirmed", true},
                {"instance_id", instanceId}, {"instance", instance}, {"name_id", name}, {"amount_before", amountBefore}};
        auto* message = zNEW(oCMsgManipulate(oCMsgManipulate::EV_EQUIPITEM, static_cast<zCVob*>(item)));
        eventManager->OnMessage(message, player);
        appendRuntimeEvent("player.equipment_change_submitted", {{"action", "equip"},
            {"instance_id", instanceId}, {"name_id", name}, {"amount_before", amountBefore},
            {"source", "oCMsgManipulate"}, {"result_confirmed", false}});
    } else if (command == "inventory_unequip") {
        // Rings, amulets and belts carry only the active flag; runes and scrolls a place in the spell book.
        const bool equipped = player->GetEquippedMeleeWeapon() == item ||
            player->GetEquippedRangedWeapon() == item || player->GetEquippedArmor() == item ||
            player->GetRightHand() == item || player->GetLeftHand() == item ||
            item->HasFlag(ITM_FLAG_ACTIVE) || itemSpellSlot(player, item) >= 0;
        if (!equipped) fail("inventory_item_not_equipped", "the requested item is not equipped");
        player->UnequipItem(item);
        if (itemSpellSlot(player, item) >= 0) player->GetSpellBook()->DeRegister(item);
        resultConfirmed = !item->HasFlag(ITM_FLAG_ACTIVE) && itemSpellSlot(player, item) < 0 &&
            player->GetEquippedMeleeWeapon() != item &&
            player->GetEquippedRangedWeapon() != item && player->GetEquippedArmor() != item &&
            player->GetRightHand() != item && player->GetLeftHand() != item;
        appendRuntimeEvent("player.equipment_change_submitted", {{"action", "unequip"},
            {"instance_id", instanceId}, {"name_id", name}, {"amount_before", amountBefore},
            {"source", "oCNpc::UnequipItem"}, {"result_confirmed", resultConfirmed}});
    } else if (command == "item_drop") {
        auto* message = zNEW(oCMsgManipulate(oCMsgManipulate::EV_DROPVOB, static_cast<zCVob*>(item)));
        eventManager->OnMessage(message, player);
        appendRuntimeEvent("player.item_drop_submitted", {{"instance_id", instanceId},
            {"name_id", name}, {"amount_before", amountBefore},
            {"source", "oCMsgManipulate"}, {"result_confirmed", false}});
    } else {
        fail("unknown_command", "unknown inventory action");
    }
    return {{"ok", true}, {"status", resultConfirmed ? "completed" : "submitted"}, {"engine_accepted", true},
        {"result_confirmed", resultConfirmed}, {"instance_id", instanceId}, {"instance", instance},
        {"name_id", name}, {"amount_before", amountBefore}, {"result_requires_observation", !resultConfirmed},
        {"world_matched", currentWorld() == world}};
}

json tradeStateResponse() {
    oCInformationManager* manager = activeInformationManager();
    if (!manager) return {{"ok", true}, {"available", false}, {"active", false},
        {"reason", "information manager is unavailable"}};
    const bool active = manager->Mode == oCInformationManager::INFO_MGR_MODE_TRADE && manager->DlgTrade;
    json result = {{"ok", true}, {"available", true}, {"active", active},
        {"mode_id", static_cast<int>(manager->Mode)}, {"mode", active ? "trade" : "other"},
        {"trade_view_available", manager->DlgTrade != nullptr}};
    if (active && manager->DlgTrade) {
        oCViewDialogTrade* dialog = manager->DlgTrade;
        result["section_id"] = static_cast<int>(dialog->SectionTrade);
        result["transfer_count"] = static_cast<int>(dialog->TransferCount);
        result["left_npc"] = vobReference(dialog->NpcLeft);
        result["right_npc"] = vobReference(dialog->NpcRight);
        result["player_is_left"] = dialog->NpcLeft == oCNpc::player;
        result["player_is_right"] = dialog->NpcRight == oCNpc::player;
        result["player_gold"] = oCNpc::player
            ? std::max(0, oCNpc::player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()))
            : 0;
        result["item_rows_available"] = dialog->DlgInventoryNpc && dialog->DlgInventoryNpc->StealContainer &&
            dialog->DlgInventoryPlayer && dialog->DlgInventoryPlayer->Inventory;
        result["transaction_controls_available"] = true;
    } else {
        result["section_id"] = nullptr;
        result["transfer_count"] = nullptr;
        result["left_npc"] = nullptr;
        result["right_npc"] = nullptr;
        result["player_is_left"] = false;
        result["player_is_right"] = false;
        result["player_gold"] = nullptr;
        result["item_rows_available"] = false;
        result["transaction_controls_available"] = false;
        if (pendingTradeTransfer.active) pendingTradeTransfer = PendingTradeTransfer{};
    }
    if (pendingTradeTransfer.active && pendingTradeTransfer.world == currentWorld() &&
        pendingTradeTransfer.dialog == manager->DlgTrade) {
        result["pending_transaction"] = {{"source", pendingTradeTransfer.sourceIsPlayer ? "player" : "npc"},
            {"item_instance_id", pendingTradeTransfer.itemInstance}, {"name_id", pendingTradeTransfer.nameId},
            {"amount", pendingTradeTransfer.amount}};
    } else {
        result["pending_transaction"] = nullptr;
    }
    return result;
}

int inventoryItemAmount(oCNpc* npc, int instanceId, const std::string& expectedNameId) {
    if (!npc) return 0;
    int amount = 0;
    zCListSort<oCItem>* node = &npc->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item || item->instanz != instanceId) continue;
        if (!expectedNameId.empty() && transcode(item->nameID.ToChar(), 1250, CP_UTF8) != expectedNameId) continue;
        amount += std::max(0, item->amount);
    }
    return amount;
}

int tradeContainerItemAmount(oCItemContainer* container, int instanceId, const std::string& expectedNameId) {
    if (!container) return 0;
    int amount = 0;
    zCListSort<oCItem>* node = container->GetContents();
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item || item->instanz != instanceId) continue;
        if (!expectedNameId.empty() && transcode(item->nameID.ToChar(), 1250, CP_UTF8) != expectedNameId) continue;
        amount += std::max(0, item->amount);
    }
    return amount;
}

oCItemContainer* tradeSourceContainer(oCViewDialogTrade* dialog, bool sourceIsPlayer) {
    if (!dialog) return nullptr;
    if (sourceIsPlayer) return dialog->DlgInventoryPlayer ? dialog->DlgInventoryPlayer->Inventory : nullptr;
    return dialog->DlgInventoryNpc ? dialog->DlgInventoryNpc->StealContainer : nullptr;
}

zCViewDialog* tradeSourceView(oCViewDialogTrade* dialog, bool sourceIsPlayer) {
    if (!dialog) return nullptr;
    if (sourceIsPlayer) return dialog->DlgInventoryPlayer;
    return dialog->DlgInventoryNpc;
}

void unpackTradePlayerInventory(oCNpc* player) {
    // A freshly loaded save may still hold items in the packed save representation.
    // The trade inventory view enumerates the unpacked list, as does inventory_list.
    if (player && player->inventory2.GetNumItemsInPackString() > 0)
        player->inventory2.UnpackAllItems();
}

json tradeItemsResponse(const json& request) {
    oCInformationManager* manager = activeInformationManager();
    const bool active = manager && manager->Mode == oCInformationManager::INFO_MGR_MODE_TRADE && manager->DlgTrade;
    json response = {{"ok", true}, {"available", true}, {"active", active}, {"items", json::array()}};
    if (!active) {
        response["reason"] = "trade view is not active";
        return response;
    }
    oCViewDialogTrade* dialog = manager->DlgTrade;
    if (!dialog->NpcLeft || !dialog->NpcRight || !dialog->DlgInventoryNpc ||
        !dialog->DlgInventoryNpc->StealContainer || !dialog->DlgInventoryPlayer ||
        !dialog->DlgInventoryPlayer->Inventory) {
        response["available"] = false;
        response["reason"] = "trade inventory views are unavailable";
        return response;
    }
    const std::string side = request.value("side", std::string{});
    if (side != "npc" && side != "player") fail("invalid_request", "trade_items requires side npc or player");
    const int offset = boundedRequestInt(request, "offset", 0, 0, 4095);
    const int limit = boundedRequestInt(request, "limit", 50, 1, 100);
    const bool sourceIsPlayer = side == "player";
    if (sourceIsPlayer) unpackTradePlayerInventory(oCNpc::player);
    oCItemContainer* container = tradeSourceContainer(dialog, sourceIsPlayer);
    zCListSort<oCItem>* node = container ? container->GetContents() : nullptr;
    const int selected = container ? container->selectedItem : -1;
    json rows = json::array();
    int total = 0;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item) continue;
        if (total >= offset && total < offset + limit) {
            const zSTRING display = item->GetName(0);
            rows.push_back({{"row_index", total}, {"instance_id", item->instanz},
                {"name_id", transcode(item->nameID.ToChar(), 1250, CP_UTF8)},
                {"instance", transcode(item->GetInstanceName().ToChar(), 1250, CP_UTF8)},
                {"name", transcode(display.ToChar(), 1250, CP_UTF8)},
                {"amount", item->amount}, {"value", item->GetValue()},
                {"selected", total == selected}});
        }
        ++total;
    }
    response["side"] = side;
    response["offset"] = offset;
    response["limit"] = limit;
    response["total"] = total;
    response["items"] = std::move(rows);
    response["selected_row"] = selected;
    response["npc"] = vobReference(sourceIsPlayer ? dialog->NpcRight : dialog->NpcLeft);
    if (oCNpc::player)
        response["player_gold"] = std::max(0, oCNpc::player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));
    return response;
}

json tradeTransferResponse(const json& request) {
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    oCInformationManager* manager = nullptr;
    oCViewDialogTrade* dialog = nullptr;
    requireActiveTrade(player, world, manager, dialog);
    if (pendingTradeTransfer.active) {
        if (pendingTradeTransfer.world == world && pendingTradeTransfer.dialog == dialog)
            fail("trade_confirmation_required", "commit or cancel the pending transfer before staging another item");
        pendingTradeTransfer = PendingTradeTransfer{};
    }
    if (!dialog->NpcLeft || !dialog->NpcRight || (dialog->NpcLeft != player && dialog->NpcRight != player))
        fail("trade_participants_unavailable", "the active trade does not include the current player");
    if (!request.contains("side") || !request["side"].is_string())
        fail("invalid_request", "trade_transfer requires side npc or player");
    const std::string side = request["side"].get<std::string>();
    if (side != "npc" && side != "player") fail("invalid_request", "trade_transfer side must be npc or player");
    if (!request.contains("row_index") || !request["row_index"].is_number_integer())
        fail("invalid_request", "trade_transfer requires integer row_index");
    const int rowIndex = boundedRequestInt(request, "row_index", 0, 0, 4095);
    if (!request.contains("instance_id") || !request["instance_id"].is_number_integer())
        fail("invalid_request", "trade_transfer requires integer instance_id");
    const int instanceId = request["instance_id"].get<int>();
    const std::string expectedNameId = request.value("name_id", std::string{});
    if (expectedNameId.size() > 128) fail("invalid_request", "name_id exceeds the supported length");
    const int amount = boundedRequestInt(request, "amount", 1, 1, 32767);
    const bool sourceIsPlayer = side == "player";
    if (sourceIsPlayer) unpackTradePlayerInventory(player);
    if ((sourceIsPlayer && dialog->NpcRight != player) || (!sourceIsPlayer && dialog->NpcLeft == player))
        fail("trade_side_unavailable", "the requested side does not match the active trade participants");
    oCItemContainer* container = tradeSourceContainer(dialog, sourceIsPlayer);
    zCViewDialog* view = tradeSourceView(dialog, sourceIsPlayer);
    zCListSort<oCItem>* node = container ? container->GetContents() : nullptr;
    oCItem* selectedItem = nullptr;
    int currentRow = 0;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        oCItem* item = node->data;
        if (!item) continue;
        if (currentRow == rowIndex) {
            selectedItem = item;
            break;
        }
        ++currentRow;
    }
    if (!selectedItem || selectedItem->instanz != instanceId ||
        (!expectedNameId.empty() && transcode(selectedItem->nameID.ToChar(), 1250, CP_UTF8) != expectedNameId))
        fail("stale_trade_item", "the selected trade row no longer matches the supplied item identity");
    if (!view) fail("trade_side_unavailable", "the requested trade inventory view is unavailable");
    if (amount > selectedItem->amount) fail("invalid_request", "amount exceeds the selected stack size");
    if (instanceId == oCItemContainer::GetCurrencyInstance())
        fail("trade_currency_not_transferable", "gold is settled by the engine and cannot be moved as an item");

    dialog->OnSection(sourceIsPlayer ? oCViewDialogTrade::TRADE_SECTION_RIGHT_INVENTORY :
        oCViewDialogTrade::TRADE_SECTION_LEFT_INVENTORY);
    container->selectedItem = rowIndex;
    oCItem* currentSelection = sourceIsPlayer
        ? static_cast<oCViewDialogInventory*>(view)->GetSelectedItem()
        : static_cast<oCViewDialogStealContainer*>(view)->GetSelectedItem();
    if (currentSelection != selectedItem) fail("trade_selection_failed", "the engine trade view could not select the requested row");

    const int playerItemCountBefore = inventoryItemAmount(player, instanceId, expectedNameId);
    oCNpc* npc = dialog->NpcLeft;
    const int npcItemCountBefore = inventoryItemAmount(npc, instanceId, expectedNameId);
    const int npcTradeItemCountBefore = tradeContainerItemAmount(
        tradeSourceContainer(dialog, false), instanceId, expectedNameId);
    const int playerGoldBefore = std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));
    const int engineResult = sourceIsPlayer
        ? dialog->OnTransferLeft(static_cast<short>(amount))
        : dialog->OnTransferRight(static_cast<short>(amount));
    if (engineResult == 0) fail("trade_transfer_rejected", "the engine trade view rejected the item transfer");
    const int playerItemCountAfterTransfer = inventoryItemAmount(player, instanceId, expectedNameId);
    const int npcItemCountAfterTransfer = inventoryItemAmount(npc, instanceId, expectedNameId);
    const int npcTradeItemCountAfterTransfer = tradeContainerItemAmount(
        tradeSourceContainer(dialog, false), instanceId, expectedNameId);
    const int playerGoldAfterTransfer = std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));

    // The engine can return success when a purchase is unaffordable and no
    // transfer occurred. Do not create a pending transaction for that case.
    if (playerItemCountAfterTransfer == playerItemCountBefore &&
        npcItemCountAfterTransfer == npcItemCountBefore &&
        npcTradeItemCountAfterTransfer == npcTradeItemCountBefore &&
        playerGoldAfterTransfer == playerGoldBefore)
        fail("trade_transfer_rejected", "the engine did not transfer the item; check price and availability");

    pendingTradeTransfer.active = true;
    pendingTradeTransfer.world = world;
    pendingTradeTransfer.dialog = dialog;
    pendingTradeTransfer.npc = npc;
    pendingTradeTransfer.sourceIsPlayer = sourceIsPlayer;
    pendingTradeTransfer.itemInstance = instanceId;
    pendingTradeTransfer.nameId = expectedNameId;
    pendingTradeTransfer.amount = amount;
    pendingTradeTransfer.playerGoldBefore = playerGoldBefore;
    pendingTradeTransfer.playerGoldAfterTransfer = playerGoldAfterTransfer;
    pendingTradeTransfer.playerItemCountBefore = playerItemCountBefore;
    pendingTradeTransfer.playerItemCountAfterTransfer = playerItemCountAfterTransfer;
    pendingTradeTransfer.npcItemCountBefore = npcItemCountBefore;
    pendingTradeTransfer.npcItemCountAfterTransfer = npcItemCountAfterTransfer;
    pendingTradeTransfer.npcTradeItemCountBefore = npcTradeItemCountBefore;
    pendingTradeTransfer.npcTradeItemCountAfterTransfer = npcTradeItemCountAfterTransfer;
    appendRuntimeEvent("trade.transfer_staged", {{"side", side}, {"row_index", rowIndex},
        {"instance_id", instanceId}, {"name_id", expectedNameId}, {"amount", amount},
        {"engine_result", engineResult}, {"player_item_count_after", playerItemCountAfterTransfer},
        {"npc_item_count_after", npcItemCountAfterTransfer},
        {"npc_trade_item_count_after", npcTradeItemCountAfterTransfer},
        {"player_gold_after", playerGoldAfterTransfer}, {"result_confirmed", false}});
    return {{"ok", true}, {"status", "staged"}, {"side", side}, {"row_index", rowIndex},
        {"instance_id", instanceId}, {"name_id", expectedNameId}, {"amount", amount},
        {"engine_result", engineResult}, {"engine_accepted", true}, {"result_confirmed", false},
        {"pending_confirmation", true}, {"player_gold_before", playerGoldBefore},
        {"player_gold_after_transfer", playerGoldAfterTransfer},
        {"player_item_count_before", playerItemCountBefore}, {"npc_item_count_before", npcItemCountBefore},
        {"player_item_count_after_transfer", playerItemCountAfterTransfer},
        {"npc_item_count_after_transfer", npcItemCountAfterTransfer},
        {"npc_trade_item_count_before", npcTradeItemCountBefore},
        {"npc_trade_item_count_after_transfer", npcTradeItemCountAfterTransfer}};
}

json tradeCommitResponse() {
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    oCInformationManager* manager = nullptr;
    oCViewDialogTrade* dialog = nullptr;
    requireActiveTrade(player, world, manager, dialog);
    if (!pendingTradeTransfer.active || pendingTradeTransfer.world != world || pendingTradeTransfer.dialog != dialog)
        fail("trade_pending_transfer_required", "stage an item through trade_transfer before committing");
    oCNpc* npc = pendingTradeTransfer.npc;
    const bool sourceIsPlayer = pendingTradeTransfer.sourceIsPlayer;
    const int instanceId = pendingTradeTransfer.itemInstance;
    const std::string nameId = pendingTradeTransfer.nameId;
    const int requestedAmount = pendingTradeTransfer.amount;
    const int playerCountBefore = pendingTradeTransfer.playerItemCountBefore;
    const int npcCountBefore = pendingTradeTransfer.npcItemCountBefore;
    const int npcTradeCountBefore = pendingTradeTransfer.npcTradeItemCountBefore;
    const int playerGoldBefore = pendingTradeTransfer.playerGoldBefore;
    if (!npc || dialog->NpcLeft != npc || dialog->NpcRight != player)
        fail("trade_participants_changed", "trade participants changed before confirmation");
    const int engineResult = dialog->OnKeyEnter();
    const bool tradeActiveAfter = manager->Mode == oCInformationManager::INFO_MGR_MODE_TRADE && manager->DlgTrade;
    const int playerCountAfter = inventoryItemAmount(player, instanceId, nameId);
    const int npcCountAfter = inventoryItemAmount(npc, instanceId, nameId);
    const int npcTradeCountAfter = tradeContainerItemAmount(
        tradeSourceContainer(dialog, false), instanceId, nameId);
    const int playerGoldAfter = std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));
    const int expectedPlayerDelta = sourceIsPlayer ? -requestedAmount : requestedAmount;
    const int expectedNpcDelta = -expectedPlayerDelta;
    const bool itemConfirmed = playerCountAfter - playerCountBefore == expectedPlayerDelta &&
        npcTradeCountAfter - npcTradeCountBefore == expectedNpcDelta;
    const bool goldChanged = playerGoldAfter != playerGoldBefore;
    pendingTradeTransfer = PendingTradeTransfer{};
    appendRuntimeEvent(itemConfirmed ? "trade.transaction_confirmed" : "trade.transaction_unconfirmed",
        {{"instance_id", instanceId}, {"name_id", nameId},
        {"amount", requestedAmount}, {"source", sourceIsPlayer ? "player" : "npc"},
        {"engine_result", engineResult}, {"item_confirmed", itemConfirmed},
        {"npc_trade_item_count_before", npcTradeCountBefore}, {"npc_trade_item_count_after", npcTradeCountAfter},
        {"player_gold_before", playerGoldBefore}, {"player_gold_after", playerGoldAfter}});
    return {{"ok", true}, {"status", itemConfirmed ? "completed" : "unconfirmed"},
        {"instance_id", instanceId}, {"name_id", nameId}, {"amount", requestedAmount},
        {"source", sourceIsPlayer ? "player" : "npc"}, {"engine_result", engineResult},
        {"result_confirmed", itemConfirmed}, {"transaction_confirmed", itemConfirmed},
        {"player_item_count_before", playerCountBefore}, {"player_item_count_after", playerCountAfter},
        {"npc_item_count_before", npcCountBefore}, {"npc_item_count_after", npcCountAfter},
        {"npc_trade_item_count_before", npcTradeCountBefore}, {"npc_trade_item_count_after", npcTradeCountAfter},
        {"player_gold_before", playerGoldBefore}, {"player_gold_after", playerGoldAfter},
        {"player_gold_delta", playerGoldAfter - playerGoldBefore}, {"gold_changed", goldChanged},
        {"trade_active_after", tradeActiveAfter}};
}

json tradeCancelResponse() {
    oCNpc* player = nullptr;
    zCWorld* world = nullptr;
    oCInformationManager* manager = nullptr;
    oCViewDialogTrade* dialog = nullptr;
    requireActiveTrade(player, world, manager, dialog);
    const bool hadPendingTransfer = pendingTradeTransfer.active && pendingTradeTransfer.world == world &&
        pendingTradeTransfer.dialog == dialog;
    if (pendingTradeTransfer.active && !hadPendingTransfer)
        fail("trade_pending_context_changed", "the staged transfer belongs to a different world or trade view");

    bool rollbackConfirmed = false;
    int rollbackEngineResult = 0;
    if (hadPendingTransfer) {
        oCNpc* npc = pendingTradeTransfer.npc;
        const bool sourceIsPlayer = pendingTradeTransfer.sourceIsPlayer;
        const int instanceId = pendingTradeTransfer.itemInstance;
        const std::string nameId = pendingTradeTransfer.nameId;
        const int amount = pendingTradeTransfer.amount;
        if (!npc || dialog->NpcLeft != npc || dialog->NpcRight != player)
            fail("trade_participants_changed", "trade participants changed before cancellation");

        const int playerItemCountNow = inventoryItemAmount(player, instanceId, nameId);
        const int npcItemCountNow = inventoryItemAmount(npc, instanceId, nameId);
        const int npcTradeItemCountNow = tradeContainerItemAmount(tradeSourceContainer(dialog, false), instanceId, nameId);
        const int playerGoldNow = std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));
        if (playerItemCountNow != pendingTradeTransfer.playerItemCountAfterTransfer ||
            npcItemCountNow != pendingTradeTransfer.npcItemCountAfterTransfer ||
            npcTradeItemCountNow != pendingTradeTransfer.npcTradeItemCountAfterTransfer ||
            playerGoldNow != pendingTradeTransfer.playerGoldAfterTransfer)
            fail("trade_rollback_conflict", "the trade state changed after staging; refusing to reverse an unexpected state");

        const bool rollbackSourceIsPlayer = !sourceIsPlayer;
        oCItemContainer* rollbackContainer = tradeSourceContainer(dialog, rollbackSourceIsPlayer);
        zCViewDialog* rollbackView = tradeSourceView(dialog, rollbackSourceIsPlayer);
        zCListSort<oCItem>* node = rollbackContainer ? rollbackContainer->GetContents() : nullptr;
        oCItem* rollbackItem = nullptr;
        int rollbackRow = 0;
        int currentRow = 0;
        for (int count = 0; node && count < 4096; ++count, node = node->next) {
            oCItem* item = node->data;
            if (!item) continue;
            const bool nameMatches = nameId.empty() || transcode(item->nameID.ToChar(), 1250, CP_UTF8) == nameId;
            if (item->instanz == instanceId && nameMatches && item->amount >= amount) {
                rollbackItem = item;
                rollbackRow = currentRow;
                break;
            }
            ++currentRow;
        }
        if (!rollbackItem || !rollbackView)
            fail("trade_rollback_item_unavailable", "the engine trade container cannot supply the staged item for rollback");

        dialog->OnSection(rollbackSourceIsPlayer ? oCViewDialogTrade::TRADE_SECTION_RIGHT_INVENTORY :
            oCViewDialogTrade::TRADE_SECTION_LEFT_INVENTORY);
        rollbackContainer->selectedItem = rollbackRow;
        oCItem* currentSelection = rollbackSourceIsPlayer
            ? static_cast<oCViewDialogInventory*>(rollbackView)->GetSelectedItem()
            : static_cast<oCViewDialogStealContainer*>(rollbackView)->GetSelectedItem();
        if (currentSelection != rollbackItem)
            fail("trade_rollback_selection_failed", "the engine trade view could not select the staged item for rollback");

        const int rollbackUnitValue = sourceIsPlayer ? std::max(0, rollbackItem->GetValue()) : 0;
        rollbackEngineResult = rollbackSourceIsPlayer
            ? dialog->OnTransferLeft(static_cast<short>(amount))
            : dialog->OnTransferRight(static_cast<short>(amount));
        // Reversing a sale can require buying the item back at the higher
        // purchase price. The engine may report success without moving it
        // when the player has insufficient gold. Fund only this rollback,
        // and restore the recorded balance after the reverse transfer.
        if (sourceIsPlayer &&
            inventoryItemAmount(player, instanceId, nameId) == playerItemCountNow &&
            inventoryItemAmount(npc, instanceId, nameId) == npcItemCountNow &&
            tradeContainerItemAmount(tradeSourceContainer(dialog, false), instanceId, nameId) == npcTradeItemCountNow &&
            std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance())) == playerGoldNow) {
            const long long cost = static_cast<long long>(rollbackUnitValue) * amount;
            const int currency = oCItemContainer::GetCurrencyInstance();
            if (cost > playerGoldNow && cost <= 1000000) {
                const int funding = static_cast<int>(cost) - playerGoldNow;
                player->PutInInv(currency, funding);
                const int fundedGold = std::max(0, player->inventory2.GetAmount(currency));
                if (fundedGold == playerGoldNow + funding) {
                    rollbackEngineResult = dialog->OnTransferRight(static_cast<short>(amount));
                }
                // Remove the temporary funding if the retry did not move
                // the item. Otherwise the normal balance restoration below
                // applies after verifying both inventories.
                const int playerCount = inventoryItemAmount(player, instanceId, nameId);
                const int npcCount = inventoryItemAmount(npc, instanceId, nameId);
                const int tradeCount = tradeContainerItemAmount(tradeSourceContainer(dialog, false), instanceId, nameId);
                if (playerCount == playerItemCountNow && npcCount == npcItemCountNow && tradeCount == npcTradeItemCountNow) {
                    const int gold = std::max(0, player->inventory2.GetAmount(currency));
                    if (gold > playerGoldNow) player->RemoveFromInv(currency, gold - playerGoldNow);
                    else if (gold < playerGoldNow) player->PutInInv(currency, playerGoldNow - gold);
                } else if (playerCount != pendingTradeTransfer.playerItemCountBefore ||
                           npcCount != pendingTradeTransfer.npcItemCountBefore ||
                           tradeCount != pendingTradeTransfer.npcTradeItemCountBefore) {
                    // A partial engine transfer cannot be treated as a full
                    // rollback. Remove any remaining temporary funding.
                    const int gold = std::max(0, player->inventory2.GetAmount(currency));
                    if (gold > 0) player->RemoveFromInv(currency, std::min(gold, funding));
                }
            }
        }
        if (rollbackEngineResult == 0)
            fail("trade_rollback_rejected", "the engine trade view rejected the reverse transfer");

        const int playerItemCountAfter = inventoryItemAmount(player, instanceId, nameId);
        const int npcItemCountAfter = inventoryItemAmount(npc, instanceId, nameId);
        const int npcTradeItemCountAfter = tradeContainerItemAmount(tradeSourceContainer(dialog, false), instanceId, nameId);
        int playerGoldAfter = std::max(0, player->inventory2.GetAmount(oCItemContainer::GetCurrencyInstance()));
        // A reverse trade uses the engine's selling price, which can differ
        // from the original buying price. Restore the recorded gold only
        // after the item and both inventories have been restored.
        const bool itemsRestored = playerItemCountAfter == pendingTradeTransfer.playerItemCountBefore &&
            npcItemCountAfter == pendingTradeTransfer.npcItemCountBefore &&
            npcTradeItemCountAfter == pendingTradeTransfer.npcTradeItemCountBefore;
        if (itemsRestored && playerGoldAfter != pendingTradeTransfer.playerGoldBefore) {
            const int currency = oCItemContainer::GetCurrencyInstance();
            const int goldBefore = pendingTradeTransfer.playerGoldBefore;
            if (playerGoldAfter < goldBefore) player->PutInInv(currency, goldBefore - playerGoldAfter);
            else player->RemoveFromInv(currency, playerGoldAfter - goldBefore);
            playerGoldAfter = std::max(0, player->inventory2.GetAmount(currency));
        }
        rollbackConfirmed = playerItemCountAfter == pendingTradeTransfer.playerItemCountBefore &&
            npcItemCountAfter == pendingTradeTransfer.npcItemCountBefore &&
            npcTradeItemCountAfter == pendingTradeTransfer.npcTradeItemCountBefore &&
            playerGoldAfter == pendingTradeTransfer.playerGoldBefore;
        const bool noRollbackStateChange = playerItemCountAfter == pendingTradeTransfer.playerItemCountAfterTransfer &&
            npcItemCountAfter == pendingTradeTransfer.npcItemCountAfterTransfer &&
            npcTradeItemCountAfter == pendingTradeTransfer.npcTradeItemCountAfterTransfer &&
            playerGoldAfter == pendingTradeTransfer.playerGoldAfterTransfer;
        appendRuntimeEvent("trade.transfer_rollback", {{"instance_id", instanceId}, {"name_id", nameId},
            {"amount", amount}, {"engine_result", rollbackEngineResult}, {"confirmed", rollbackConfirmed},
            {"no_state_change", noRollbackStateChange},
            {"player_item_count_before", pendingTradeTransfer.playerItemCountBefore},
            {"player_item_count_after", playerItemCountAfter},
            {"npc_item_count_before", pendingTradeTransfer.npcItemCountBefore},
            {"npc_item_count_after", npcItemCountAfter},
            {"npc_trade_item_count_before", pendingTradeTransfer.npcTradeItemCountBefore},
            {"npc_trade_item_count_after", npcTradeItemCountAfter},
            {"player_gold_before", pendingTradeTransfer.playerGoldBefore}, {"player_gold_after", playerGoldAfter}});
        if (!rollbackConfirmed) {
            if (!noRollbackStateChange) pendingTradeTransfer = PendingTradeTransfer{};
            fail(noRollbackStateChange ? "trade_rollback_unavailable" : "trade_rollback_unconfirmed",
                noRollbackStateChange
                    ? "the engine accepted the reverse input but did not change the recorded trade state; the staged transfer remains pending"
                    : "the reverse transfer was accepted but did not restore the recorded items and gold");
        }
        pendingTradeTransfer = PendingTradeTransfer{};
    }

    const int engineResult = dialog->OnKeyEsc();
    const bool tradeActiveAfter = manager->Mode == oCInformationManager::INFO_MGR_MODE_TRADE && manager->DlgTrade;
    appendRuntimeEvent("trade.cancelled", {{"engine_result", engineResult},
        {"had_pending_transfer", hadPendingTransfer}, {"rollback_confirmed", rollbackConfirmed},
        {"trade_active_after", tradeActiveAfter}});
    return {{"ok", true}, {"status", rollbackConfirmed ? "rolled_back" : "cancel_requested"},
        {"engine_result", engineResult}, {"rollback_engine_result", rollbackEngineResult},
        {"rollback_confirmed", rollbackConfirmed},
        {"had_pending_transfer", hadPendingTransfer}, {"trade_active_after", tradeActiveAfter},
        {"input_released", true}};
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
    return {{"ok", true}, {"recording", runtimeEventRecording},
            {"combat_trace_enabled", runtimeHumanCombatTraceEnabled}, {"after_id", after},
            {"oldest_event_id", oldest}, {"latest_event_id", latest},
            {"capacity", runtimeEventCapacity}, {"dropped_total", runtimeEventsDropped},
            {"overflow", after != std::numeric_limits<std::uint64_t>::max() && oldest > after + 1},
            {"events", std::move(rows)}};
}

json dialogueHistoryResponse(const json& request) {
    return eventsReadResponse(request, true);
}

json eventsStartResponse(const json& request) {
    if (request.contains("combat_trace") && !request["combat_trace"].is_boolean())
        fail("invalid_request", "combat_trace must be a boolean");
    if (request.contains("capacity")) {
        const int requested = boundedRequestInt(request, "capacity", static_cast<int>(runtimeEventCapacity),
            static_cast<int>(kMinimumRuntimeEventCapacity), static_cast<int>(kMaximumRuntimeEventCapacity));
        runtimeEventCapacity = static_cast<size_t>(requested);
        while (runtimeEvents.size() > runtimeEventCapacity) {
            runtimeEvents.pop_front();
            ++runtimeEventsDropped;
        }
    }
    runtimeEventRecording = true;
    runtimeHumanCombatTraceEnabled = request.value("combat_trace", false);
    resetHumanCombatTraceBaseline();
    npcAiObservationSnapshots.clear();
    npcAiObservationOrder.clear();
    journalObservationSnapshots.clear();
    journalObservationOrder.clear();
    lastLifecycleSample.initialized = false;
    return {{"ok", true}, {"recording", true}, {"cursor", nextRuntimeEventId - 1},
        {"combat_trace_enabled", runtimeHumanCombatTraceEnabled},
        {"capacity", runtimeEventCapacity}, {"dropped_total", runtimeEventsDropped},
        {"capture_modes", json::array({"engine_hook", "engine_frame_observation",
            "controller_action_submission", "periodic_state_observation", "api_submission",
            "result_observation", "plugin_observation"})},
        {"supported_categories", json::array({"runtime", "world", "player_health", "menu", "pause",
            "save_load", "dialogue", "trade", "combat_damage", "combat_action_submission",
            "inventory_change_sampled", "equipment_change_sampled", "item_drop_submission", "npc_ai_observation",
            "journal_observation", "script_observation", "vob_interaction", "interaction_object_observation", "trigger_mover_observation",
            "human_combat_trace"})}};
}

json eventsStopResponse() {
    runtimeEventRecording = false;
    runtimeHumanCombatTraceEnabled = false;
    resetHumanCombatTraceBaseline();
    npcAiObservationSnapshots.clear();
    npcAiObservationOrder.clear();
    journalObservationSnapshots.clear();
    journalObservationOrder.clear();
    return {{"ok", true}, {"recording", false}, {"combat_trace_enabled", false},
        {"latest_event_id", nextRuntimeEventId - 1},
        {"capacity", runtimeEventCapacity}, {"dropped_total", runtimeEventsDropped}};
}

std::deque<json> testSetupLedger;
std::uint64_t nextTestSetupId = 1;

json testSetupLedgerJson() {
    json rows = json::array();
    for (const json& row : testSetupLedger) rows.push_back(row);
    return rows;
}

// Undo information is stored in the ledger row as "undo"; restore applies it newest-first.
// Only conditions that the engine API can set back are undone; everything else is reported as irreversible.
oCItem* testSetupInvItem(oCNpc* player, const std::string& instance) {
    return player->IsInInv(zSTRING(instance.c_str()), 1);
}

int testSetupInvAmount(oCNpc* player, const std::string& instance) {
    if (!player || !parser) return 0;
    const int instanceId = parser->GetIndex(zSTRING(instance.c_str()));
    if (instanceId < 0) return 0;
    if (player->inventory2.GetNumItemsInPackString() > 0) player->inventory2.UnpackAllItems();
    // Non-stackable items can occupy multiple nodes with the same instance ID.
    long long amount = 0;
    zCListSort<oCItem>* node = &player->inventory2.inventory;
    for (int count = 0; node && count < 4096; ++count, node = node->next) {
        if (node->data && node->data->instanz == instanceId)
            amount += std::max(0, node->data->amount);
    }
    if (node || amount > std::numeric_limits<int>::max())
        fail("inventory_scan_limit", "inventory amount could not be counted safely");
    return static_cast<int>(amount);
}

devbridge::gameplay::StackRemoval testSetupRemoveItems(oCNpc* player, const std::string& instance, int amount) {
    const int instanceId = parser ? parser->GetIndex(zSTRING(instance.c_str())) : -1;
    if (instanceId < 0) fail("configured_symbol_missing", "item instance was not found");
    // The engine protects equipped items. Check availability before changing
    // anything, and select an unequipped object even when the first match is active.
    int available = 0;
    zCListSort<oCItem>* scan = &player->inventory2.inventory;
    for (int count = 0; scan && count < 4096; ++count, scan = scan->next) {
        oCItem* item = scan->data;
        if (item && item->instanz == instanceId && !(item->flags & ITM_FLAG_ACTIVE))
            available += std::min(std::max(0, item->amount), amount - available);
        if (available == amount) break;
    }
    if (available < amount)
        fail("item_equipped_conflict", "unequip the item before removing the requested amount");
    // The amount is counted after every entry, so a refusal half-way is reported and not lost.
    oCItem* selected = nullptr;
    return devbridge::gameplay::removeStacks(amount,
        [&] { try { return testSetupInvAmount(player, instance); } catch (const BridgeError&) { return -1; } },
        [&] {
            selected = nullptr;
            zCListSort<oCItem>* node = &player->inventory2.inventory;
            for (int count = 0; node && count < 4096; ++count, node = node->next)
                if (node->data && node->data->instanz == instanceId && node->data->amount > 0 &&
                    !(node->data->flags & ITM_FLAG_ACTIVE)) { selected = node->data; break; }
            return selected ? selected->amount : 0;
        },
        [&](int take) { player->RemoveFromInv(selected, take); });
}

// A change that the engine applied only in part is kept in the ledger without undo data.
// Repeating or reversing it blindly could duplicate or destroy items, so test_setup stays
// closed until the baseline save is loaded.
json testSetupUncertainChange(json record, const char* code, const std::string& message) {
    record["state"] = "uncertain";
    record["confirmed"] = false;
    record["requires_baseline_restore"] = true;
    record["world_generation"] = vobHandleRegistry.worldGeneration;
    record.erase("undo");
    testSetupLedger.push_back(record);
    ++nextTestSetupId;
    appendRuntimeEvent("testsetup.uncertain", record);
    record["ok"] = false;
    record["error_code"] = code;
    record["error"] = message;
    record["test_setup"] = true;
    record["natural_gameplay"] = false;
    return record;
}

bool testSetupHasUncertainChange() {
    return std::any_of(testSetupLedger.begin(), testSetupLedger.end(), [](const json& row) {
        return row.value("state", std::string{}) == "uncertain" &&
            row.value("world_generation", std::uint64_t{0}) == vobHandleRegistry.worldGeneration;
    });
}

int testSetupInsertItem(oCNpc* player, const std::string& instance, int amount, bool& fallback) {
    const int before = testSetupInvAmount(player, instance);
    oCItem* item = player->PutInInv(zSTRING(instance.c_str()), amount);
    if (!item) fail("item_creation_failed", "the engine did not create the item");
    int after = testSetupInvAmount(player, instance);
    if (before == 0 && after == 0 && amount == 1) {
        player->PutInInv(item);
        after = testSetupInvAmount(player, instance);
        fallback = true;
    }
    return after;
}

zCPar_Symbol* testSetupItemSymbol(const std::string& instance) {
    if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
    if (!validSymbolName(instance)) fail("invalid_request", "instance must be a printable ASCII Daedalus symbol name");
    const int index = parser->GetIndex(zSTRING(instance.c_str()));
    zCPar_Symbol* symbol = index >= 0 ? parser->GetSymbol(index) : nullptr;
    if (!symbol) fail("configured_symbol_missing", "item instance was not found");
    // An instance may derive from a prototype that derives from C_ITEM: walk the parent chain (bounded).
    bool derivesFromItem = false;
    int depth = 0;
    for (zCPar_Symbol* parent = symbol->parent; parent && depth < 8; parent = parent->parent, ++depth) {
        if (_stricmp(parent->name.ToChar(), "C_ITEM") == 0) { derivesFromItem = true; break; }
    }
    if (symbol->type != zPAR_TYPE_INSTANCE || !derivesFromItem)
        fail("invalid_request", "instance is not a C_ITEM instance");
    return symbol;
}

zCPar_Symbol* testSetupAllowedSymbol(const BridgeSettings& settings, const std::string& name, int elementIndex, int type) {
    const auto identifierStart = [](unsigned char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
    };
    const auto identifierPart = [&](unsigned char c) { return identifierStart(c) || (c >= '0' && c <= '9'); };
    if (name.empty() || !identifierStart(static_cast<unsigned char>(name.front())) ||
        !std::all_of(name.begin(), name.end(), identifierPart))
        fail("invalid_request", "only global Daedalus identifiers can be set");
    if (std::find(settings.testSetupSymbols.begin(), settings.testSetupSymbols.end(), name) == settings.testSetupSymbols.end())
        fail("symbol_not_allowed", "symbol is not listed in test_setup_symbols in the local configuration");
    if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
    const int index = parser->GetIndex(zSTRING(name.c_str()));
    zCPar_Symbol* symbol = index >= 0 ? parser->GetSymbol(index) : nullptr;
    if (!symbol) fail("configured_symbol_missing", "symbol was not found");
    if (symbol->type != type || symbol->parent || (symbol->flags & (zPAR_FLAG_CONST | zPAR_FLAG_CLASSVAR)) != 0)
        fail("invalid_request", "only matching non-const global Daedalus variables can be set");
    if (elementIndex < 0 && symbol->ele != 1)
        fail("invalid_request", "array variables require an explicit element_index");
    if (elementIndex >= 0 && (elementIndex >= symbol->ele || elementIndex >= 4096))
        fail("invalid_request", "element_index is outside the supported symbol range");
    return symbol;
}

zCPar_Symbol* testSetupAllowedIntSymbol(const BridgeSettings& settings, const std::string& name, int elementIndex = -1) {
    return testSetupAllowedSymbol(settings, name, elementIndex, zPAR_TYPE_INT);
}

oCMobContainer* testSetupChest(const json& holder);
void testSetupFillChest(const json& request, oCMobContainer* chest, json& record);
bool testSetupEmptyChest(const json& undo);
oCNpc* testSetupUndoSubject(const json& undo, oCNpc* player);
oCNpc* testSetupSubject(const json& request, zCWorld* world, oCNpc* player);
void testSetupAttitude(const json& request, oCNpc* npc, oCNpc* player, json& record);
void testSetupRemoveNpc(const json& request, oCNpc* npc, oCNpc* player, json& record);
void testSetupWeather(const json& request, zCWorld* world, json& record);
zCSkyControler_Outdoor* outdoorSky(zCWorld* world);

json testSetupRestore(oCNpc* hero) {
    json restored = json::array(), irreversible = json::array(), stale = json::array();
    for (auto it = testSetupLedger.rbegin(); it != testSetupLedger.rend(); ++it) {
        json& row = *it;
        if (row.value("restored", false) || !row.contains("undo")) {
            if (!row.contains("undo") && !row.value("restored", false)) irreversible.push_back(row["setup_id"]);
            continue;
        }
        // Rows from another world / loaded save must never be applied to the current one (audit A1 P2).
        if (row.value("world_generation", std::uint64_t{0}) != vobHandleRegistry.worldGeneration) {
            row["restored"] = false;
            row["restore_skipped"] = "world_changed";
            stale.push_back(row["setup_id"]);
            continue;
        }
        const json& undo = row["undo"];
        const std::string kind = undo.value("kind", std::string{});
        bool ok = false;
        try {
        oCNpc* const player = kind == "chest_item" ? hero : testSetupUndoSubject(undo, hero);
        if (kind == "chest_item") {
            ok = testSetupEmptyChest(undo);
        } else if (!player) fail("target_unavailable", "the changed character no longer exists");
        else if (kind == "attitude") {
            player->SetAttitude(undo.at("attitude").get<int>());
            player->SetTmpAttitude(undo.at("temporary").get<int>());
            ok = player->attitude == undo.at("attitude").get<int>() && player->tmp_attitude == undo.at("temporary").get<int>();
        } else if (kind == "weather") {
            if (zCSkyControler_Outdoor* sky = outdoorSky(currentWorld())) {
                sky->rainFX.timeStartRain = undo.at("start").get<float>();
                sky->rainFX.timeStopRain = undo.at("stop").get<float>();
                ok = true;
            }
        } else if (kind == "time") {
            oCWorldTimer* timer = ogame ? ogame->GetWorldTimer() : nullptr;
            if (timer) {
                timer->SetDay(undo.value("day", 0));
                timer->SetTime(undo.value("hour", 0), undo.value("minute", 0));
                ok = true;
            }
        } else if (kind == "attribute") {
            player->SetAttribute(undo.value("attribute_id", 0), undo.value("value", 0));
            ok = player->GetAttribute(undo.value("attribute_id", 0)) == undo.value("value", 0);
        } else if (kind == "talent") {
            const int id = undo.at("id").get<int>();
            player->SetTalentSkill(id, undo.at("skill").get<int>());
            player->SetTalentValue(id, undo.at("value").get<int>());
            ok = player->GetTalentSkill(id) == undo.at("skill").get<int>() &&
                 player->GetTalentValue(id) == undo.at("value").get<int>();
            if (undo.contains("hit_chance")) {
                const int index = talentHitChanceIndex(id);
                if (index < 0) ok = false;
                else {
                    player->SetHitChance(index, undo.at("hit_chance").get<int>());
                    ok = ok && player->GetHitChance(index) == undo.at("hit_chance").get<int>();
                }
            }
        } else if (kind == "progression") {
            player->level = undo.at("level").get<int>();
            player->experience_points = undo.at("experience_points").get<unsigned long>();
            player->experience_points_next_level = undo.at("experience_points_next_level").get<unsigned long>();
            player->learn_points = undo.at("learn_points").get<unsigned long>();
            ok = player->level == undo.at("level").get<int>() &&
                 player->experience_points == undo.at("experience_points").get<unsigned long>() &&
                 player->experience_points_next_level == undo.at("experience_points_next_level").get<unsigned long>() &&
                 player->learn_points == undo.at("learn_points").get<unsigned long>();
        } else if (kind == "remove_item") {
            const std::string instance = undo.value("instance", std::string{});
            const int amount = undo.value("amount", 0);
            const int before = testSetupInvAmount(player, instance);
            if (amount > 0 && (!undo.contains("expected_current") || before == undo.at("expected_current").get<int>())) {
                bool fallback = false;
                const int after = testSetupInsertItem(player, instance, amount, fallback);
                ok = after - before == amount;
            }
        } else if (kind == "give_item") {
            const std::string instance = undo.value("instance", std::string{});
            const int amount = undo.value("amount", 0);
            const int before = testSetupInvAmount(player, instance);
            if (amount > 0 && before >= amount &&
                (!undo.contains("expected_current") || before == undo.at("expected_current").get<int>())) {
                const auto removal = testSetupRemoveItems(player, instance, amount);
                ok = removal.complete();
                if (!ok && !removal.untouched()) {
                    // Half undone: neither the undo data nor the old amount is valid any more.
                    row["state"] = "uncertain";
                    row["requires_baseline_restore"] = true;
                    row["restore_error"] = "partial_removal: " + removal.reason;
                    row["amount_after"] = removal.after;
                    row.erase("undo");
                }
            }
        } else if (kind == "guild") {
            player->SetGuild(undo.at("guild").get<int>());
            player->SetTrueGuild(undo.at("true_guild").get<int>());
            ok = player->GetGuild() == undo.at("guild").get<int>() &&
                 player->GetTrueGuild() == undo.at("true_guild").get<int>();
        } else if (kind == "daedalus_float") {
            const int index = undo.value("element_index", -1);
            zCPar_Symbol* symbol = testSetupAllowedSymbol(bridgeSettings(), undo.at("symbol").get<std::string>(), index, zPAR_TYPE_FLOAT);
            const float value = undo.at("value").get<float>();
            symbol->SetValue(value, std::max(0, index));
            float now = 0; symbol->GetValue(now, std::max(0, index));
            ok = now == value;
        } else if (kind == "daedalus_string") {
            const int index = undo.value("element_index", -1);
            zCPar_Symbol* symbol = testSetupAllowedSymbol(bridgeSettings(), undo.at("symbol").get<std::string>(), index, zPAR_TYPE_STRING);
            const std::string encoded = transcode(undo.at("value").get<std::string>(), CP_UTF8, 1250);
            zSTRING value(encoded.c_str());
            symbol->SetValue(value, std::max(0, index));
            zSTRING now; symbol->GetValue(now, std::max(0, index));
            ok = encoded == now.ToChar();
        } else if (kind == "daedalus_int") {
            const int elementIndex = undo.value("element_index", -1);
            zCPar_Symbol* symbol = testSetupAllowedIntSymbol(bridgeSettings(), undo.value("symbol", std::string{}), elementIndex);
            const int index = std::max(0, elementIndex);
            symbol->SetValue(undo.value("value", 0), index);
            int now = 0; symbol->GetValue(now, index);
            ok = now == undo.value("value", 0);
        }
        } catch (const std::exception& error) {
            // One failing row (e.g. symbol no longer allowed) must not abandon the remaining undo steps.
            row["restore_error"] = safeErrorText(error.what());
            ok = false;
        } catch (...) {
            row["restore_error"] = "unknown";
            ok = false;
        }
        row["restored"] = ok;
        (ok ? restored : irreversible).push_back(row["setup_id"]);
    }
    // Successful entries are reported to the caller and removed so profiles can be reused.
    testSetupLedger.erase(std::remove_if(testSetupLedger.begin(), testSetupLedger.end(),
        [](const json& row) { return row.value("restored", false); }), testSetupLedger.end());
    return json{{"restored_setup_ids", restored}, {"not_restored_setup_ids", irreversible},
                {"skipped_world_changed_setup_ids", stale}};
}

json testSetupResponse(const json& request, zCWorld* world) {
    static const std::unordered_set<std::string> characterActions = {
        "set_attribute", "set_guild", "give_item", "remove_item", "set_attitude", "remove_npc"};
    const BridgeSettings& settings = bridgeSettings();
    if (!request.contains("action") || !request["action"].is_string())
        fail("invalid_request", "test_setup requires a supported action; use status to inspect the setup ledger");
    const std::string action = request["action"].get<std::string>();
    if (action == "status") {
        return {{"ok", true}, {"test_setup_enabled", settings.configValid && settings.allowTestSetup},
            {"ledger_size", testSetupLedger.size()}, {"ledger", testSetupLedgerJson()},
            {"allowed_daedalus_symbols", settings.testSetupSymbols},
            {"natural_gameplay_confirmed", false}};
    }
    if (!settings.configValid || !settings.allowTestSetup)
        fail("capability_disabled", "test setup is disabled in local configuration");
    if (pendingCombatController.active || pendingCombatAction.active || pendingPlayerControl.active ||
        pendingNpcInteraction.active || pendingVobInteraction.active || pendingDialogueAdvance.active)
        fail("controller_busy", "stop active controllers before changing test setup");
    // Changes made in a world that has been reloaded since are gone and need no undo.
    if (testSetupLedger.size() >= 128)
        testSetupLedger.erase(std::remove_if(testSetupLedger.begin(), testSetupLedger.end(), [](const json& row) {
            return row.value("world_generation", std::uint64_t{0}) != vobHandleRegistry.worldGeneration;
        }), testSetupLedger.end());
    if (action != "restore" && testSetupHasUncertainChange())
        fail("setup_state_uncertain", "an earlier change was applied only in part; load the baseline save before changing the setup again");
    if (action != "restore" && testSetupLedger.size() >= 128)
        fail("setup_ledger_full", "restore or reload the test world before applying more changes");
    if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame->GetSelfPlayerVob();
    if (!player || player->IsDead() || player->IsUnconscious()) fail("player_unavailable", "player is unavailable, dead, or unconscious");
    json record = {{"setup_id", nextTestSetupId}, {"action", action}, {"applied_at_unix_ms", unixTimeMs()}};
    // The changes of one character apply to the hero, or to the character named by vob_id.
    oCNpc* const hero = player;
    oCMobContainer* const chest = action == "give_item" ? testSetupChest(request) : nullptr;
    if (characterActions.contains(action) && !chest) player = testSetupSubject(request, world, hero);
    const bool otherCharacter = player != hero;
    if (otherCharacter) {
        record["vob_id"] = request["vob_id"];
        record["instance"] = transcode(player->GetInstanceName().ToChar(), 1250, CP_UTF8);
    }
    if (action == "set_time") {
        if (!request.contains("hour") || !request.contains("minute"))
            fail("invalid_request", "set_time requires hour (0-23) and minute (0-59); day is optional");
        const int hour = boundedRequestInt(request, "hour", 0, 0, 23);
        const int minute = boundedRequestInt(request, "minute", 0, 0, 59);
        const int day = boundedRequestInt(request, "day", -1, -1, 100000);
        oCWorldTimer* timer = ogame->GetWorldTimer();
        if (!timer) fail("timer_unavailable", "world timer is unavailable");
        int hourBefore = 0, minuteBefore = 0;
        timer->GetTime(hourBefore, minuteBefore);
        const int dayBefore = timer->GetDay();
        if (day >= 0) timer->SetDay(day);
        timer->SetTime(hour, minute);
        int hourAfter = 0, minuteAfter = 0;
        timer->GetTime(hourAfter, minuteAfter);
        record["before"] = {{"day", dayBefore}, {"hour", hourBefore}, {"minute", minuteBefore}};
        record["after"] = {{"day", timer->GetDay()}, {"hour", hourAfter}, {"minute", minuteAfter}};
        record["note"] = "NPC routines react on later timer ticks; confirm with npc_inspect or monitor";
        record["undo"] = {{"kind", "time"}, {"day", dayBefore}, {"hour", hourBefore}, {"minute", minuteBefore}};
    } else if (action == "set_attribute") {
        static const std::pair<const char*, int> attributes[] = {
            {"hitpoints", NPC_ATR_HITPOINTS}, {"hitpoints_max", NPC_ATR_HITPOINTSMAX}, {"mana", NPC_ATR_MANA},
            {"mana_max", NPC_ATR_MANAMAX}, {"strength", NPC_ATR_STRENGTH}, {"dexterity", NPC_ATR_DEXTERITY}};
        const std::string name = request.value("attribute", std::string{});
        int attributeId = -1;
        for (const auto& entry : attributes) if (name == entry.first) attributeId = entry.second;
        if (attributeId < 0)
            fail("invalid_request", "attribute must be hitpoints, hitpoints_max, mana, mana_max, strength, or dexterity");
        if (!request.contains("value")) fail("invalid_request", "set_attribute requires value");
        const int value = boundedRequestInt(request, "value", 0, (name == "hitpoints" || name == "hitpoints_max") ? 1 : 0, 100000);
        const int before = player->GetAttribute(attributeId);
        player->SetAttribute(attributeId, value);
        record["attribute"] = name;
        record["before"] = before;
        record["after"] = player->GetAttribute(attributeId);
        record["target"] = otherCharacter ? "npc" : "player";
        record["confirmed"] = player->GetAttribute(attributeId) == value;
        record["undo"] = {{"kind", "attribute"}, {"attribute_id", attributeId}, {"value", before}};
    } else if (action == "set_progression") {
        const int level = boundedRequestInt(request, "level", player->level, 0, 1000);
        const int xp = boundedRequestInt(request, "experience_points", static_cast<int>(player->experience_points), 0, 1000000000);
        const int next = boundedRequestInt(request, "experience_points_next_level", static_cast<int>(player->experience_points_next_level), 0, 1000000000);
        const int lp = boundedRequestInt(request, "learn_points", static_cast<int>(player->learn_points), 0, 1000000);
        record["undo"] = {{"kind", "progression"}, {"level", player->level},
            {"experience_points", player->experience_points}, {"experience_points_next_level", player->experience_points_next_level},
            {"learn_points", player->learn_points}};
        player->level = level;
        player->experience_points = static_cast<unsigned long>(xp);
        player->experience_points_next_level = static_cast<unsigned long>(next);
        player->learn_points = static_cast<unsigned long>(lp);
        record["after"] = {{"level", player->level}, {"experience_points", player->experience_points},
            {"experience_points_next_level", player->experience_points_next_level}, {"learn_points", player->learn_points}};
    } else if (action == "set_talent") {
        static const std::pair<const char*, int> talents[] = {
            {"one_handed", oCNpcTalent::NPC_TAL_1H}, {"two_handed", oCNpcTalent::NPC_TAL_2H},
            {"bow", oCNpcTalent::NPC_TAL_BOW}, {"crossbow", oCNpcTalent::NPC_TAL_CROSSBOW},
            {"sneak", oCNpcTalent::NPC_TAL_SNEAK}, {"picklock", oCNpcTalent::NPC_TAL_PICKLOCK},
            {"smith", oCNpcTalent::NPC_TAL_SMITH}, {"alchemy", oCNpcTalent::NPC_TAL_ALCHEMY},
            {"mage", oCNpcTalent::NPC_TAL_MAGE},
            {"pickpocket", kTalentPickpocket}, {"runes", oCNpcTalent::NPC_TAL_RUNES},
            {"acrobat", oCNpcTalent::NPC_TAL_ACROBAT}, {"firemaster", oCNpcTalent::NPC_TAL_FIREMASTER},
            {"regenerate", oCNpcTalent::NPC_TAL_REGENERATE}, {"take_animal_trophy", oCNpcTalent::NPC_TAL_TAKEANIMALTROPHY},
            {"foreign_language", kTalentForeignLanguage}, {"wisp_detector", kTalentWispDetector}
        };
        const std::string name = request.value("talent", std::string{});
        int id = -1;
        for (const auto& entry : talents) if (name == entry.first) id = entry.second;
        if (id < 0 || !request.contains("skill") || !request.contains("value"))
            fail("invalid_request", "set_talent requires a known talent, skill and value");
        const int skill = boundedRequestInt(request, "skill", 0, 0, 6);
        const int value = boundedRequestInt(request, "value", 0, 0, 100);
        const int hitChanceIndex = talentHitChanceIndex(id);
        if (request.contains("hit_chance") && hitChanceIndex < 0)
            fail("invalid_request", "hit_chance is supported only for combat talents");
        const int hitChance = request.contains("hit_chance")
            ? boundedRequestInt(request, "hit_chance", 0, 0, 100) : -1;
        record["undo"] = {{"kind", "talent"}, {"id", id}, {"skill", player->GetTalentSkill(id)},
            {"value", player->GetTalentValue(id)}};
        if (hitChance >= 0) record["undo"]["hit_chance"] = player->GetHitChance(hitChanceIndex);
        player->SetTalentSkill(id, skill);
        player->SetTalentValue(id, value);
        if (hitChance >= 0) player->SetHitChance(hitChanceIndex, hitChance);
        record["talent"] = name;
        record["after"] = {{"skill", player->GetTalentSkill(id)}, {"value", player->GetTalentValue(id)}};
        record["confirmed"] = player->GetTalentSkill(id) == skill && player->GetTalentValue(id) == value;
        if (hitChance >= 0) {
            record["after"]["hit_chance"] = player->GetHitChance(hitChanceIndex);
            record["confirmed"] = record["confirmed"].get<bool>() && player->GetHitChance(hitChanceIndex) == hitChance;
        }
    } else if (action == "set_guild") {
        oCGuilds* guilds = ogame->GetGuilds();
        if (!guilds || guilds->size <= 0 || guilds->size > 256)
            fail("guilds_unavailable", "guild table is unavailable");
        if (!request.contains("guild")) fail("invalid_request", "set_guild requires a guild index");
        const int guild = boundedRequestInt(request, "guild", 0, 0, guilds->size - 1);
        record["undo"] = {{"kind", "guild"}, {"guild", player->GetGuild()}, {"true_guild", player->GetTrueGuild()}};
        player->SetGuild(guild);
        player->SetTrueGuild(guild);
        record["after"] = {{"guild", player->GetGuild()}, {"true_guild", player->GetTrueGuild()}};
        record["confirmed"] = player->GetGuild() == guild && player->GetTrueGuild() == guild;
    } else if (action == "set_attitude") {
        testSetupAttitude(request, player, hero, record);
    } else if (action == "remove_npc") {
        testSetupRemoveNpc(request, player, hero, record);
    } else if (action == "set_weather") {
        testSetupWeather(request, world, record);
    } else if (action == "spawn_npc") {
        if (!request.value("confirm_spawn", false))
            fail("confirmation_required", "spawn_npc requires confirm_spawn:true; reload the test world to undo");
        const std::string instance = request.value("instance", std::string{});
        const std::string waypoint = request.value("waypoint", std::string{});
        if (!parser || !validSymbolName(instance) || !validSymbolName(waypoint))
            fail("invalid_request", "spawn_npc requires valid instance and waypoint names");
        const int index = parser->GetIndex(zSTRING(instance.c_str()));
        zCPar_Symbol* symbol = index >= 0 ? parser->GetSymbol(index) : nullptr;
        bool isNpc = false;
        int depth = 0;
        for (zCPar_Symbol* parent = symbol ? symbol->parent : nullptr; parent && !isNpc && depth < 8; parent = parent->parent, ++depth) {
            if (_stricmp(parent->name.ToChar(), "C_NPC") == 0) isNpc = true;
        }
        // Instance variables have the same type as constructors. Passing one to SpawnNpc
        // can create an invalid NPC and crash the game during cleanup.
        if (!symbol || symbol->type != zPAR_TYPE_INSTANCE || !(symbol->flags & zPAR_FLAG_CONST) ||
            (symbol->flags & zPAR_FLAG_CLASSVAR) || !isNpc)
            fail("invalid_request", "instance must name a constant C_NPC instance definition, not an NPC variable");
        if (!world->wayNet || !world->wayNet->GetWaypoint(zSTRING(waypoint.c_str())))
            fail("waypoint_not_found", "spawn waypoint was not found");
        oCSpawnManager* manager = ogame->GetSpawnManager();
        if (!manager) fail("spawn_unavailable", "spawn manager is unavailable");
        oCNpc* npc = manager->SpawnNpc(index, zSTRING(waypoint.c_str()), 0.0f);
        if (!npc) fail("spawn_unconfirmed", "engine did not return a spawned NPC");
        record["instance"] = instance;
        record["waypoint"] = waypoint;
        record["note"] = "Spawn may be queued by the engine; reload the test world to undo";
    } else if (action == "move_npc") {
        // Fixture support: an NPC that is known to walk, for follow and crossing tests.
        if (!request.value("confirm_move", false))
            fail("confirmation_required", "move_npc requires confirm_move:true; reload the test world to undo");
        const std::string waypoint = request.value("waypoint", std::string{});
        if (!validSymbolName(waypoint)) fail("invalid_request", "move_npc requires a valid waypoint name");
        zCWaypoint* destination = world->wayNet ? world->wayNet->GetWaypoint(zSTRING(waypoint.c_str())) : nullptr;
        if (!destination) fail("waypoint_not_found", "move waypoint was not found");
        zCVob* vob = requireVobHandle(request, world);
        if (!classIsOrDerives(vob, oCNpc::classDef) || vob == player)
            fail("invalid_target", "vob_id must identify an NPC other than the player");
        auto* npc = static_cast<oCNpc*>(vob);
        if (npc->IsDead() || npc->IsUnconscious()) fail("invalid_target", "NPC is dead or unconscious");
        zCEventManager* manager = npc->GetEM();
        if (!manager) fail("invalid_target", "NPC event manager is unavailable");
        npc->ClearEM();
        manager->OnMessage(zNEW(oCMsgMovement(oCMsgMovement::EV_GOROUTE, zSTRING(waypoint.c_str()))), npc);
        record["vob_id"] = request["vob_id"];
        record["waypoint"] = waypoint;
        record["from"] = vec(vobPosition(npc));
        record["confirmed"] = false;
        record["note"] = "Movement was submitted; verify the NPC position. Reload the test world to undo";
    } else if (chest) {
        testSetupFillChest(request, chest, record);
    } else if (action == "give_item") {
        const std::string instance = request.value("instance", std::string{});
        testSetupItemSymbol(instance);
        const int amount = boundedRequestInt(request, "amount", 1, 1, 1000);
        const int before = testSetupInvAmount(player, instance);
        bool fallback = false;
        int after = 0;
        try {
            after = testSetupInsertItem(player, instance, amount, fallback);
        } catch (const BridgeError& error) {
            if (error.code == "item_creation_failed") throw;   // the engine created nothing
            record["instance"] = instance;
            record["amount_requested"] = amount;
            record["amount_before"] = before;
            return testSetupUncertainChange(std::move(record), "item_addition_unconfirmed", error.what());
        }
        if (fallback) record["insertion_fallback_used"] = true;
        oCItem* item = testSetupInvItem(player, instance);
        const std::string itemName = item ? vobNameUtf8(item) : std::string{};
        record["instance"] = instance;
        record["amount_requested"] = amount;
        record["amount_before"] = before;
        record["amount_after"] = after;
        record["confirmed"] = after >= before && after - before == amount;
        record["item_name"] = itemName;
        record["target"] = otherCharacter ? "npc" : "player";
        if (after > before)
            record["undo"] = {{"kind", "give_item"}, {"instance", instance}, {"amount", after - before}, {"expected_current", after}};
        if (!record["confirmed"].get<bool>())
            record["note"] = "Inventory change was not fully observed; reload the baseline save if needed";
    } else if (action == "remove_item") {
        // Uses the engine's own inventory removal; the removed item is not dropped into the world.
        const std::string instance = request.value("instance", std::string{});
        testSetupItemSymbol(instance);
        const int amount = boundedRequestInt(request, "amount", 1, 1, 1000);
        const int before = testSetupInvAmount(player, instance);
        if (before < amount) fail("insufficient_items", "the player does not carry the requested amount");
        const auto removal = testSetupRemoveItems(player, instance, amount);
        if (!removal.complete()) {
            if (removal.untouched()) fail("item_removal_unconfirmed", "the engine did not remove the item; nothing changed");
            record["instance"] = instance;
            record["target"] = "player";
            record["amount_requested"] = amount;
            record["amount_before"] = removal.before;
            record["amount_after"] = removal.after >= 0 ? json(removal.after) : json(nullptr);
            record["amount_removed"] = removal.after >= 0 ? json(removal.removed()) : json(nullptr);
            record["partial_change"] = true;
            return testSetupUncertainChange(std::move(record), "item_removal_unconfirmed",
                "the engine removed only a part of the requested amount; load the baseline save");
        }
        const int after = removal.after;
        record["instance"] = instance;
        record["amount_removed"] = amount;
        record["amount_before"] = before;
        record["amount_after"] = after;
        record["target"] = otherCharacter ? "npc" : "player";
        record["undo"] = {{"kind", "remove_item"}, {"instance", instance}, {"amount", amount}, {"expected_current", after}};
        record["note"] = "restore creates a new item of the same instance, not the original object";
    } else if (action == "set_daedalus_float" || action == "set_daedalus_string") {
        const bool isFloat = action == "set_daedalus_float";
        const std::string name = request.value("symbol", std::string{});
        const int index = request.contains("element_index") ? boundedRequestInt(request, "element_index", 0, 0, 4095) : -1;
        zCPar_Symbol* symbol = testSetupAllowedSymbol(settings, name, index, isFloat ? zPAR_TYPE_FLOAT : zPAR_TYPE_STRING);
        if (!request.contains("value")) fail("invalid_request", "symbol write requires value");
        if (isFloat) {
            if (!request["value"].is_number()) fail("invalid_request", "value must be numeric");
            const double number = request["value"].get<double>();
            if (!std::isfinite(number) || std::abs(number) > 1000000000.0) fail("invalid_request", "float out of range");
            float before = 0; symbol->GetValue(before, std::max(0, index));
            const float value = static_cast<float>(number);
            symbol->SetValue(value, std::max(0, index));
            float after = 0; symbol->GetValue(after, std::max(0, index));
            record["before"] = before; record["after"] = after; record["confirmed"] = after == value;
            record["undo"] = {{"kind", "daedalus_float"}, {"symbol", name}, {"value", before}, {"element_index", index}};
        } else {
            if (!request["value"].is_string()) fail("invalid_request", "value must be a string");
            const std::string value = request["value"].get<std::string>();
            if (value.size() > 1024 || value.find('\0') != std::string::npos) fail("invalid_request", "string is too long or contains NUL");
            const std::string encoded = transcode(value, CP_UTF8, 1250);
            zSTRING before; symbol->GetValue(before, std::max(0, index));
            const std::string previous = transcode(before.ToChar(), 1250, CP_UTF8);
            zSTRING next(encoded.c_str()); symbol->SetValue(next, std::max(0, index));
            zSTRING after; symbol->GetValue(after, std::max(0, index));
            record["before"] = previous; record["after"] = transcode(after.ToChar(), 1250, CP_UTF8);
            record["confirmed"] = encoded == after.ToChar();
            record["undo"] = {{"kind", "daedalus_string"}, {"symbol", name}, {"value", previous}, {"element_index", index}};
        }
        record["symbol"] = name;
        record["note"] = "direct variable write does not execute dependent scripts";
    } else if (action == "set_daedalus_int") {
        const std::string name = request.value("symbol", std::string{});
        const int elementIndex = request.contains("element_index")
            ? boundedRequestInt(request, "element_index", 0, 0, 4095) : -1;
        zCPar_Symbol* symbol = testSetupAllowedIntSymbol(settings, name, elementIndex);
        if (!request.contains("value")) fail("invalid_request", "set_daedalus_int requires value");
        const int value = boundedRequestInt(request, "value", 0, -1000000000, 1000000000);
        const int index = std::max(0, elementIndex);
        int before = 0; symbol->GetValue(before, index);
        symbol->SetValue(value, index);
        int after = 0; symbol->GetValue(after, index);
        record["symbol"] = name;
        if (after != value) {
            record["before"] = before;
            record["after"] = after;
            if (after == before) fail("symbol_write_unconfirmed", "the variable did not take the requested value; nothing changed");
            return testSetupUncertainChange(std::move(record), "symbol_write_unconfirmed", "the variable took a different value than requested");
        }
        record["before"] = before;
        record["after"] = after;
        record["confirmed"] = true;
        if (elementIndex >= 0) record["element_index"] = elementIndex;
        record["undo"] = {{"kind", "daedalus_int"}, {"symbol", name}, {"value", before}, {"element_index", elementIndex}};
        record["note"] = "script variable written directly; scripts that already read it keep their own state";
    } else if (action == "restore") {
        json outcome = testSetupRestore(player);
        outcome["ok"] = true;
        outcome["test_setup"] = true;
        outcome["natural_gameplay"] = false;
        appendRuntimeEvent("testsetup.restored", outcome);
        return outcome;
    } else {
        fail("invalid_request", "unsupported test_setup action");
    }
    if (otherCharacter && record.contains("undo")) record["undo"]["vob_id"] = request["vob_id"];
    record["world_generation"] = vobHandleRegistry.worldGeneration;
    testSetupLedger.push_back(record);
    ++nextTestSetupId;
    appendRuntimeEvent("testsetup.applied", record);
    json result = record;
    result["ok"] = true;
    if (action == "give_item" && !record.value("confirmed", false)) {
        result["ok"] = false;
        result["error_code"] = "item_addition_unconfirmed";
        result["error"] = "The requested inventory change was not fully observed";
    }
    result["test_setup"] = true;
    result["natural_gameplay"] = false;
    return result;
}
