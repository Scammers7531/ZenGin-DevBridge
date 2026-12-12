// The portable body-state table must match the engine constants exactly.
static_assert(devbridge::gameplay::kBsStand == BS_STAND && devbridge::gameplay::kBsWalk == BS_WALK &&
    devbridge::gameplay::kBsSneak == BS_SNEAK && devbridge::gameplay::kBsRun == BS_RUN &&
    devbridge::gameplay::kBsSprint == BS_SPRINT && devbridge::gameplay::kBsSwim == BS_SWIM &&
    devbridge::gameplay::kBsCrawl == BS_CRAWL && devbridge::gameplay::kBsDive == BS_DIVE &&
    devbridge::gameplay::kBsJump == BS_JUMP && devbridge::gameplay::kBsClimb == BS_CLIMB &&
    devbridge::gameplay::kBsFall == BS_FALL && devbridge::gameplay::kBsSit == BS_SIT &&
    devbridge::gameplay::kBsLie == BS_LIE && devbridge::gameplay::kBsInventory == BS_INVENTORY &&
    devbridge::gameplay::kBsItemInteract == BS_ITEMINTERACT &&
    devbridge::gameplay::kBsMobInteract == BS_MOBINTERACT &&
    devbridge::gameplay::kBsMobInteractInterrupt == BS_MOBINTERACT_INTERRUPT &&
    devbridge::gameplay::kBsTakeItem == BS_TAKEITEM && devbridge::gameplay::kBsDropItem == BS_DROPITEM &&
    devbridge::gameplay::kBsThrowItem == BS_THROWITEM && devbridge::gameplay::kBsPickPocket == BS_PICKPOCKET &&
    devbridge::gameplay::kBsStumble == BS_STUMBLE && devbridge::gameplay::kBsUnconscious == BS_UNCONSCIOUS &&
    devbridge::gameplay::kBsDead == BS_DEAD && devbridge::gameplay::kBsAimNear == BS_AIMNEAR &&
    devbridge::gameplay::kBsAimFar == BS_AIMFAR && devbridge::gameplay::kBsHit == BS_HIT &&
    devbridge::gameplay::kBsParade == BS_PARADE && devbridge::gameplay::kBsCasting == BS_CASTING &&
    devbridge::gameplay::kBsPetrified == BS_PETRIFIED && devbridge::gameplay::kBsControlling == BS_CONTROLLING &&
    devbridge::gameplay::kBsMax == BS_MAX && devbridge::gameplay::kBsModHidden == BS_MOD_HIDDEN &&
    devbridge::gameplay::kBsModDrunk == BS_MOD_DRUNK && devbridge::gameplay::kBsModNuts == BS_MOD_NUTS &&
    devbridge::gameplay::kBsModBurning == BS_MOD_BURNING && devbridge::gameplay::kBsModControlled == BS_MOD_CONTROLLED &&
    devbridge::gameplay::kBsModTransformed == BS_MOD_TRANSFORMED &&
    devbridge::gameplay::kBsModControlling == BS_MOD_CONTROLLING &&
    devbridge::gameplay::kBsFlagInterruptable == BS_FLAG_INTERRUPTABLE &&
    devbridge::gameplay::kBsFlagFreeHands == BS_FLAG_FREEHANDS &&
    devbridge::gameplay::kBsOnlyState == BS_ONLY_STATE,
    "src/gameplay/BodyState.hpp is out of sync with BS_* constants");

json bodyStateJson(int rawId) {
    const devbridge::gameplay::BodyStateInfo info = devbridge::gameplay::describeBodyState(rawId);
    json modifiers = json::array();
    for (const std::string_view modifier : info.modifiers) modifiers.push_back(std::string(modifier));
    return {{"raw_id", info.rawId}, {"base_id", info.baseId}, {"name", std::string(info.name)},
        {"category", std::string(info.category)}, {"interruptable", info.interruptable},
        {"free_hands", info.freeHands}, {"modifiers", modifiers}};
}

struct PendingPlayerControl {
    // Opt-in route mode (player_walk_to with "route"): a RouteTracker follows the points and
    // reports off-route / stuck; the client decides on re-planning. No teleporting, ever.
    std::shared_ptr<devbridge::navigation::RouteTracker> routeTracker;
    std::vector<zVEC3> routePoints;
    bool routePassageScanTruncated = false;
    const void* routeWayNet = nullptr;          // identity of the WayNet the cached waypoint pointers belong to
    std::uint64_t routeWorldGeneration = 0;
    int routeNextIndex = 1;
    float routeOffRouteDistance = 0.0f;
    std::string routeStatus;
    json routeProbe = nullptr;
    // Optional plugin-side re-planning for route mode (player_walk_to "route" + "replan"): a portable
    // RouteSupervisor blocks the failed edge and plans from the nearest graph node. The graph is built
    // once per request; waypoint pointers are only valid while `world` is unchanged (checked every tick).
    std::shared_ptr<devbridge::navigation::RouteSupervisor> routeSupervisor;
    std::vector<zCWaypoint*> routeGraphWaypoints;
    std::vector<int> routeNodes;
    std::vector<std::string> routePassageVobIds;
    std::vector<devbridge::navigation::Passage> routePassages;
    json routeReplans = json::array();
    json routeBlockedPassage = nullptr;
    // Optional follow mode (player_walk_to "follow"): walks after a moving NPC with hysteresis.
    bool followActive = false;
    bool followHold = false;
    std::string followTargetId;
    zCVob* followTarget = nullptr;
    zVEC3 followLastPosition;
    bool followTargetPresent = true;
    std::uint64_t followNextCheckMs = 0;
    float followMinDistance = 250.0f;
    float followMaxDistance = 600.0f;
    std::shared_ptr<devbridge::navigation::FollowController> followController;
    // Experimental modifier directions (jump_forward, sneak_forward): the movement is only
    // reported as successful when the expected body state was actually observed.
    unsigned short secondaryInputKey = 0;
    std::string expectedBodyState;
    std::string modifierKeyName;
    int bodyStateBefore = -1;
    bool modifierEffectObserved = false;
    std::vector<int> observedBodyStates;
    bool active = false;
    bool walkTo = false;
    bool settling = false;
    bool inputStateSaved = false;
    bool headingBasedStrafe = false;
    bool orientationRestored = false;
    bool settlementSuccess = false;
    bool settlePositionValid = false;
    std::string direction;
    std::string id;
    std::string command;
    std::string settlementReason;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    unsigned short inputKey = 0;
    int savedInputState = 0;
    int savedSecondaryInputState = 0;
    int initialPlayerHealth = -1;
    std::uint64_t controlAiFrames = 0;
    std::uint64_t inputStateFrames = 0;
    std::uint64_t startMs = 0;
    std::uint64_t endMs = 0;
    std::uint64_t lastProgressMs = 0;
    std::uint64_t requestDeadlineMs = 0;
    std::uint64_t stallLimitMs = 0;
    std::uint64_t settleStartedMs = 0;
    std::uint64_t settleStableSinceMs = 0;
    std::uint64_t settleLastSampleMs = 0;
    float lastDistance = 0.0f;
    float tolerance = 0.0f;
    zVEC3 startPosition;
    zVEC3 targetPosition;
    zVEC3 settleStablePosition;
    zVEC3 originalHeading = zVEC3(0.0f, 0.0f, 1.0f);
    zVEC3 movementHeading = zVEC3(0.0f, 0.0f, 1.0f);
};
PendingPlayerControl pendingPlayerControl;

struct PendingDialogueAdvance {
    bool active = false;
    bool inputInjected = false;
    std::string operationId;
    std::string dialogueId;
    std::string textBefore;
    std::string textAtInput;
    std::string topicBefore;
    std::string topicAtInput;
    bool waitingForScriptBefore = false;
    bool waitingForScriptAtInput = false;
    bool waitingForSelectionBefore = false;
    bool waitingForSelectionAtInput = false;
    std::uint64_t dialogueSession = 0;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    std::uint64_t startedMs = 0;
    std::uint64_t resultDeadlineMs = 0;
    std::uint64_t controlAiFrames = 0;
    unsigned short inputKey = GAME_ACTION;
};
PendingDialogueAdvance pendingDialogueAdvance;

struct PendingNpcInteraction {
    bool active = false;
    bool inputInjected = false;
    std::string interactionId;
    std::string targetVobId;
    std::string targetName;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    oCNpc* target = nullptr;
    std::uint64_t startedMs = 0;
    std::uint64_t resultDeadlineMs = 0;
    std::uint64_t controlAiFrames = 0;
    unsigned short inputKey = GAME_ACTION;
};
PendingNpcInteraction pendingNpcInteraction;

struct PendingVobInteraction {
    bool active = false;
    bool inputInjected = false;
    std::string interactionId;
    std::string targetVobId;
    std::string targetName;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    oCMobInter* target = nullptr;
    std::uint64_t startedMs = 0;
    std::uint64_t resultDeadlineMs = 0;
    std::uint64_t controlAiFrames = 0;
    int initialMobState = -1;
    int initialMobStateTarget = -1;
    int initialPlayerBodyState = -1;
    int initialNpcCount = -1;
    oCMobInter* initialInteractMob = nullptr;
    zCVob* initialInUseVob = nullptr;
    unsigned short inputKey = GAME_ACTION;
};
PendingVobInteraction pendingVobInteraction;

struct PendingCombatAction {
    bool active = false;
    bool playerDefendingObserved = false;
    bool waitForIncomingAttack = false;
    bool attackWindowValidatedForInput = false;
    bool targetHostileAtInput = false;
    std::string id;
    std::string command;
    std::string targetVobId;
    std::string direction = "backward";
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    oCNpc* target = nullptr;
    unsigned short inputKey = 0;
    unsigned short secondaryInputKey = 0;
    int inputFramesRemaining = 0;
    int targetAttackMoveObserved = -1;
    int targetAttackMoveAtInput = -1;
    int lastAttackMoveRejected = -1;
    int attackWindowsMissed = 0;
    std::uint64_t controlAiFrames = 0;
    std::uint64_t submittedAtMs = 0;
    std::uint64_t deadlineMs = 0;
    std::uint64_t waitForAttackDeadlineMs = 0;
    std::uint64_t threatObservedAtMs = 0;
    std::uint64_t inputProcessedAtMs = 0;
    std::uint64_t damageEventIdBefore = 0;
    int playerHealthBefore = -1;
    int targetHealthBefore = -1;
    int weaponModeBefore = -1;
    float targetAttackDistanceObserved = -1.0f;
    float targetAttackDistanceAtInput = -1.0f;
    zVEC3 playerPositionBefore = zVEC3(0, 0, 0);
    bool playerPositionBeforeValid = false;
};
PendingCombatAction pendingCombatAction;

struct PendingCombatDodgeObservation {
    bool active = false;
    std::string id;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    zVEC3 playerPositionBefore = zVEC3(0, 0, 0);
    std::uint64_t damageEventIdBefore = 0;
    std::uint64_t deadlineMs = 0;
};
PendingCombatDodgeObservation pendingCombatDodgeObservation;

oCInformationManager* activeInformationManager();
bool dialogueIsActive(oCInformationManager* manager);
std::uint64_t observeDialogueSession(oCInformationManager* manager);
std::string dialogueTopicName(oCInformationManager* manager);
std::string dialogueViewText(oCInformationManager* manager);
void appendRuntimeEvent(const std::string& type, json details);
extern bool runtimeEventRecording;

struct PendingCombatController {
    bool active = false;
    std::string combatId;
    std::string requestId;
    std::string targetVobId;
    std::string previousFocusVobId;
    bool previousFocusWasNull = true;
    std::string previousEnemyVobId;
    bool previousEnemyWasNull = true;
    std::string stopCondition;
    zCWorld* world = nullptr;
    oCNpc* player = nullptr;
    oCNpc* target = nullptr;
    std::uint64_t startedAtMs = 0;
    std::uint64_t deadlineMs = 0;
    std::uint64_t nextActionAtMs = 0;
    std::uint64_t lastProgressAtMs = 0;
    std::uint64_t lastDamageEventId = 0;
    std::uint64_t controlAiFrames = 0;
    int initialPlayerHealth = -1;
    int lastPlayerHealth = -1;
    int initialTargetHealth = -1;
    int previousTargetsHpLoss = 0;   // HP removed from earlier targets before a retarget
    int lastTargetHealth = -1;
    int maxAttackAttempts = 0;
    int attackAttempts = 0;
    int blockAttempts = 0;
    int blockParryEffects = 0;
    int blockParryEffectsThisAttempt = 0;
    int lastBlockAttackAttemptCount = -1;
    int blockMessageSubmissions = 0;
    int blockMessageSubmissionsThisAttempt = 0;
    int blockDefendOverlaySubmissions = 0;
    int blockDefendOverlaySubmissionsThisAttempt = 0;
    int blockDefendOverlayCancellations = 0;
    int blockDefendOverlayCancellationsThisAttempt = 0;
    zCEventManager* blockQueuedMessageManager = nullptr;
    oCMsgAttack* blockQueuedMessage = nullptr;
    oCNpc* blockQueuedMessageTarget = nullptr;
    int blockQueuedMessageSubtype = 0;
    std::string blockQueuedMessageSource;
    int blockInputSubmissions = 0;
    int blockInputSubmissionsThisAttempt = 0;
    int blockDefendingObservations = 0;
    int blockInputFramesObserved = 0;
    int blockInputStateFrames = 0;
    bool blockInputStateSaved = false;
    int blockInputSavedState = 0;
    int blockDefendingFrames = 0;
    int blockIncomingAttackFramesWhileDefending = 0;
    int blockIncomingAttackFramesInGuardRange = 0;
    int blockPlayerFightMoveStart = -1;
    int blockPlayerFightMoveLast = -1;
    int blockParadeFightMoveFrames = 0;
    std::uint64_t blockWindowUntilMs = 0;
    std::uint64_t nextBlockMessageAtMs = 0;
    std::uint64_t blockTargetLastIncomingAttackAtMs = 0;
    int blockWindowDurationMs = 0;
    std::string blockWindowReleaseReason;
    std::uint64_t postAttackGuardAtMs = 0;
    int requiredHits = 1;
    int targetHits = 0;
    int minimumPlayerHealth = 1;
    int noProgressLimitMs = 12000;
    float lastDistance = 0.0f;
    unsigned short inputKey = 0;
    unsigned short secondaryInputKey = 0;
    int inputFramesRemaining = 0;
    std::string actionState = "starting";
    bool weaponDrawAttempted = false;
    bool blockAttemptPending = false;
    bool blockAttemptDefendingObserved = false;
    bool openingGuardWaitStarted = false;
    std::uint64_t openingGuardWaitUntilMs = 0;
    std::string blockAttemptTriggerPhase;
    std::string blockAttemptMessageSource;
    bool targetAiSampleValid = false;
    int targetAiFightMoveLast = -1;
    bool targetAiSelfMatchesLast = false;
    bool targetEnemyIsPlayerLast = false;
    bool targetHostileLast = false;
    // v0.4.5 adaptive tactics. Enabled only by combat_engage "tactics":"adaptive"; the legacy
    // controller path is unchanged when adaptive is false. Behaviour in Gothic II is unverified.
    bool adaptive = false;
    devbridge::combat::TacticalOptions tacticalOptions;
    std::string attackStyle = "forward";
    std::vector<std::string> extraTargetVobIds;
    std::uint64_t lastTargetSwitchAtMs = 0;
    std::uint64_t lastEffectiveBlockAtMs = 0;
    std::uint64_t lastDecisionEventAtMs = 0;
    devbridge::combat::DeadlockDetector deadlock{4000};
    devbridge::combat::CombatTelemetry telemetry{1500};
    int targetSwitches = 0;
    int comboStep = 0;
    int strafeSide = 1;
    int styleToggle = 0;
    int tacticalCombos = 0;
    int tacticalCounters = 0;
    int tacticalDodges = 0;
    int tacticalRetreats = 0;
    int tacticalStrafes = 0;
    int deadlockEscalations = 0;
    int lastDeadlockLevel = 0;
    std::string lastDecision;
    std::string lastDecisionReason;
    zVEC3 lastPlayerPosition;
    zVEC3 lastTargetPosition;
};
PendingCombatController pendingCombatController;
json lastCombatResult = nullptr;

zVEC3 vobPosition(zCVob* vob);
bool unitHorizontalDirection(const zVEC3& direction, zVEC3& unit);

void alignPlayerForCombatGuard(PendingCombatController& combat) {
    oCNpc* player = combat.player;
    oCNpc* target = combat.target;
    if (!player || !target) return;
    const zVEC3 playerPosition = vobPosition(player);
    const zVEC3 targetPosition = vobPosition(target);
    zVEC3 targetDirection;
    if (unitHorizontalDirection(
            zVEC3(targetPosition.n[0] - playerPosition.n[0], 0.0f,
                  targetPosition.n[2] - playerPosition.n[2]), targetDirection))
        player->SetHeadingAtWorld(targetDirection);
    else
        player->TurnToEnemy();
}

void recordResolvedNpcDamage(oCNpc* victim, int healthBefore, bool victimDefendingBeforeDamage,
                             int victimFightMoveBeforeDamage, int victimCanParadeAttackerBeforeDamage,
                             const oCNpc::oSDamageDescriptor& damage);
void recordCombatParadeEffect(oCAniCtrl_Human* animationController, oCNpc* attacker,
                              int playerHealthBefore, bool playerDefendingBefore,
                              int playerFightMoveBefore);
void recordPendingCombatActionCompletion();
void updatePendingCombatDodgeObservation(bool forceFinalize = false);
void processPendingCombatDodgeObservation();
void observeCombatTargetAiFrame(oCAIHuman* self, zCVob* vob, const char* framePhase);

void __fastcall BridgePlayerHumanDoAI(oCAIHuman* self, void* edx, zCVob* vob, int& result);
auto PlayerHumanDoAIHook = Union::CreateHook(
    SIGNATURE_OF(&oCAIHuman::DoAI), &BridgePlayerHumanDoAI, Union::HookType::Hook_Detours);

using NpcDamageHookProc = void(__fastcall*)(oCNpc*, void*, oCNpc::oSDamageDescriptor&);
void __fastcall BridgeNpcOnDamage(oCNpc* self, void* edx, oCNpc::oSDamageDescriptor& damage);
auto NpcOnDamageHook = Union::CreateHook(
    SIGNATURE_OF(static_cast<void(oCNpc::*)(oCNpc::oSDamageDescriptor&)>(&oCNpc::OnDamage)),
    &BridgeNpcOnDamage, Union::HookType::Hook_Detours);

using ParadeEffectsHookProc = void(__fastcall*)(oCAniCtrl_Human*, void*, oCNpc*);
void __fastcall BridgeStartParadeEffects(oCAniCtrl_Human* self, void* edx, oCNpc* attacker);
auto StartParadeEffectsHook = Union::CreateHook(
    SIGNATURE_OF(&oCAniCtrl_Human::StartParadeEffects),
    &BridgeStartParadeEffects, Union::HookType::Hook_Detours);

void holdCombatGuardInput(PendingCombatController& combat) {
    if (!zinput) return;
    if (!combat.blockInputStateSaved) {
        combat.blockInputSavedState = zinput->GetState(GAME_PARADE) > 0.0f ? 1 : 0;
        combat.blockInputStateSaved = true;
    }
    zinput->SetState(GAME_PARADE, 1);
    alignPlayerForCombatGuard(combat);
}

void restoreCombatGuardInput(PendingCombatController& combat) {
    if (!combat.blockInputStateSaved) return;
    if (zinput) zinput->SetState(GAME_PARADE, combat.blockInputSavedState);
    combat.blockInputStateSaved = false;
    combat.blockInputSavedState = 0;
}

void __fastcall BridgePlayerHumanDoAI(oCAIHuman* self, void* edx, zCVob* vob, int& result) {
    // Sample the selected enemy's AI before its current frame can resolve a hit.
    observeCombatTargetAiFrame(self, vob, "before_engine_ai");
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    const bool injectMovement = pendingPlayerControl.active && !pendingPlayerControl.settling &&
        !pendingPlayerControl.followHold &&
        !pendingDialogueAdvance.active && self && vob && player &&
        vob == player && player == pendingPlayerControl.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingPlayerControl.world && zinput;
    const bool injectInteraction = pendingNpcInteraction.active && !pendingNpcInteraction.inputInjected &&
        !pendingDialogueAdvance.active &&
        !injectMovement && self && vob && player && vob == player && player == pendingNpcInteraction.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingNpcInteraction.world && zinput;
    const bool injectVobInteraction = pendingVobInteraction.active && !pendingVobInteraction.inputInjected &&
        !pendingDialogueAdvance.active &&
        !injectMovement && !injectInteraction && self && vob && player && vob == player &&
        player == pendingVobInteraction.player && self == player->human_ai &&
        !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingVobInteraction.world && zinput;
    bool injectCombatAction = pendingCombatAction.active && pendingCombatAction.inputFramesRemaining > 0 &&
        !pendingDialogueAdvance.active &&
        !injectMovement && !injectInteraction && !injectVobInteraction && !pendingCombatController.active &&
        self && vob && player && vob == player && player == pendingCombatAction.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingCombatAction.world && zinput;
    bool injectDialogueAdvance = pendingDialogueAdvance.active && !pendingDialogueAdvance.inputInjected &&
        !pendingPlayerControl.active && !pendingNpcInteraction.active && !pendingVobInteraction.active &&
        !pendingCombatAction.active && !pendingCombatController.active &&
        self && vob && player && vob == player && player == pendingDialogueAdvance.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingDialogueAdvance.world && zinput;
    if (injectDialogueAdvance) {
        oCInformationManager* manager = activeInformationManager();
        injectDialogueAdvance = manager && dialogueIsActive(manager) && !manager->IsWaitingForSelection &&
            observeDialogueSession(manager) == pendingDialogueAdvance.dialogueSession &&
            dialogueTopicName(manager) == pendingDialogueAdvance.topicBefore &&
            (manager->IsWaitingForScript != 0) == pendingDialogueAdvance.waitingForScriptBefore;
        if (injectDialogueAdvance) {
            pendingDialogueAdvance.textAtInput = dialogueViewText(manager);
            pendingDialogueAdvance.topicAtInput = dialogueTopicName(manager);
            pendingDialogueAdvance.waitingForScriptAtInput = manager->IsWaitingForScript != 0;
            pendingDialogueAdvance.waitingForSelectionAtInput = manager->IsWaitingForSelection != 0;
        }
    }
    if (injectCombatAction && pendingCombatAction.waitForIncomingAttack &&
        !pendingCombatAction.attackWindowValidatedForInput) {
        zCVob* liveTarget = resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world);
        oCNpc* target = liveTarget && classIsOrDerives(liveTarget, oCNpc::classDef) ?
            static_cast<oCNpc*>(liveTarget) : nullptr;
        const int targetMove = target ? target->GetCurrentFightMove() : -1;
        const float targetDistance = target ? player->GetDistanceToVob(*target) : -1.0f;
        const bool targetHostile = target && target->enemy == player && target->IsHostile(player) != 0;
        const float maximumDistance = static_cast<float>(std::max(player->GetFightRange(), 100) + 50);
        const bool playerDamaged = player->GetAttribute(NPC_ATR_HITPOINTS) < pendingCombatAction.playerHealthBefore ||
            combatActionPlayerDamagedSinceSubmission(player, pendingCombatAction.damageEventIdBefore);
        const bool attackStillIncoming = target && !target->IsDead() && !target->IsUnconscious() && targetHostile &&
            isIncomingAttackFightMove(targetMove) && std::isfinite(targetDistance) &&
            targetDistance <= maximumDistance;
        if (playerDamaged || !target || !attackStillIncoming) {
            if (!playerDamaged && target) {
                pendingCombatAction.lastAttackMoveRejected = targetMove;
                ++pendingCombatAction.attackWindowsMissed;
            }
            pendingCombatAction.inputFramesRemaining = 0;
            injectCombatAction = false;
        } else {
            pendingCombatAction.targetAttackMoveAtInput = targetMove;
            pendingCombatAction.targetAttackDistanceAtInput = targetDistance;
            pendingCombatAction.targetHostileAtInput = targetHostile;
            pendingCombatAction.inputProcessedAtMs = unixTimeMs();
            pendingCombatAction.playerPositionBefore = vobPosition(player);
            pendingCombatAction.playerPositionBeforeValid = true;
            pendingCombatAction.attackWindowValidatedForInput = true;
        }
    } else if (injectCombatAction && pendingCombatAction.waitForIncomingAttack &&
        pendingCombatAction.attackWindowValidatedForInput &&
        (player->GetAttribute(NPC_ATR_HITPOINTS) < pendingCombatAction.playerHealthBefore ||
         combatActionPlayerDamagedSinceSubmission(player, pendingCombatAction.damageEventIdBefore))) {
        pendingCombatAction.inputFramesRemaining = 0;
        injectCombatAction = false;
    }
    const bool combatGuardInputWindowActive = pendingCombatController.active &&
        pendingCombatController.blockAttemptPending && pendingCombatController.blockWindowUntilMs != 0 &&
        unixTimeMs() < pendingCombatController.blockWindowUntilMs;
    const bool injectCombatController = pendingCombatController.active &&
        (pendingCombatController.inputFramesRemaining > 0 || combatGuardInputWindowActive) &&
        !pendingDialogueAdvance.active &&
        !injectMovement && !injectInteraction &&
        !injectVobInteraction && !injectCombatAction && self && vob && player && vob == player &&
        player == pendingCombatController.player && self == player->human_ai &&
        !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingCombatController.world && zinput;
    if (!injectMovement && !injectInteraction && !injectVobInteraction &&
        !injectCombatAction && !injectCombatController && !injectDialogueAdvance) {
        PlayerHumanDoAIHook(self, edx, vob, result);
        observeCombatTargetAiFrame(self, vob, "after_engine_ai");
        return;
    }

    const unsigned short inputKey = injectCombatController && combatGuardInputWindowActive ? GAME_PARADE :
        (injectDialogueAdvance ? pendingDialogueAdvance.inputKey : injectInteraction ? pendingNpcInteraction.inputKey :
        (injectVobInteraction ? pendingVobInteraction.inputKey : injectCombatAction ? pendingCombatAction.inputKey :
        injectCombatController ? pendingCombatController.inputKey : pendingPlayerControl.inputKey));
    const unsigned short secondaryInputKey = injectMovement ? pendingPlayerControl.secondaryInputKey :
        (injectCombatAction ? pendingCombatAction.secondaryInputKey :
        (injectCombatController ? pendingCombatController.secondaryInputKey : 0));
    const int savedState = zinput->GetState(inputKey) > 0.0f ? 1 : 0;
    const int savedSecondaryState = secondaryInputKey && zinput->GetState(secondaryInputKey) > 0.0f ? 1 : 0;
    const bool retainCombatGuardInput = injectCombatController && combatGuardInputWindowActive;
    if (retainCombatGuardInput) holdCombatGuardInput(pendingCombatController);
    if (injectCombatAction) {
        if (!pendingCombatAction.playerPositionBeforeValid) {
            pendingCombatAction.playerPositionBefore = vobPosition(player);
            pendingCombatAction.playerPositionBeforeValid = true;
        }
    }
    zinput->SetState(inputKey, 1);
    if (secondaryInputKey) zinput->SetState(secondaryInputKey, 1);
    if (injectMovement && pendingPlayerControl.walkTo) {
        const zVEC3 currentPosition = vobPosition(player);
        zVEC3 targetHeading;
        // In route mode the aim point is the next route point, not the final target (audit A1 P1).
        zVEC3 aimPoint = pendingPlayerControl.targetPosition;
        if (!pendingPlayerControl.routePoints.empty()) {
            const int last = static_cast<int>(pendingPlayerControl.routePoints.size()) - 1;
            aimPoint = pendingPlayerControl.routePoints[std::clamp(pendingPlayerControl.routeNextIndex, 0, last)];
        }
        if (unitHorizontalDirection(
                zVEC3(aimPoint.n[0] - currentPosition.n[0], 0.0f,
                      aimPoint.n[2] - currentPosition.n[2]), targetHeading)) {
            player->SetHeadingAtWorld(targetHeading);
        }
    }
    if (injectMovement) {
        ++pendingPlayerControl.controlAiFrames;
        if (zinput->GetState(inputKey) > 0.0f) ++pendingPlayerControl.inputStateFrames;
    }
    if (injectInteraction) ++pendingNpcInteraction.controlAiFrames;
    if (injectVobInteraction) ++pendingVobInteraction.controlAiFrames;
    if (injectDialogueAdvance) ++pendingDialogueAdvance.controlAiFrames;
    if (injectCombatAction) ++pendingCombatAction.controlAiFrames;
    if (injectCombatController) ++pendingCombatController.controlAiFrames;
    if (injectCombatController && combatGuardInputWindowActive) {
        ++pendingCombatController.blockInputSubmissions;
        ++pendingCombatController.blockInputSubmissionsThisAttempt;
        ++pendingCombatController.blockInputFramesObserved;
        if (zinput->GetState(inputKey) > 0.0f) ++pendingCombatController.blockInputStateFrames;
        const int fightMove = player->GetCurrentFightMove();
        if (pendingCombatController.blockPlayerFightMoveStart < 0)
            pendingCombatController.blockPlayerFightMoveStart = fightMove;
        pendingCombatController.blockPlayerFightMoveLast = fightMove;
        if (fightMove == oCNpc::NPC_FIGHTMOVE_PARADE)
            ++pendingCombatController.blockParadeFightMoveFrames;
    }
    struct InputRestore {
        zCInput* input;
        unsigned short primary;
        unsigned short secondary;
        int primaryState;
        int secondaryState;
        bool restorePrimary;
        ~InputRestore() {
            if (!input) return;
            if (restorePrimary) input->SetState(primary, primaryState);
            if (secondary) input->SetState(secondary, secondaryState);
        }
    } restore{zinput, inputKey, secondaryInputKey, savedState, savedSecondaryState,
        !retainCombatGuardInput};
    PlayerHumanDoAIHook(self, edx, vob, result);
    if (injectDialogueAdvance && restore.restorePrimary) {
        restore.input->SetState(restore.primary, restore.primaryState);
        restore.restorePrimary = false;
    }
    if (retainCombatGuardInput && pendingCombatController.active &&
        currentWorld() == pendingCombatController.world &&
        pendingCombatController.blockAttemptPending &&
        unixTimeMs() < pendingCombatController.blockWindowUntilMs)
        alignPlayerForCombatGuard(pendingCombatController);
    observeCombatTargetAiFrame(self, vob, "after_engine_ai");
    if (injectInteraction && pendingNpcInteraction.active)
        pendingNpcInteraction.inputInjected = true;
    if (injectVobInteraction && pendingVobInteraction.active)
        pendingVobInteraction.inputInjected = true;
    if (injectDialogueAdvance && pendingDialogueAdvance.active) {
        pendingDialogueAdvance.inputInjected = true;
        appendRuntimeEvent("dialogue.advance_input_dispatched", {
            {"operation_id", pendingDialogueAdvance.operationId},
            {"dialogue_id", pendingDialogueAdvance.dialogueId},
            {"dialogue_session", pendingDialogueAdvance.dialogueSession},
            {"input", "GAME_ACTION"}, {"advance_route", "player_human_ai"},
            {"control_ai_frames", pendingDialogueAdvance.controlAiFrames},
            {"text_at_input", pendingDialogueAdvance.textAtInput},
            {"topic_at_input", pendingDialogueAdvance.topicAtInput},
            {"waiting_for_script_at_input", pendingDialogueAdvance.waitingForScriptAtInput},
            {"waiting_for_selection_at_input", pendingDialogueAdvance.waitingForSelectionAtInput},
            {"input_released", true}, {"engine_handled", false}});
    }
    if (injectCombatAction && pendingCombatAction.active && pendingCombatAction.inputFramesRemaining > 0) {
        if (pendingCombatAction.command == "combat_block" && player->isDefending != 0)
            pendingCombatAction.playerDefendingObserved = true;
        --pendingCombatAction.inputFramesRemaining;
        if (pendingCombatAction.inputFramesRemaining == 0) recordPendingCombatActionCompletion();
    }
    if (injectCombatController && pendingCombatController.active && pendingCombatController.inputFramesRemaining > 0) {
        if (pendingCombatController.actionState == "block_attempt") {
            if (player->isDefending != 0) {
                pendingCombatController.blockAttemptDefendingObserved = true;
                ++pendingCombatController.blockDefendingFrames;
            }
        }
        --pendingCombatController.inputFramesRemaining;
    }
}

void __fastcall BridgeNpcOnDamage(oCNpc* self, void* edx, oCNpc::oSDamageDescriptor& damage) {
    const int healthBefore = self ? self->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    const bool victimDefendingBeforeDamage = self && self->isDefending != 0;
    const int victimFightMoveBeforeDamage = self ? self->GetCurrentFightMove() : -1;
    int victimCanParadeAttackerBeforeDamage = -1;
    if (self && damage.pNpcAttacker) {
        oCAniCtrl_Human* animationController = self->GetAnictrl();
        if (animationController)
            victimCanParadeAttackerBeforeDamage = animationController->CanParade(damage.pNpcAttacker);
    }
    NpcOnDamageHook(self, edx, damage);
    if (self) recordResolvedNpcDamage(self, healthBefore, victimDefendingBeforeDamage,
        victimFightMoveBeforeDamage, victimCanParadeAttackerBeforeDamage, damage);
}

void __fastcall BridgeStartParadeEffects(oCAniCtrl_Human* self, void* edx, oCNpc* attacker) {
    oCNpc* player = oCNpc::player;
    const bool playerController = player && player->GetAnictrl() == self;
    const int playerHealthBefore = playerController ? player->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    const bool playerDefendingBefore = playerController && player->isDefending != 0;
    const int playerFightMoveBefore = playerController ? player->GetCurrentFightMove() : -1;
    StartParadeEffectsHook(self, edx, attacker);
    if (playerController) recordCombatParadeEffect(self, attacker,
        playerHealthBefore, playerDefendingBefore, playerFightMoveBefore);
}

struct PendingScreenshot {
    bool active = false;
    std::string id;
    std::string filename;
};
PendingScreenshot pendingScreenshot;

struct PendingMonitor {
    // v0.6.0 target_type "daedalus": sampled global script variables (element 0).
    std::vector<std::string> daedalusSymbols;
    json daedalusLast = nullptr;
    bool stopOnChange = false;
    bool active = false;
    std::string id;
    std::string targetType;
    std::string targetName;
    std::string referenceName;
    zCWorld* world = nullptr;
    oCNpc* initialPlayer = nullptr;
    std::uint64_t startMs = 0;
    std::uint64_t endMs = 0;
    std::uint64_t nextSampleMs = 0;
    std::uint64_t requestDeadlineMs = 0;
    std::uint64_t stallLimitMs = 0;
    std::uint64_t lastProgressMs = 0;
    int intervalMs = 0;
    int maxSamples = 0;
    float lastMovedDistance = 0.0f;
    zVEC3 lastPosition;
    bool hasPosition = false;
    bool stalled = false;
    std::vector<json> samples;
    // target_type "performance": every distinct engine frame seen while the monitor runs.
    std::vector<double> perfFrameMs;
    unsigned long perfLastTotalTime = 0;
    bool perfSeenFrame = false;
    std::uint64_t perfLastCpu100ns = 0;
    std::uint64_t perfLastWallMs = 0;
    std::uint64_t perfWindowFrames = 0;
    double perfWindowMaxFrameMs = 0.0;
    std::vector<double> perfWorkingSet;
    std::vector<double> perfCpuPercent;
};
PendingMonitor pendingMonitor;

std::uint64_t processCpuTime100ns() {
    FILETIME created{}, exited{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return 0;
    const auto toU64 = [](const FILETIME& t) {
        return (static_cast<std::uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    return toU64(kernel) + toU64(user);
}

std::string vobNameUtf8(zCVob* vob) {
    return vob ? transcode(vob->GetObjectName().ToChar(), 1250, CP_UTF8) : std::string{};
}

struct VobHandleRegistry {
    std::uint64_t worldGeneration = 1;
    std::uint64_t nextHandle = 1;
    std::unordered_map<std::string, zCVob*> byId;
    std::unordered_map<zCVob*, std::string> byPointer;
    std::deque<std::string> insertionOrder;
};
VobHandleRegistry vobHandleRegistry;

void advanceVobHandleGeneration() {
    ++vobHandleRegistry.worldGeneration;
    if (vobHandleRegistry.worldGeneration == 0) vobHandleRegistry.worldGeneration = 1;
    vobHandleRegistry.nextHandle = 1;
    vobHandleRegistry.byId.clear();
    vobHandleRegistry.byPointer.clear();
    vobHandleRegistry.insertionOrder.clear();
}

std::string vobHandle(zCVob* vob) {
    if (!vob) return {};
    const auto existing = vobHandleRegistry.byPointer.find(vob);
    if (existing != vobHandleRegistry.byPointer.end()) return existing->second;
    const std::string id = "w" + std::to_string(vobHandleRegistry.worldGeneration) +
        "-v" + std::to_string(vobHandleRegistry.nextHandle++);
    vobHandleRegistry.byPointer.emplace(vob, id);
    vobHandleRegistry.byId.emplace(id, vob);
    vobHandleRegistry.insertionOrder.push_back(id);
    while (vobHandleRegistry.insertionOrder.size() > 4096) {
        const std::string oldest = std::move(vobHandleRegistry.insertionOrder.front());
        vobHandleRegistry.insertionOrder.pop_front();
        const auto found = vobHandleRegistry.byId.find(oldest);
        if (found != vobHandleRegistry.byId.end()) {
            vobHandleRegistry.byPointer.erase(found->second);
            vobHandleRegistry.byId.erase(found);
        }
    }
    return id;
}

// Snapshot of live vob pointers, reused only inside one engine frame (same world, same game time) and at most
// 50 ms of wall time. A full-world enumeration per resolve was up to 9x per frame in adaptive combat (audit A1/A3).
struct LiveVobSnapshot {
    zCWorld* world = nullptr;
    unsigned long totalTime = 0;
    DWORD tick = 0;
    std::uint64_t generation = 0;
    bool valid = false;
    std::unordered_set<zCVob*> pointers;
};
LiveVobSnapshot liveVobSnapshot;

const std::unordered_set<zCVob*>& liveVobPointers(zCWorld* world) {
    const DWORD tick = GetTickCount();
    const unsigned long totalTime = ztimer ? ztimer->totalTime : 0;
    LiveVobSnapshot& snap = liveVobSnapshot;
    if (snap.valid && snap.world == world && snap.totalTime == totalTime &&
        snap.generation == vobHandleRegistry.worldGeneration &&
        static_cast<DWORD>(tick - snap.tick) <= 50)
        return snap.pointers;
    snap.pointers.clear();
    snap.valid = false;
    zCArray<zCVob*> liveVobs;
    if (zCVob::classDef) {
        world->SearchVobListByBaseClass(zCVob::classDef, liveVobs, &world->globalVobTree);
        snap.pointers.reserve(static_cast<size_t>(std::max(0, liveVobs.numInArray)));
        for (int i = 0; i < std::max(0, liveVobs.numInArray); ++i) snap.pointers.insert(liveVobs[i]);
    }
    snap.world = world;
    snap.totalTime = totalTime;
    snap.generation = vobHandleRegistry.worldGeneration;
    snap.tick = tick;
    snap.valid = true;
    return snap.pointers;
}

zCVob* resolveVobHandle(const std::string& id, zCWorld* world) {
    if (!world || id.size() > 64) return nullptr;
    const auto found = vobHandleRegistry.byId.find(id);
    if (found == vobHandleRegistry.byId.end()) return nullptr;
    zCVob* candidate = found->second;
    if (!zCVob::classDef) return nullptr;
    if (liveVobPointers(world).count(candidate) != 0) return candidate;
    vobHandleRegistry.byId.erase(found);
    vobHandleRegistry.byPointer.erase(candidate);
    return nullptr;
}

zVEC3 vobPosition(zCVob* vob) {
    return vob ? vob->trafoObjToWorld.GetTranslation() : zVEC3(0, 0, 0);
}

float distanceBetween(const zVEC3& a, const zVEC3& b) {
    const float dx = a.n[0] - b.n[0];
    const float dy = a.n[1] - b.n[1];
    const float dz = a.n[2] - b.n[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void __fastcall BridgeTriggerOnTrigger(zCTrigger* self, void* edx, zCVob* other, zCVob* instigator);
auto TriggerOnTriggerHook = Union::CreateHook(
    SIGNATURE_OF(&zCTrigger::OnTrigger), &BridgeTriggerOnTrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeTriggerOnTrigger(zCTrigger* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        TriggerOnTriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* triggerWorld = nullptr;
    short activationBefore = 0;
    float nextTriggerableBefore = 0.0f;
    zCVob* savedOtherBefore = nullptr;
    std::string triggerId;
    std::string triggerName;
    std::string triggerTarget;
    std::string otherId;
    std::string instigatorId;
    std::string savedOtherBeforeId;
    bool beforeCaptured = false;
    try {
        triggerWorld = currentWorld();
        activationBefore = self->countCanBeActivated;
        nextTriggerableBefore = self->nextTimeTriggerable;
        savedOtherBefore = self->savedOtherVob;
        triggerId = vobHandle(self);
        triggerName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        savedOtherBeforeId = savedOtherBefore ? vobHandle(savedOtherBefore) : std::string{};
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    TriggerOnTriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !triggerWorld) return;
    try {
        if (currentWorld() != triggerWorld || resolveVobHandle(triggerId, triggerWorld) != self) return;
        const short activationAfter = self->countCanBeActivated;
        const float nextTriggerableAfter = self->nextTimeTriggerable;
        zCVob* const savedOtherAfter = self->savedOtherVob;
        const bool activationObserved = activationAfter != activationBefore ||
            (std::isfinite(nextTriggerableBefore) && std::isfinite(nextTriggerableAfter) &&
             std::fabs(nextTriggerableAfter - nextTriggerableBefore) > 0.0001f) ||
            savedOtherAfter != savedOtherBefore;
        appendRuntimeEvent("world.trigger_callback", {
            {"callback", "zCTrigger::OnTrigger"}, {"vob_id", triggerId}, {"name", triggerName},
            {"trigger_target_name", triggerTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"activation_count_before", static_cast<int>(activationBefore)},
            {"activation_count_after", static_cast<int>(activationAfter)},
            {"next_triggerable_before", std::isfinite(nextTriggerableBefore) ? json(nextTriggerableBefore) : json(nullptr)},
            {"next_triggerable_after", std::isfinite(nextTriggerableAfter) ? json(nextTriggerableAfter) : json(nullptr)},
            {"saved_other_before", savedOtherBeforeId.empty() ? json(nullptr) : json(savedOtherBeforeId)},
            {"saved_other_changed", savedOtherAfter != savedOtherBefore},
            {"activation_observed", activationObserved}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("trigger_event_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeMoverOnTrigger(zCMover* self, void* edx, zCVob* other, zCVob* instigator);
auto MoverOnTriggerHook = Union::CreateHook(
    SIGNATURE_OF(&zCMover::OnTrigger), &BridgeMoverOnTrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeMoverOnTrigger(zCMover* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        MoverOnTriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* moverWorld = nullptr;
    int stateBefore = 0;
    int keyframeBefore = 0;
    float fractionBefore = 0.0f;
    zVEC3 positionBefore(0.0f, 0.0f, 0.0f);
    std::string moverId;
    std::string moverName;
    std::string triggerTarget;
    std::string otherId;
    std::string instigatorId;
    bool beforeCaptured = false;
    try {
        moverWorld = currentWorld();
        stateBefore = static_cast<int>(self->moverState);
        keyframeBefore = self->actKeyframe;
        fractionBefore = self->actKeyframeF;
        positionBefore = vobPosition(self);
        moverId = vobHandle(self);
        moverName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    MoverOnTriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !moverWorld) return;
    try {
        if (currentWorld() != moverWorld || resolveVobHandle(moverId, moverWorld) != self) return;
        const int stateAfter = static_cast<int>(self->moverState);
        const int keyframeAfter = self->actKeyframe;
        const float fractionAfter = self->actKeyframeF;
        const zVEC3 positionAfter = vobPosition(self);
        const bool motionObserved = stateAfter != stateBefore || keyframeAfter != keyframeBefore ||
            std::fabs(fractionAfter - fractionBefore) > 0.001f ||
            distanceBetween(positionAfter, positionBefore) > 0.5f;
        appendRuntimeEvent("world.mover_callback", {
            {"callback", "zCMover::OnTrigger"}, {"vob_id", moverId}, {"name", moverName},
            {"trigger_target_name", triggerTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"mover_state_before", stateBefore}, {"mover_state_after", stateAfter},
            {"keyframe_before", keyframeBefore}, {"keyframe_after", keyframeAfter},
            {"keyframe_fraction_before", std::isfinite(fractionBefore) ? json(fractionBefore) : json(nullptr)},
            {"keyframe_fraction_after", std::isfinite(fractionAfter) ? json(fractionAfter) : json(nullptr)},
            {"position_before", vec(positionBefore)}, {"position_after", vec(positionAfter)},
            {"motion_observed", motionObserved}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("mover_event_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeMobInterOnTrigger(oCMobInter* self, void* edx, zCVob* other, zCVob* instigator);
auto MobInterOnTriggerHook = Union::CreateHook(
    SIGNATURE_OF(&oCMobInter::OnTrigger), &BridgeMobInterOnTrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeMobInterOnTrigger(oCMobInter* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        MobInterOnTriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* mobWorld = nullptr;
    int stateBefore = 0;
    int stateTargetBefore = 0;
    int tempStateBefore = 0;
    int npcCountBefore = 0;
    zCVob* inUseBefore = nullptr;
    std::string mobId;
    std::string mobName;
    std::string scheme;
    std::string triggerTarget;
    std::string otherId;
    std::string instigatorId;
    std::string inUseBeforeId;
    bool beforeCaptured = false;
    try {
        mobWorld = currentWorld();
        stateBefore = self->state;
        stateTargetBefore = self->state_target;
        tempStateBefore = self->tmpState;
        npcCountBefore = self->npcsCurrent;
        inUseBefore = self->inUseVob;
        mobId = vobHandle(self);
        mobName = transcode(self->name.ToChar(), 1250, CP_UTF8);
        scheme = transcode(self->sceme.ToChar(), 1250, CP_UTF8);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        inUseBeforeId = inUseBefore ? vobHandle(inUseBefore) : std::string{};
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    MobInterOnTriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !mobWorld) return;
    try {
        if (currentWorld() != mobWorld || resolveVobHandle(mobId, mobWorld) != self) return;
        const int stateAfter = self->state;
        const int stateTargetAfter = self->state_target;
        const int tempStateAfter = self->tmpState;
        const int npcCountAfter = self->npcsCurrent;
        zCVob* const inUseAfter = self->inUseVob;
        const std::string inUseAfterId = inUseAfter ? vobHandle(inUseAfter) : std::string{};
        appendRuntimeEvent("world.mob_trigger_callback", {
            {"callback", "oCMobInter::OnTrigger"}, {"vob_id", mobId}, {"name", mobName},
            {"scheme", scheme}, {"trigger_target_name", triggerTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"state_before", stateBefore}, {"state_after", stateAfter},
            {"state_target_before", stateTargetBefore}, {"state_target_after", stateTargetAfter},
            {"temporary_state_before", tempStateBefore}, {"temporary_state_after", tempStateAfter},
            {"npc_count_before", npcCountBefore}, {"npc_count_after", npcCountAfter},
            {"in_use_vob_before", inUseBeforeId.empty() ? json(nullptr) : json(inUseBeforeId)},
            {"in_use_vob_after", inUseAfterId.empty() ? json(nullptr) : json(inUseAfterId)},
            {"state_changed", stateBefore != stateAfter || stateTargetBefore != stateTargetAfter ||
                tempStateBefore != tempStateAfter || npcCountBefore != npcCountAfter ||
                inUseBefore != inUseAfter}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("mob_trigger_event_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeMobInterOnUntrigger(oCMobInter* self, void* edx, zCVob* other, zCVob* instigator);
auto MobInterOnUntriggerHook = Union::CreateHook(
    SIGNATURE_OF(&oCMobInter::OnUntrigger), &BridgeMobInterOnUntrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeMobInterOnUntrigger(oCMobInter* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        MobInterOnUntriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* mobWorld = nullptr;
    int stateBefore = 0;
    int stateTargetBefore = 0;
    int tempStateBefore = 0;
    int npcCountBefore = 0;
    zCVob* inUseBefore = nullptr;
    std::string mobId;
    std::string mobName;
    std::string scheme;
    std::string triggerTarget;
    std::string otherId;
    std::string instigatorId;
    std::string inUseBeforeId;
    bool beforeCaptured = false;
    try {
        mobWorld = currentWorld();
        stateBefore = self->state;
        stateTargetBefore = self->state_target;
        tempStateBefore = self->tmpState;
        npcCountBefore = self->npcsCurrent;
        inUseBefore = self->inUseVob;
        mobId = vobHandle(self);
        mobName = transcode(self->name.ToChar(), 1250, CP_UTF8);
        scheme = transcode(self->sceme.ToChar(), 1250, CP_UTF8);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        inUseBeforeId = inUseBefore ? vobHandle(inUseBefore) : std::string{};
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    MobInterOnUntriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !mobWorld) return;
    try {
        if (currentWorld() != mobWorld || resolveVobHandle(mobId, mobWorld) != self) return;
        const int stateAfter = self->state;
        const int stateTargetAfter = self->state_target;
        const int tempStateAfter = self->tmpState;
        const int npcCountAfter = self->npcsCurrent;
        zCVob* const inUseAfter = self->inUseVob;
        const std::string inUseAfterId = inUseAfter ? vobHandle(inUseAfter) : std::string{};
        appendRuntimeEvent("world.mob_untrigger_callback", {
            {"callback", "oCMobInter::OnUntrigger"}, {"vob_id", mobId}, {"name", mobName},
            {"scheme", scheme}, {"trigger_target_name", triggerTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"state_before", stateBefore}, {"state_after", stateAfter},
            {"state_target_before", stateTargetBefore}, {"state_target_after", stateTargetAfter},
            {"temporary_state_before", tempStateBefore}, {"temporary_state_after", tempStateAfter},
            {"npc_count_before", npcCountBefore}, {"npc_count_after", npcCountAfter},
            {"in_use_vob_before", inUseBeforeId.empty() ? json(nullptr) : json(inUseBeforeId)},
            {"in_use_vob_after", inUseAfterId.empty() ? json(nullptr) : json(inUseAfterId)},
            {"state_changed", stateBefore != stateAfter || stateTargetBefore != stateTargetAfter ||
                tempStateBefore != tempStateAfter || npcCountBefore != npcCountAfter ||
                inUseBefore != inUseAfter}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("mob_untrigger_event_capture_failed"); } catch (...) {}
    }
}

json codeMasterTriggeredSlaves(zCCodeMaster* self) {
    json slaves = json::array();
    if (!self) return slaves;
    const int count = std::max(0, std::min(MAX_SLAVES, self->numSlavesTriggered));
    for (int index = 0; index < count; ++index) {
        zCVob* slave = self->slaveTriggeredList[index];
        slaves.push_back(slave ? json(vobHandle(slave)) : json(nullptr));
    }
    return slaves;
}

void __fastcall BridgeCodeMasterOnTrigger(zCCodeMaster* self, void* edx, zCVob* other, zCVob* instigator);
auto CodeMasterOnTriggerHook = Union::CreateHook(
    SIGNATURE_OF(&zCCodeMaster::OnTrigger), &BridgeCodeMasterOnTrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeCodeMasterOnTrigger(zCCodeMaster* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        CodeMasterOnTriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* codeMasterWorld = nullptr;
    int triggeredBefore = 0;
    std::string codeMasterId, codeMasterName, triggerTarget, failureTarget, otherId, instigatorId;
    json slavesBefore = json::array();
    bool beforeCaptured = false;
    try {
        codeMasterWorld = currentWorld();
        triggeredBefore = self->numSlavesTriggered;
        codeMasterId = vobHandle(self);
        codeMasterName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        failureTarget = transcode(self->triggerTargetFailure.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        slavesBefore = codeMasterTriggeredSlaves(self);
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    CodeMasterOnTriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !codeMasterWorld) return;
    try {
        if (currentWorld() != codeMasterWorld || resolveVobHandle(codeMasterId, codeMasterWorld) != self) return;
        const int triggeredAfter = self->numSlavesTriggered;
        const json slavesAfter = codeMasterTriggeredSlaves(self);
        appendRuntimeEvent("world.codemaster_callback", {
            {"callback", "zCCodeMaster::OnTrigger"}, {"vob_id", codeMasterId}, {"name", codeMasterName},
            {"trigger_target_name", triggerTarget}, {"failure_target_name", failureTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"num_slaves_triggered_before", triggeredBefore}, {"num_slaves_triggered_after", triggeredAfter},
            {"slave_triggered_ids_before", slavesBefore}, {"slave_triggered_ids_after", slavesAfter},
            {"state_changed", triggeredBefore != triggeredAfter || slavesBefore != slavesAfter},
            {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("codemaster_trigger_event_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeCodeMasterOnUntrigger(zCCodeMaster* self, void* edx, zCVob* other, zCVob* instigator);
auto CodeMasterOnUntriggerHook = Union::CreateHook(
    SIGNATURE_OF(&zCCodeMaster::OnUntrigger), &BridgeCodeMasterOnUntrigger, Union::HookType::Hook_Detours);

void __fastcall BridgeCodeMasterOnUntrigger(zCCodeMaster* self, void* edx, zCVob* other, zCVob* instigator) {
    if (!self || !runtimeEventRecording) {
        CodeMasterOnUntriggerHook(self, edx, other, instigator);
        return;
    }
    zCWorld* codeMasterWorld = nullptr;
    int triggeredBefore = 0;
    std::string codeMasterId, codeMasterName, triggerTarget, failureTarget, otherId, instigatorId;
    json slavesBefore = json::array();
    bool beforeCaptured = false;
    try {
        codeMasterWorld = currentWorld();
        triggeredBefore = self->numSlavesTriggered;
        codeMasterId = vobHandle(self);
        codeMasterName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        failureTarget = transcode(self->triggerTargetFailure.ToChar(), 1250, CP_UTF8);
        otherId = other ? vobHandle(other) : std::string{};
        instigatorId = instigator ? vobHandle(instigator) : std::string{};
        slavesBefore = codeMasterTriggeredSlaves(self);
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    CodeMasterOnUntriggerHook(self, edx, other, instigator);
    if (!beforeCaptured || !codeMasterWorld) return;
    try {
        if (currentWorld() != codeMasterWorld || resolveVobHandle(codeMasterId, codeMasterWorld) != self) return;
        const int triggeredAfter = self->numSlavesTriggered;
        const json slavesAfter = codeMasterTriggeredSlaves(self);
        appendRuntimeEvent("world.codemaster_callback", {
            {"callback", "zCCodeMaster::OnUntrigger"}, {"vob_id", codeMasterId}, {"name", codeMasterName},
            {"trigger_target_name", triggerTarget}, {"failure_target_name", failureTarget},
            {"other_vob_id", otherId.empty() ? json(nullptr) : json(otherId)},
            {"instigator_vob_id", instigatorId.empty() ? json(nullptr) : json(instigatorId)},
            {"num_slaves_triggered_before", triggeredBefore}, {"num_slaves_triggered_after", triggeredAfter},
            {"slave_triggered_ids_before", slavesBefore}, {"slave_triggered_ids_after", slavesAfter},
            {"state_changed", triggeredBefore != triggeredAfter || slavesBefore != slavesAfter},
            {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("codemaster_untrigger_event_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeTriggerOnMessage(zCTrigger* self, void* edx, zCEventMessage* message, zCVob* sender);
auto TriggerOnMessageHook = Union::CreateHook(
    SIGNATURE_OF(&zCTrigger::OnMessage), &BridgeTriggerOnMessage, Union::HookType::Hook_Detours);

void __fastcall BridgeTriggerOnMessage(zCTrigger* self, void* edx, zCEventMessage* message, zCVob* sender) {
    if (!self || !runtimeEventRecording) {
        TriggerOnMessageHook(self, edx, message, sender);
        return;
    }
    zCWorld* triggerWorld = nullptr;
    short activationBefore = 0;
    float nextTriggerableBefore = 0.0f;
    std::string triggerId;
    std::string triggerName;
    std::string triggerTarget;
    std::string senderId;
    std::string messageClass;
    unsigned long messageId = 0;
    unsigned short messageSubtype = 0;
    bool beforeCaptured = false;
    try {
        triggerWorld = currentWorld();
        activationBefore = self->countCanBeActivated;
        nextTriggerableBefore = self->nextTimeTriggerable;
        triggerId = vobHandle(self);
        triggerName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        senderId = sender ? vobHandle(sender) : std::string{};
        if (message) {
            messageId = message->GetMessageID();
            messageSubtype = message->GetSubType();
            zCClassDef* const messageDef = message->_GetClassDef();
            if (messageDef) messageClass = transcode(messageDef->className.ToChar(), 1250, CP_UTF8);
        }
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    TriggerOnMessageHook(self, edx, message, sender);
    if (!beforeCaptured || !triggerWorld) return;
    try {
        if (currentWorld() != triggerWorld || resolveVobHandle(triggerId, triggerWorld) != self) return;
        const short activationAfter = self->countCanBeActivated;
        const float nextTriggerableAfter = self->nextTimeTriggerable;
        appendRuntimeEvent("world.trigger_message", {
            {"callback", "zCTrigger::OnMessage"}, {"vob_id", triggerId}, {"name", triggerName},
            {"trigger_target_name", triggerTarget},
            {"sender_vob_id", senderId.empty() ? json(nullptr) : json(senderId)},
            {"message_class", messageClass}, {"message_id", messageId}, {"message_subtype", messageSubtype},
            {"activation_count_before", static_cast<int>(activationBefore)},
            {"activation_count_after", static_cast<int>(activationAfter)},
            {"next_triggerable_before", std::isfinite(nextTriggerableBefore) ? json(nextTriggerableBefore) : json(nullptr)},
            {"next_triggerable_after", std::isfinite(nextTriggerableAfter) ? json(nextTriggerableAfter) : json(nullptr)},
            {"activation_observed", activationAfter != activationBefore}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("trigger_message_capture_failed"); } catch (...) {}
    }
}

void __fastcall BridgeMoverOnMessage(zCMover* self, void* edx, zCEventMessage* message, zCVob* sender);
auto MoverOnMessageHook = Union::CreateHook(
    SIGNATURE_OF(&zCMover::OnMessage), &BridgeMoverOnMessage, Union::HookType::Hook_Detours);

void __fastcall BridgeMoverOnMessage(zCMover* self, void* edx, zCEventMessage* message, zCVob* sender) {
    if (!self || !runtimeEventRecording) {
        MoverOnMessageHook(self, edx, message, sender);
        return;
    }
    zCWorld* moverWorld = nullptr;
    int stateBefore = 0;
    int keyframeBefore = 0;
    float fractionBefore = 0.0f;
    zVEC3 positionBefore(0.0f, 0.0f, 0.0f);
    std::string moverId;
    std::string moverName;
    std::string triggerTarget;
    std::string senderId;
    std::string messageClass;
    unsigned long messageId = 0;
    unsigned short messageSubtype = 0;
    int targetKeyframe = -1;
    bool beforeCaptured = false;
    try {
        moverWorld = currentWorld();
        stateBefore = static_cast<int>(self->moverState);
        keyframeBefore = self->actKeyframe;
        fractionBefore = self->actKeyframeF;
        positionBefore = vobPosition(self);
        moverId = vobHandle(self);
        moverName = vobNameUtf8(self);
        triggerTarget = transcode(self->triggerTarget.ToChar(), 1250, CP_UTF8);
        senderId = sender ? vobHandle(sender) : std::string{};
        if (message) {
            messageId = message->GetMessageID();
            messageSubtype = message->GetSubType();
            zCClassDef* const messageDef = message->_GetClassDef();
            if (messageDef) {
                messageClass = transcode(messageDef->className.ToChar(), 1250, CP_UTF8);
                if (messageDef == zCEventMover::classDef)
                    targetKeyframe = static_cast<zCEventMover*>(message)->gotoFixedKeyframe;
            }
        }
        beforeCaptured = true;
    } catch (...) {
        beforeCaptured = false;
    }
    MoverOnMessageHook(self, edx, message, sender);
    if (!beforeCaptured || !moverWorld) return;
    try {
        if (currentWorld() != moverWorld || resolveVobHandle(moverId, moverWorld) != self) return;
        const int stateAfter = static_cast<int>(self->moverState);
        const int keyframeAfter = self->actKeyframe;
        const float fractionAfter = self->actKeyframeF;
        const zVEC3 positionAfter = vobPosition(self);
        const bool motionObserved = stateAfter != stateBefore || keyframeAfter != keyframeBefore ||
            std::fabs(fractionAfter - fractionBefore) > 0.001f ||
            distanceBetween(positionAfter, positionBefore) > 0.5f;
        appendRuntimeEvent("world.mover_message", {
            {"callback", "zCMover::OnMessage"}, {"vob_id", moverId}, {"name", moverName},
            {"trigger_target_name", triggerTarget},
            {"sender_vob_id", senderId.empty() ? json(nullptr) : json(senderId)},
            {"message_class", messageClass}, {"message_id", messageId}, {"message_subtype", messageSubtype},
            {"target_keyframe", targetKeyframe}, {"mover_state_before", stateBefore},
            {"mover_state_after", stateAfter}, {"keyframe_before", keyframeBefore},
            {"keyframe_after", keyframeAfter},
            {"keyframe_fraction_before", std::isfinite(fractionBefore) ? json(fractionBefore) : json(nullptr)},
            {"keyframe_fraction_after", std::isfinite(fractionAfter) ? json(fractionAfter) : json(nullptr)},
            {"position_before", vec(positionBefore)}, {"position_after", vec(positionAfter)},
            {"motion_observed", motionObserved}, {"capture_mode", "engine_hook"}});
    } catch (...) {
        try { writeDiagnostic("mover_message_capture_failed"); } catch (...) {}
    }
}

bool unitHorizontalDirection(const zVEC3& direction, zVEC3& unit) {
    const float lengthSquared = direction.n[0] * direction.n[0] +
                                direction.n[2] * direction.n[2];
    if (!std::isfinite(lengthSquared) || lengthSquared < 0.01f) return false;
    const float length = std::sqrt(lengthSquared);
    if (!std::isfinite(length) || length < 0.1f) return false;
    unit = zVEC3(direction.n[0] / length, 0.0f, direction.n[2] / length);
    return true;
}

json vobSummary(zCVob* vob) {
    if (!vob) return nullptr;
    const zVEC3 position = vobPosition(vob);
    const zVEC3 size(vob->bbox3D.maxs.n[0] - vob->bbox3D.mins.n[0],
                     vob->bbox3D.maxs.n[1] - vob->bbox3D.mins.n[1],
                     vob->bbox3D.maxs.n[2] - vob->bbox3D.mins.n[2]);
    json result = {
        {"vob_id", vobHandle(vob)},
        {"name", vobNameUtf8(vob)},
        {"class", className(vob)},
        {"position", vec(position)},
        {"orientation", json{{"right", vec(vob->GetRightVectorWorld())},
                              {"up", vec(vob->GetUpVectorWorld())},
                              {"at", vec(vob->GetAtVectorWorld())}}},
        {"matrix", matrixJson(vob->trafoObjToWorld)},
        {"bbox3d_min", vec(vob->bbox3D.mins)},
        {"bbox3d_max", vec(vob->bbox3D.maxs)},
        {"bbox3d_size", vec(size)},
        {"collision", json{{"static", static_cast<bool>(vob->collDetectionStatic)},
                            {"dynamic", static_cast<bool>(vob->collDetectionDynamic)},
                            {"object_present", vob->GetCollisionObject() != nullptr}}},
        {"visual", nullptr}
    };
    if (vob->visual) {
        const zSTRING visualName = vob->visual->GetVisualName();
        result["visual"] = json{{"name", transcode(visualName.ToChar(), 1250, CP_UTF8)}};
    }
    return result;
}

zCVob* findVobByName(zCWorld* world, const std::string& utf8Name) {
    if (!world || utf8Name.empty() || utf8Name.size() > 128 || utf8Name.find('\0') != std::string::npos)
        return nullptr;
    const std::string encoded = transcode(utf8Name, CP_UTF8, 1250);
    return world->SearchVobByName(zSTRING(encoded.c_str()));
}

int boundedRequestInt(const json& request, const char* field, int fallback,
                      int minimum, int maximum) {
    if (!request.contains(field)) return fallback;
    const json& raw = request.at(field);
    if (!raw.is_number_integer())
        fail("invalid_request", std::string(field) + " must be an integer");
    const std::int64_t parsed = raw.get<std::int64_t>();
    if (parsed < minimum || parsed > maximum)
        fail("invalid_request", std::string(field) + " is outside the supported range");
    return static_cast<int>(parsed);
}

float boundedRequestFloat(const json& request, const char* field, float fallback,
                          float minimum, float maximum) {
    if (!request.contains(field)) return fallback;
    const json& raw = request.at(field);
    if (!raw.is_number()) fail("invalid_request", std::string(field) + " must be a number");
    const float value = raw.get<float>();
    if (!std::isfinite(value) || value < minimum || value > maximum)
        fail("invalid_request", std::string(field) + " is outside the supported range");
    return value;
}

json vobSearch(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const std::string nameExact = request.value("name_exact", std::string{});
    const std::string nameContains = request.value("name_contains", std::string{});
    const std::string classContains = request.value("class_contains", std::string{});
    const std::string visualContains = request.value("visual_contains", std::string{});
    for (const std::string* filter : {&nameExact, &nameContains, &classContains, &visualContains})
        if (filter->size() > 128 || filter->find('\0') != std::string::npos)
            fail("invalid_request", "VOb search filters must be at most 128 characters");

    const int limit = boundedRequestInt(request, "limit", 25, 1, 100);
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int scanLimit = boundedRequestInt(request, "scan_limit", 20000, 1, 200000);
    const bool hasCenter = request.contains("center") || request.contains("center_vob");
    if (request.contains("center") && request.contains("center_vob"))
        fail("invalid_request", "provide center or center_vob, not both");
    zVEC3 center(0, 0, 0);
    if (request.contains("center")) center = readVec(request.at("center"));
    if (request.contains("center_vob")) {
        if (!request["center_vob"].is_string()) fail("invalid_request", "center_vob must be a string");
        zCVob* centerVob = findVobByName(world, request["center_vob"].get<std::string>());
        if (!centerVob) fail("vob_not_found", "center VOb was not found");
        center = vobPosition(centerVob);
    }
    float radius = 0.0f;
    if (request.contains("radius")) {
        radius = request.at("radius").get<float>();
        if (!std::isfinite(radius) || radius < 0.0f || radius > 100000.0f || !hasCenter)
            fail("invalid_request", "radius must be 0..100000 and requires center or center_vob");
    }
    const std::string sortBy = request.value("sort_by", std::string{});
    if (!sortBy.empty() && sortBy != "distance") fail("invalid_request", "sort_by supports only distance");
    if (sortBy == "distance" && !hasCenter) fail("invalid_request", "distance sorting requires center or center_vob");

    zCArray<zCVob*> vobs;
    if (!zCVob::classDef) fail("vob_search_unavailable", "VOb class metadata is unavailable");
    bool classIndexedSearch = false;
    if (classContains == "oCMobInter" && oCMobInter::classDef) {
        world->SearchVobListByBaseClass(oCMobInter::classDef, vobs, &world->globalVobTree);
        classIndexedSearch = true;
    } else if (classContains == "oCMobLockable" && oCMobLockable::classDef) {
        world->SearchVobListByBaseClass(oCMobLockable::classDef, vobs, &world->globalVobTree);
        classIndexedSearch = true;
    } else {
        world->SearchVobListByBaseClass(zCVob::classDef, vobs, &world->globalVobTree);
    }
    const int candidateTotal = std::max(0, vobs.numInArray);
    int totalVobs = candidateTotal;
    if (classIndexedSearch) {
        zCArray<zCVob*> allVobs;
        world->SearchVobListByBaseClass(zCVob::classDef, allVobs, &world->globalVobTree);
        totalVobs = std::max(0, allVobs.numInArray);
    }
    const int effectiveLimit = std::min(scanLimit, candidateTotal);
    struct Match { zCVob* vob; float distance; };
    std::vector<Match> matches;
    int scanned = 0;
    const auto scanStart = std::chrono::steady_clock::now();
    bool timeLimited = false;
    while (scanned < effectiveLimit) {
        if ((scanned & 63) == 0) {
            checkRequestControl(requestState.id, requestState.deadlineMs);
            if (std::chrono::steady_clock::now() - scanStart >= std::chrono::milliseconds(15)) {
                timeLimited = true;
                break;
            }
        }
        zCVob* vob = vobs[scanned++];
        if (vob) {
            bool nameMatches = true;
            if (!nameExact.empty() || !nameContains.empty()) {
                const std::string name = vobNameUtf8(vob);
                nameMatches = (nameExact.empty() || name == nameExact) &&
                    (nameContains.empty() || name.find(nameContains) != std::string::npos);
            }
            const bool typeMatches = classIndexedSearch || classContains.empty() ||
                className(vob).find(classContains) != std::string::npos;
            bool visualMatches = visualContains.empty();
            if (!visualMatches && vob->visual) {
                const zSTRING visualName = vob->visual->GetVisualName();
                visualMatches = transcode(visualName.ToChar(), 1250, CP_UTF8).find(visualContains) != std::string::npos;
            }
            if (nameMatches && typeMatches && visualMatches) {
                const float distance = hasCenter ? distanceBetween(vobPosition(vob), center) : 0.0f;
                if (!request.contains("radius") || distance <= radius)
                    matches.push_back(Match{vob, distance});
            }
        }
    }
    if (sortBy == "distance")
        std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
            return a.distance < b.distance;
        });

    json rows = json::array();
    const size_t begin = std::min(static_cast<size_t>(offset), matches.size());
    const size_t end = std::min(matches.size(), begin + static_cast<size_t>(limit));
    for (size_t i = begin; i < end; ++i) {
        json row = vobSummary(matches[i].vob);
        if (hasCenter) row["distance"] = matches[i].distance;
        rows.push_back(std::move(row));
    }
    return json{{"ok", true}, {"results", std::move(rows)}, {"count", end - begin},
                {"matches_scanned", matches.size()}, {"nodes_scanned", scanned},
                {"candidate_total", candidateTotal}, {"scan_scope", classIndexedSearch ? "class_indexed" : "world"},
                {"total_vobs", totalVobs}, {"scan_limit", scanLimit}, {"scan_truncated", scanned < candidateTotal},
                {"scan_time_limited", timeLimited},
                {"offset", offset}, {"limit", limit},
                {"sort_by", sortBy.empty() ? "tree_order" : sortBy}};
}

// v0.7.0: tylko odczyt. Zbiera fakty o wizualizacji VOb-a i przekazuje je do przenośnej analizy.
// Nie renderuje, nie ładuje zasobów i nie zmienia stanu świata.
devbridge::visual::VisualFacts collectVisualFacts(zCVob* vob, json* details) {
    devbridge::visual::VisualFacts facts;
    facts.showVisual = vob->showVisual != 0;
    facts.alphaEnabled = vob->visualAlphaEnabled != 0;
    facts.alpha = vob->visualAlpha;
    facts.bboxSize[0] = vob->bbox3D.maxs.n[0] - vob->bbox3D.mins.n[0];
    facts.bboxSize[1] = vob->bbox3D.maxs.n[1] - vob->bbox3D.mins.n[1];
    facts.bboxSize[2] = vob->bbox3D.maxs.n[2] - vob->bbox3D.mins.n[2];
    facts.collisionStatic = vob->collDetectionStatic != 0;
    facts.collisionDynamic = vob->collDetectionDynamic != 0;
    const std::string vobClass = className(vob);
    if (details) (*details)["effect"] = nullptr;
    if (vobClass == "zCVobLight") {
        zCVobLight* light = static_cast<zCVobLight*>(vob);
        facts.effectKind = "light";
        facts.lightRange = light->lightData.range;
        facts.lightOn = light->lightData.isTurnedOn != 0;
        if (details)
            (*details)["effect"] = json{{"kind", "light"}, {"range", light->lightData.range},
                                         {"turned_on", facts.lightOn}, {"static", light->lightData.isStatic != 0},
                                         {"type", static_cast<int>(light->lightData.lightType)},
                                         {"preset", transcode(light->lightPresetInUse.ToChar(), 1250, CP_UTF8)}};
    } else if (vobClass == "zCVobSound" || vobClass == "zCVobSoundDaytime") {
        zCVobSound* sound = static_cast<zCVobSound*>(vob);
        facts.effectKind = "sound";
        facts.effectName = transcode(sound->soundName.ToChar(), 1250, CP_UTF8);
        facts.effectRadius = sound->soundRadius;
        facts.effectVolume = sound->soundVolume;
        if (details)
            (*details)["effect"] = json{{"kind", "sound"}, {"name", facts.effectName}, {"radius", sound->soundRadius},
                                         {"volume", sound->soundVolume}, {"mode", static_cast<int>(sound->soundMode)},
                                         {"is_running", sound->soundIsRunning != 0},
                                         {"allowed_to_run", sound->soundAllowedToRun != 0}};
    } else if (vobClass == "zCPFXControler") {
        zCPFXControler* pfx = static_cast<zCPFXControler*>(vob);
        facts.effectKind = "particle";
        facts.effectName = transcode(pfx->pfxName.ToChar(), 1250, CP_UTF8);
        if (details)
            (*details)["effect"] = json{{"kind", "particle"}, {"name", facts.effectName},
                                         {"start_on", pfx->pfxStartOn != 0}};
    }
    if (ogame) {
        zCVob* cameraVob = ogame->GetCameraVob();
        if (cameraVob) {
            const zVEC3 a = vobPosition(vob), b = vobPosition(cameraVob);
            const float dx = a.n[0] - b.n[0], dy = a.n[1] - b.n[1], dz = a.n[2] - b.n[2];
            facts.cameraDistance = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    zCVisual* visual = vob->visual;
    facts.hasVisual = visual != nullptr;
    if (details) { (*details)["model"] = nullptr; (*details)["materials"] = nullptr; }
    if (!visual) return facts;
    facts.visualName = transcode(visual->GetVisualName().ToChar(), 1250, CP_UTF8);
    zCClassDef* def = visual->_GetClassDef();
    facts.visualClass = def ? transcode(def->className.ToChar(), 1250, CP_UTF8) : std::string{};
    if (facts.visualClass == "zCModel") {
        zCModel* model = static_cast<zCModel*>(visual);
        facts.isModel = true;
        facts.activeAnimations = std::clamp(model->numActiveAnis, 0, static_cast<int>(zMDL_MAX_ANIS_PARALLEL));
        facts.meshLibraries = std::max(0, model->meshLibList.numInArray);
        facts.modelPrototypes = std::max(0, model->modelProtoList.numInArray);
        if (details) {
            json animations = json::array(), prototypes = json::array();
            for (int i = 0; i < facts.activeAnimations && animations.size() < 8; ++i) {
                zCModelAniActive* active = model->aniChannels[i];
                if (active && active->protoAni)
                    animations.push_back(transcode(active->protoAni->aniName.ToChar(), 1250, CP_UTF8));
            }
            for (int i = 0; i < facts.modelPrototypes && prototypes.size() < 8; ++i) {
                zCModelPrototype* proto = model->modelProtoList[i];
                if (proto) prototypes.push_back(transcode(proto->modelProtoName.ToChar(), 1250, CP_UTF8));
            }
            (*details)["model"] = json{{"active_animation_count", facts.activeAnimations},
                                        {"active_animations", animations},
                                        {"mesh_library_count", facts.meshLibraries},
                                        {"prototype_count", facts.modelPrototypes},
                                        {"prototypes", prototypes}};
        }
    }
    if (facts.visualClass == "zCProgMeshProto") {
        // Materials and texture names of a static mesh (read-only; never loads or touches resources).
        zCProgMeshProto* mesh = static_cast<zCProgMeshProto*>(visual);
        const int subMeshes = std::clamp(mesh->numSubMeshes, 0, 256);
        facts.materialCount = 0;
        json materials = json::array();
        for (int i = 0; i < subMeshes && mesh->subMeshList; ++i) {
            zCMaterial* material = mesh->subMeshList[i].material;
            if (!material) continue;
            ++facts.materialCount;
            zCTexture* texture = material->texture;
            if (!texture) ++facts.materialsWithoutTexture;
            if (materials.size() < 16)
                materials.push_back({{"name", transcode(material->GetObjectName().ToChar(), 1250, CP_UTF8)},
                    {"texture", texture ? json(transcode(texture->GetObjectName().ToChar(), 1250, CP_UTF8)) : json(nullptr)}});
        }
        if (details) (*details)["materials"] = json{{"count", facts.materialCount},
            {"without_texture", facts.materialsWithoutTexture}, {"items", materials},
            {"items_truncated", facts.materialCount > static_cast<int>(materials.size())}};
    }
    return facts;
}

json visualFindingsJson(const std::vector<devbridge::visual::Finding>& findings) {
    json rows = json::array();
    for (const auto& finding : findings)
        rows.push_back(json{{"code", finding.code}, {"severity", devbridge::visual::toString(finding.severity)},
                             {"message", finding.message}});
    return rows;
}

json visualDiagnostics(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const std::string mode = request.value("mode", std::string("inspect"));
    if (mode != "inspect" && mode != "scan")
        fail("invalid_request", "mode must be inspect or scan");
    if (mode == "inspect") {
        zCVob* target = nullptr;
        if (request.contains("vob_id")) {
            if (!request["vob_id"].is_string()) fail("invalid_request", "vob_id must be a string");
            target = resolveVobHandle(request["vob_id"].get<std::string>(), world);
        } else if (request.contains("name") && request["name"].is_string()) {
            target = findVobByName(world, request["name"].get<std::string>());
        } else {
            fail("invalid_request", "visual_diagnostics inspect requires vob_id or name");
        }
        if (!target) fail("vob_not_found", "VOb was not found");
        json details = json::object();
        const auto facts = collectVisualFacts(target, &details);
        return json{{"ok", true}, {"mode", "inspect"}, {"vob", vobSummary(target)},
                    {"visual", json{{"present", facts.hasVisual}, {"name", facts.visualName},
                                    {"class", facts.visualClass},
                                    {"kind", devbridge::visual::visualKind(facts.visualName)},
                                    {"extension", devbridge::visual::visualExtension(facts.visualName)},
                                    {"show_visual", facts.showVisual},
                                    {"alpha_enabled", facts.alphaEnabled}, {"alpha", facts.alpha},
                                    {"last_time_drawn_raw", target->lastTimeDrawn}}},
                    {"model", details["model"]},
                    {"materials", details["materials"]},
                    {"effect", details["effect"]},
                    {"camera_distance", facts.cameraDistance >= 0.0f ? json(facts.cameraDistance) : json(nullptr)},
                    {"findings", visualFindingsJson(devbridge::visual::analyzeVisual(facts))},
                    {"verified_in_game", false}};
    }
    const int limit = boundedRequestInt(request, "limit", 50, 1, 200);
    const int scanLimit = boundedRequestInt(request, "max_scanned", 5000, 1, 20000);
    const int budgetMs = boundedRequestInt(request, "budget_ms", 10, 1, 50);
    const std::string classContains = request.value("class_contains", std::string{});
    const std::string findingCode = request.value("finding_code", std::string{});
    const bool onlyWarnings = request.value("only_warnings", true);
    if (classContains.size() > 64 || findingCode.size() > 64) fail("invalid_request", "filter text is too long");
    zCArray<zCVob*> vobs;
    if (!zCVob::classDef) fail("world_not_ready", "VOb class is unavailable");
    world->SearchVobListByBaseClass(zCVob::classDef, vobs, &world->globalVobTree);
    const int total = std::max(0, vobs.numInArray);
    const int cursor = boundedRequestInt(request, "cursor", 0, 0, 1000000);
    json rows = json::array();
    std::map<std::string, int> codeCounts;
    int scanned = 0;
    int iterated = 0;   // every examined vob, including those rejected by class_contains (audit A1/A4)
    int next = std::min(cursor, total);
    bool budgetExhausted = false;
    const auto started = std::chrono::steady_clock::now();
    for (; next < total && scanned < scanLimit; ++next) {
        // Budżet czasowy chroni główny wątek gry; wynik częściowy wznawia się przez next_cursor.
        if (iterated > 0 && (scanned > 0 || (iterated & 63) == 0) &&
            std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(budgetMs)) {
            budgetExhausted = true;
            break;
        }
        ++iterated;
        zCVob* vob = vobs[next];
        if (!vob) continue;
        if (!classContains.empty() && className(vob).find(classContains) == std::string::npos) continue;
        ++scanned;
        const auto facts = collectVisualFacts(vob, nullptr);
        const auto findings = devbridge::visual::analyzeVisual(facts);
        bool warning = false, codeMatch = findingCode.empty();
        for (const auto& finding : findings) {
            if (finding.severity == devbridge::visual::Severity::Warning) warning = true;
            if (finding.code == findingCode) codeMatch = true;
            ++codeCounts[finding.code];
        }
        if (!codeMatch || (findingCode.empty() && onlyWarnings && !warning)) continue;
        if (static_cast<int>(rows.size()) < limit)
            rows.push_back(json{{"vob_id", vobHandle(vob)}, {"name", vobNameUtf8(vob)}, {"class", className(vob)},
                                 {"visual_name", facts.visualName}, {"findings", visualFindingsJson(findings)}});
    }
    json counts = json::object();
    for (const auto& entry : codeCounts) counts[entry.first] = entry.second;
    const bool partial = next < total;
    return json{{"ok", true}, {"mode", "scan"}, {"vobs_total", total}, {"scanned", scanned},
                {"finding_counts", counts}, {"returned", rows.size()}, {"vobs", rows},
                {"partial", partial}, {"budget_exhausted", budgetExhausted},
                {"next_cursor", partial ? json(next) : json(nullptr)},
                {"elapsed_ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count()},
                {"verified_in_game", false}};
}

json vobHierarchy(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    if (!request.contains("name") || !request["name"].is_string())
        fail("invalid_request", "vob_hierarchy requires a VOb name");
    zCVob* target = findVobByName(world, request["name"].get<std::string>());
    if (!target) fail("vob_not_found", "VOb was not found");
    const int depthLimit = boundedRequestInt(request, "children_depth", 2, 0, 8);
    const int nodeLimit = boundedRequestInt(request, "max_nodes", 64, 1, 256);
    zCTree<zCVob>* targetNode = target->globalVobTreeNode;
    if (!targetNode || targetNode->GetData() != target)
        fail("vob_hierarchy_unavailable", "VOb tree node is unavailable or changed");

    std::vector<zCVob*> ancestors;
    for (zCTree<zCVob>* node = targetNode->GetParent(); node && ancestors.size() < 64; node = node->GetParent())
        if (node->GetData()) ancestors.push_back(node->GetData());
    std::reverse(ancestors.begin(), ancestors.end());
    json ancestorRows = json::array();
    for (zCVob* vob : ancestors) ancestorRows.push_back(vobSummary(vob));

    struct Child { zCTree<zCVob>* node; int depth; };
    std::vector<Child> stack;
    for (zCTree<zCVob>* child = targetNode->GetFirstChild(); child; child = child->GetNextChild())
        stack.push_back(Child{child, 1});
    json childRows = json::array();
    int scanned = 0;
    while (!stack.empty() && scanned < nodeLimit) {
        const Child item = stack.back();
        stack.pop_back();
        ++scanned;
        if (item.node->GetData()) {
            json row = vobSummary(item.node->GetData());
            row["depth"] = item.depth;
            childRows.push_back(std::move(row));
        }
        if (item.depth < depthLimit)
            for (zCTree<zCVob>* child = item.node->GetFirstChild(); child; child = child->GetNextChild())
                stack.push_back(Child{child, item.depth + 1});
    }
    return json{{"ok", true}, {"target", vobSummary(target)}, {"ancestors", std::move(ancestorRows)},
                {"children", std::move(childRows)}, {"children_nodes_scanned", scanned},
                {"children_truncated", !stack.empty()}, {"children_depth", depthLimit}};
}

json vobReference(zCVob* vob) {
    if (!vob) return nullptr;
    return json{{"name", vobNameUtf8(vob)}, {"class", className(vob)}, {"position", vec(vobPosition(vob))}};
}

json vobHandReference(zCVob* vob) {
    json reference = vobReference(vob);
    if (!vob || !reference.is_object()) return reference;
    reference["vob_id"] = vobHandle(vob);
    if (classIsOrDerives(vob, oCItem::classDef)) {
        oCItem* item = static_cast<oCItem*>(vob);
        const zSTRING instance = item->GetInstanceName();
        reference["instance"] = transcode(instance.ToChar(), 1250, CP_UTF8);
        reference["amount"] = item->amount;
    }
    return reference;
}

oCItem* npcHeldWeapon(oCNpc* npc) {
    if (!npc) return nullptr;
    constexpr int weaponFlags[] = {ITM_FLAG_DAG, ITM_FLAG_SWD, ITM_FLAG_AXE,
        ITM_FLAG_2HD_SWD, ITM_FLAG_2HD_AXE, ITM_FLAG_BOW, ITM_FLAG_CROSSBOW};
    for (zCVob* hand : {npc->GetRightHand(), npc->GetLeftHand()}) {
        if (!hand || !classIsOrDerives(hand, oCItem::classDef)) continue;
        auto* item = static_cast<oCItem*>(hand);
        for (const int flag : weaponFlags) if (item->HasFlag(flag)) return item;
    }
    return nullptr;
}

oCItem* npcHeldMeleeWeapon(oCNpc* npc) {
    if (!npc) return nullptr;
    constexpr int meleeFlags[] = {ITM_FLAG_DAG, ITM_FLAG_SWD, ITM_FLAG_AXE,
        ITM_FLAG_2HD_SWD, ITM_FLAG_2HD_AXE};
    for (zCVob* hand : {npc->GetRightHand(), npc->GetLeftHand()}) {
        if (!hand || !classIsOrDerives(hand, oCItem::classDef)) continue;
        auto* item = static_cast<oCItem*>(hand);
        for (const int flag : meleeFlags) if (item->HasFlag(flag)) return item;
    }
    return nullptr;
}

bool npcHasHostileCombatTarget(oCNpc* npc) {
    return npc && npc->enemy && npc->IsHostile(npc->enemy) != 0;
}

json inspectNpc(oCNpc* npc, zCWorld* world, int inventoryLimit = 8) {
    if (!npc) fail("npc_not_found", "NPC was not found");
    const zVEC3 position = vobPosition(npc);
    const zSTRING instanceName = npc->GetInstanceName();
    const zSTRING guildName = npc->GetGuildName();
    const zSTRING bodyState = npc->GetBodyStateName();
    const zSTRING aiState = npc->state.GetStateInfo();
    const zSTRING routine = npc->state.GetRoutineName();
    json registeredPerceptions = json::array();
    for (int perceptionId = 1; perceptionId < NPC_PERC_MAX; ++perceptionId) {
        if (!npc->HasPerception(perceptionId)) continue;
        registeredPerceptions.push_back(json{{"id", perceptionId},
            {"function_id", npc->GetPerceptionFunc(perceptionId)}});
    }
    const json perception = {
        {"active_raw", npc->percActive},
        {"active_time_raw", std::isfinite(npc->percActiveTime) ? json(npc->percActiveTime) : json(nullptr)},
        {"active_delta_raw", std::isfinite(npc->percActiveDelta) ? json(npc->percActiveDelta) : json(nullptr)},
        {"registered_callbacks", registeredPerceptions},
        {"registered_count", registeredPerceptions.size()}
    };
    json hands = { {"right", vobHandReference(npc->GetRightHand())},
                   {"left", vobHandReference(npc->GetLeftHand())} };
    json inventory = { {"packed_item_count", std::max(0, npc->inventory2.GetNumItemsInPackString())},
                       {"packed_items", json::array()}, {"equipped_weapon", nullptr}, {"hands", hands} };
    json result = {
        {"ok", true}, {"vob_id", vobHandle(npc)}, {"name", vobNameUtf8(npc)},
        {"instance", transcode(instanceName.ToChar(), 1250, CP_UTF8)},
        {"position", vec(position)}, {"orientation", json{{"right", vec(npc->GetRightVectorWorld())},
            {"up", vec(npc->GetUpVectorWorld())}, {"at", vec(npc->GetAtVectorWorld())}}},
        {"matrix", matrixJson(npc->trafoObjToWorld)},
        {"health", json{{"current", npc->GetAttribute(NPC_ATR_HITPOINTS)},
                          {"maximum", npc->GetAttribute(NPC_ATR_HITPOINTSMAX)}}},
        {"life", json{{"dead", npc->IsDead() != 0}, {"unconscious", npc->IsUnconscious() != 0}}},
        {"guild", json{{"id", npc->GetGuild()}, {"name", transcode(guildName.ToChar(), 1250, CP_UTF8)}}},
        {"ai", json{{"state_id", npc->GetAIState()}, {"state", transcode(aiState.ToChar(), 1250, CP_UTF8)},
                     {"routine", transcode(routine.ToChar(), 1250, CP_UTF8)},
                     {"routine_active", npc->state.IsInRoutine() != 0},
                     {"current_action", transcode(npc->state.curState.name.ToChar(), 1250, CP_UTF8)},
                     {"action_phase", npc->state.curState.phase},
                     {"action_valid", npc->state.curState.valid != 0},
                     {"action_elapsed", std::isfinite(npc->state.curState.stateTime) ?
                         json(npc->state.curState.stateTime) : json(nullptr)},
                     {"next_action", transcode(npc->state.nextState.name.ToChar(), 1250, CP_UTF8)}}},
        {"perception", perception},
        {"waypoint_name", transcode(npc->wpname.ToChar(), 1250, CP_UTF8)},
        {"combat", json{{"enemy", vobReference(npc->enemy)},
                         {"enemy_hostile", npcHasHostileCombatTarget(npc)},
                         {"focus", vobReference(npc->focus_vob)},
                         {"fight_move_id", npc->GetCurrentFightMove()}, {"defending", npc->isDefending != 0}}},
        {"animation", json{{"body_state", transcode(bodyState.ToChar(), 1250, CP_UTF8)},
                            {"mds", transcode(npc->mds_name.ToChar(), 1250, CP_UTF8)},
                            {"body_visual", transcode(npc->body_visualName.ToChar(), 1250, CP_UTF8)},
                            {"head_visual", transcode(npc->head_visualName.ToChar(), 1250, CP_UTF8)},
                            {"controller_available", npc->GetAnictrl() != nullptr}}},
        {"dialogue", npcDialogueStatus(npc)},
        {"inventory", inventory}
    };
    const int packedCount = std::max(0, npc->inventory2.GetNumItemsInPackString());
    for (int slot = 0; slot < std::min(inventoryLimit, packedCount); ++slot) {
        zSTRING packedName;
        const int amount = npc->inventory2.GetPackedItemBySlot(slot, packedName);
        result["inventory"]["packed_items"].push_back(json{
            {"slot", slot}, {"name", transcode(packedName.ToChar(), 1250, CP_UTF8)}, {"amount", amount}});
    }
    result["inventory"]["packed_items_truncated"] = packedCount > inventoryLimit;
    oCItem* weapon = npc->GetEquippedMeleeWeapon();
    if (!weapon) weapon = npc->GetEquippedRangedWeapon();
    if (!weapon && npc->GetWeaponMode() == WMODE_STAND) weapon = npcHeldWeapon(npc);
    if (weapon) {
        const zSTRING weaponInstance = weapon->GetInstanceName();
        result["inventory"]["equipped_weapon"] = json{{"name", vobNameUtf8(weapon)},
            {"instance", transcode(weaponInstance.ToChar(), 1250, CP_UTF8)}, {"amount", weapon->amount}};
    }
    if (npc->state.aiStateDriven) result["ai"]["target_position"] = vec(npc->state.aiStatePosition);
    if (npc->state.parOther) result["ai"]["other_npc"] = vobReference(npc->state.parOther);
    if (npc->state.parVictim) result["ai"]["victim_npc"] = vobReference(npc->state.parVictim);
    if (npc->state.parItem) result["ai"]["item"] = vobReference(npc->state.parItem);
    if (world && world->wayNet) {
        zCWaypoint* nearest = world->wayNet->GetNearestWaypoint(position);
        if (nearest) {
            const zVEC3 waypointPosition = nearest->GetPositionWorld();
            const zSTRING waypointName = nearest->GetName();
            result["nearest_waypoint"] = json{{"name", transcode(waypointName.ToChar(), 1250, CP_UTF8)},
                {"position", vec(waypointPosition)}, {"distance", distanceBetween(position, waypointPosition)}};
        }
    }
    return result;
}

// v0.6.0: read-only listing of the Daedalus dialogue infos registered for an NPC instance.
// Condition functions are NOT evaluated (DoCheck would run script code); only names and flags are read.
json daedalusSymbolNameOrNull(int index) {
    if (!parser || index < 0) return nullptr;
    zCPar_Symbol* symbol = parser->GetSymbol(index);
    if (!symbol) return nullptr;
    const zSTRING name = symbol->name;
    return transcode(name.ToChar(), 1250, CP_UTF8);
}

json dialogueInfosJson(oCNpc* npc, int limit) {
    oCInfoManager* manager = ogame ? ogame->GetInfoManager() : nullptr;
    if (!manager) return {{"available", false}};
    const int instance = npc->GetInstance();
    json rows = json::array();
    int total = 0, told = 0;
    for (zCListSort<oCInfo>* item = manager->infoList.next; item; item = item->next) {
        oCInfo* info = item->data;
        if (!info || info->pd.npc != instance) continue;
        ++total;
        if (info->told) ++told;
        if (static_cast<int>(rows.size()) >= limit) continue;
        const zSTRING name = info->name;
        const zSTRING description = info->pd.description;
        rows.push_back({{"name", transcode(name.ToChar(), 1250, CP_UTF8)}, {"nr", info->pd.nr},
            {"important", info->pd.important != 0}, {"permanent", info->pd.permanent != 0},
            {"trade", info->pd.trade != 0}, {"told", info->told != 0},
            {"description", transcode(description.ToChar(), 1250, CP_UTF8)},
            {"condition_function", daedalusSymbolNameOrNull(info->pd.conditions)},
            {"information_function", daedalusSymbolNameOrNull(info->pd.information)}});
    }
    return {{"available", true}, {"npc_instance", instance}, {"total", total}, {"told", told},
        {"truncated", total > limit}, {"conditions_evaluated", false}, {"infos", rows}};
}

json npcInspect(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    if (!request.contains("name") || !request["name"].is_string())
        fail("invalid_request", "npc_inspect requires a VOb name");
    zCVob* vob = findVobByName(world, request["name"].get<std::string>());
    if (!vob) fail("vob_not_found", "VOb was not found");
    if (className(vob).find("oCNpc") == std::string::npos)
        fail("object_not_npc", "the named VOb is not an NPC");
    const int inventoryLimit = boundedRequestInt(request, "inventory_limit", 8, 0, 16);
    json result = inspectNpc(static_cast<oCNpc*>(vob), world, inventoryLimit);
    if (request.contains("include_dialogue_infos")) {
        if (!request["include_dialogue_infos"].is_boolean())
            fail("invalid_request", "include_dialogue_infos must be a boolean");
        if (request["include_dialogue_infos"].get<bool>())
            result["dialogue_infos"] = dialogueInfosJson(static_cast<oCNpc*>(vob), boundedRequestInt(request, "dialogue_info_limit", 64, 1, 256));
    }
    return result;
}

json npcSearch(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const std::string nameFilter = request.value("name_contains", std::string{});
    const std::string instanceFilter = request.value("instance_contains", std::string{});
    const std::string guildFilter = request.value("guild_contains", std::string{});
    for (const std::string* filter : {&nameFilter, &instanceFilter, &guildFilter})
        if (filter->size() > 128 || filter->find('\0') != std::string::npos)
            fail("invalid_request", "NPC search filters must be at most 128 characters");
    const int limit = boundedRequestInt(request, "limit", 25, 1, 100);
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int scanLimit = boundedRequestInt(request, "scan_limit", 20000, 1, 200000);
    const bool hasCenter = request.contains("center") || request.contains("center_vob");
    if (request.contains("center") && request.contains("center_vob"))
        fail("invalid_request", "provide center or center_vob, not both");
    zVEC3 center(0, 0, 0);
    if (request.contains("center")) center = readVec(request.at("center"));
    if (request.contains("center_vob")) {
        if (!request["center_vob"].is_string()) fail("invalid_request", "center_vob must be a string");
        zCVob* centerVob = findVobByName(world, request["center_vob"].get<std::string>());
        if (!centerVob) fail("vob_not_found", "center VOb was not found");
        center = vobPosition(centerVob);
    }
    float radius = 0.0f;
    if (request.contains("radius")) {
        radius = request.at("radius").get<float>();
        if (!hasCenter || !std::isfinite(radius) || radius < 0.0f || radius > 100000.0f)
            fail("invalid_request", "radius must be 0..100000 and requires center or center_vob");
    }
    zCArray<zCVob*> candidates;
    if (!oCNpc::classDef) fail("npc_search_unavailable", "NPC class metadata is unavailable");
    world->SearchVobListByBaseClass(oCNpc::classDef, candidates, &world->globalVobTree);
    const int totalNpcs = std::max(0, candidates.numInArray);
    const int effectiveLimit = std::min(scanLimit, totalNpcs);
    struct Match { oCNpc* npc; float distance; };
    std::vector<Match> matches;
    int scanned = 0;
    const auto scanStart = std::chrono::steady_clock::now();
    bool timeLimited = false;
    while (scanned < effectiveLimit) {
        if ((scanned & 63) == 0) {
            checkRequestControl(requestState.id, requestState.deadlineMs);
            if (std::chrono::steady_clock::now() - scanStart >= std::chrono::milliseconds(15)) {
                timeLimited = true;
                break;
            }
        }
        zCVob* vob = candidates[scanned++];
        if (vob) {
            auto* npc = static_cast<oCNpc*>(vob);
            const std::string objectName = vobNameUtf8(npc);
            const zSTRING instance = npc->GetInstanceName();
            const zSTRING guild = npc->GetGuildName();
            const std::string instanceText = transcode(instance.ToChar(), 1250, CP_UTF8);
            const std::string guildText = transcode(guild.ToChar(), 1250, CP_UTF8);
            const float distance = hasCenter ? distanceBetween(vobPosition(npc), center) : 0.0f;
            if ((nameFilter.empty() || objectName.find(nameFilter) != std::string::npos) &&
                (instanceFilter.empty() || instanceText.find(instanceFilter) != std::string::npos) &&
                (guildFilter.empty() || guildText.find(guildFilter) != std::string::npos) &&
                (!request.contains("radius") || distance <= radius))
                matches.push_back(Match{npc, distance});
        }
    }
    if (hasCenter) std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        return a.distance < b.distance;
    });
    json rows = json::array();
    const size_t begin = std::min(matches.size(), static_cast<size_t>(offset));
    const size_t end = std::min(matches.size(), begin + static_cast<size_t>(limit));
    for (size_t i = begin; i < end; ++i) {
        oCNpc* npc = matches[i].npc;
        const zSTRING instance = npc->GetInstanceName();
        const zSTRING guild = npc->GetGuildName();
        json row = {{"name", vobNameUtf8(npc)}, {"class", className(npc)},
            {"vob_id", vobHandle(npc)},
            {"instance", transcode(instance.ToChar(), 1250, CP_UTF8)},
            {"position", vec(vobPosition(npc))}, {"health", npc->GetAttribute(NPC_ATR_HITPOINTS)},
            {"health_max", npc->GetAttribute(NPC_ATR_HITPOINTSMAX)},
            {"dead", npc->IsDead() != 0}, {"guild", transcode(guild.ToChar(), 1250, CP_UTF8)}};
        if (hasCenter) row["distance"] = matches[i].distance;
        rows.push_back(std::move(row));
    }
    return json{{"ok", true}, {"results", std::move(rows)}, {"matches_scanned", matches.size()},
        {"nodes_scanned", scanned}, {"total_npcs", totalNpcs}, {"scan_truncated", scanned < totalNpcs}, {"scan_time_limited", timeLimited},
        {"offset", offset}, {"limit", limit}};
}

// Read-only progression, magic and ranged-combat diagnostics for the player (v0.5.0).
json playerProgressionJson(oCNpc* player) {
    struct TalentName { int id; const char* name; };
    static const TalentName talentNames[] = {
        {oCNpcTalent::NPC_TAL_1H, "one_handed"}, {oCNpcTalent::NPC_TAL_2H, "two_handed"},
        {oCNpcTalent::NPC_TAL_BOW, "bow"}, {oCNpcTalent::NPC_TAL_CROSSBOW, "crossbow"},
        {oCNpcTalent::NPC_TAL_PICKLOCK, "picklock"}, {oCNpcTalent::NPC_TALENT_PICKPOCKET, "pickpocket"},
        {oCNpcTalent::NPC_TAL_PICKPOCKET, "pickpocket_legacy_slot"},
        {oCNpcTalent::NPC_TAL_MAGE, "mage"}, {oCNpcTalent::NPC_TAL_SNEAK, "sneak"},
        {oCNpcTalent::NPC_TAL_REGENERATE, "regenerate"}, {oCNpcTalent::NPC_TAL_FIREMASTER, "firemaster"},
        {oCNpcTalent::NPC_TAL_ACROBAT, "acrobat"}, {oCNpcTalent::NPC_TAL_SMITH, "smith"},
        {oCNpcTalent::NPC_TAL_RUNES, "runes"}, {oCNpcTalent::NPC_TAL_ALCHEMY, "alchemy"},
        {oCNpcTalent::NPC_TAL_TAKEANIMALTROPHY, "take_animal_trophy"},
    };
    json talents = json::array();
    for (const TalentName& talent : talentNames)
        talents.push_back({{"id", talent.id}, {"name", talent.name},
            {"skill", player->GetTalentSkill(talent.id)}, {"value", player->GetTalentValue(talent.id)}});
    json magic = {{"mana", player->GetAttribute(NPC_ATR_MANA)}, {"mana_max", player->GetAttribute(NPC_ATR_MANAMAX)},
        {"active_spell_nr", player->GetActiveSpellNr()}, {"active_spell_category", player->GetActiveSpellCategory()},
        {"active_spell_level", player->GetActiveSpellLevel()},
        {"active_spell_is_scroll", player->GetActiveSpellIsScroll() != 0}, {"spell_book_available", false},
        {"selected_spell_nr", nullptr}};
    if (oCMag_Book* book = player->GetSpellBook()) {
        magic["spell_book_available"] = true;
        magic["selected_spell_nr"] = book->GetSelectedSpellNr();
        magic["book_active"] = book->IsActive() != 0;
        magic["book_in_movement"] = book->IsInMovement() != 0;
        magic["in_cast"] = book->Spell_InCast() != 0;
        json spells = json::array();
        const int spellCount = std::min(std::max(0, book->spells.numInArray), 32);
        for (int i = 0; i < spellCount; ++i) {
            oCSpell* spell = book->spells[i];
            if (!spell) continue;
            json row = {{"index", i}, {"key_no", spell->keyNo}, {"spell_id", spell->spellID},
                {"level", spell->spellLevel}, {"status", spell->spellStatus}, {"enabled", spell->spellEnabled != 0},
                {"mana_invested", spell->manaInvested}, {"damage_type", spell->damageType},
                {"spell_type", spell->spellType}, {"target_collect_range", spell->targetCollectRange}};
            if (i < book->spellitems.numInArray && book->spellitems[i])
                row["item"] = vobNameUtf8(book->spellitems[i]);
            spells.push_back(std::move(row));
        }
        magic["spells"] = spells;
        magic["spell_count"] = std::max(0, book->spells.numInArray);
    }
    oCItem* ranged = player->GetEquippedRangedWeapon();
    json rangedInfo = {{"weapon_equipped", ranged != nullptr}, {"weapon", ranged ? json(vobNameUtf8(ranged)) : json(nullptr)},
        {"munition_available", ranged ? json(player->IsMunitionAvailable(ranged) != 0) : json(nullptr)},
        {"munition_in_hand", ranged ? json(player->HasMunitionInHand(ranged) != 0) : json(nullptr)},
        {"weapon_mode", player->GetWeaponMode()}};
    json guild = {{"guild", player->GetGuild()}, {"true_guild", player->GetTrueGuild()},
        {"name", transcode(player->GetGuildName().ToChar(), 1250, CP_UTF8)}};
    return {{"level", player->level}, {"experience_points", player->experience_points}, {"guild", guild},
        {"experience_points_next_level", player->experience_points_next_level},
        {"learn_points", player->learn_points},
        {"attributes", {{"strength", player->GetAttribute(NPC_ATR_STRENGTH)},
            {"dexterity", player->GetAttribute(NPC_ATR_DEXTERITY)},
            {"hitpoints", player->GetAttribute(NPC_ATR_HITPOINTS)},
            {"hitpoints_max", player->GetAttribute(NPC_ATR_HITPOINTSMAX)}}},
        {"talents", talents}, {"magic", magic}, {"ranged", rangedInfo}, {"status", "experimental_unverified"}};
}

json playerState(zCWorld* world) {
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    if (!player) fail("player_unavailable", "player NPC is unavailable");
    json result = inspectNpc(player, world);
    result["player"] = true;
    result["body_state"] = bodyStateJson(player->GetBodyState());
    result["progression"] = playerProgressionJson(player);
    result["movement"] = nullptr;
    if (player->human_ai) {
        result["movement"] = json{{"state_id", static_cast<int>(player->human_ai->state)},
            {"velocity", vec(player->human_ai->velocity)},
            {"velocity_length_squared", player->human_ai->velocityLen2},
            {"feet_y", player->human_ai->feetY}, {"head_y", player->human_ai->headY},
            {"above_floor", player->human_ai->aboveFloor}, {"water_level", player->human_ai->waterLevel},
            {"fall_distance_y", player->human_ai->fallDownDistanceY},
            {"fall_start_y", player->human_ai->fallDownStartY},
            {"slide_normal", vec(player->human_ai->slidePolyNormal)}};
    }
    result["collision_support"] = characterSupport(vobPosition(player), player);
    if (player->human_ai) {
        const zVEC3 slideNormal = player->human_ai->slidePolyNormal;
        const float normalLength = std::sqrt(dotVec(slideNormal, slideNormal));
        result["movement"]["slide_slope_degrees"] = normalLength > 0.001f ?
            json(std::acos(std::clamp(std::abs(slideNormal.n[1] / normalLength), 0.0f, 1.0f)) *
                 (180.0f / 3.14159265358979323846f)) : json(nullptr);
    }
    if (world) result["ground_probe"] = rayResult(world,
        zVEC3(vobPosition(player).n[0], vobPosition(player).n[1] + 150.0f, vobPosition(player).n[2]),
        zVEC3(0, -500, 0), zTRACERAY_STAT_POLY | zTRACERAY_POLY_2SIDED | zTRACERAY_POLY_NORMAL);
    return result;
}

json playerCollision(zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    if (!player) fail("player_unavailable", "player NPC is unavailable");
    const zVEC3 position = vobPosition(player);
    const zVEC3 at = player->GetAtVectorWorld();
    const zVEC3 right = player->GetRightVectorWorld();
    const zVEC3 origin(position.n[0], position.n[1] + 60.0f, position.n[2]);
    const int obstacleFlags = zTRACERAY_VOB_BBOX | zTRACERAY_STAT_POLY |
        zTRACERAY_POLY_2SIDED | zTRACERAY_VOB_IGNORE_CHARACTER | zTRACERAY_POLY_NORMAL;
    json probes = json::array();
    probes.push_back(json{{"direction", "forward"}, {"ray", rayResult(world, origin,
        zVEC3(at.n[0] * 180.0f, at.n[1] * 180.0f, at.n[2] * 180.0f), obstacleFlags)}});
    probes.push_back(json{{"direction", "backward"}, {"ray", rayResult(world, origin,
        zVEC3(-at.n[0] * 180.0f, -at.n[1] * 180.0f, -at.n[2] * 180.0f), obstacleFlags)}});
    probes.push_back(json{{"direction", "right"}, {"ray", rayResult(world, origin,
        zVEC3(right.n[0] * 140.0f, right.n[1] * 140.0f, right.n[2] * 140.0f), obstacleFlags)}});
    probes.push_back(json{{"direction", "left"}, {"ray", rayResult(world, origin,
        zVEC3(-right.n[0] * 140.0f, -right.n[1] * 140.0f, -right.n[2] * 140.0f), obstacleFlags)}});

    json result = { {"ok", true}, {"position", vec(position)},
        {"character_support", characterSupport(position, player)}, {"obstacle_probes", std::move(probes)},
        {"probe_origin", vec(origin)}, {"probe_height_above_origin", 60.0f},
        {"probe_geometry", "world static polygons and VOb bounding boxes, excluding characters"},
        {"full_character_simulation", false} };
    if (player->human_ai) {
        zCAIPlayer* motion = player->human_ai;
        const zVEC3 slideNormal = motion->slidePolyNormal;
        const float normalLength = std::sqrt(dotVec(slideNormal, slideNormal));
        result["movement"] = json{{"state_id", static_cast<int>(motion->state)},
            {"velocity", vec(motion->velocity)}, {"feet_y", motion->feetY}, {"head_y", motion->headY},
            {"above_floor", motion->aboveFloor}, {"fall_distance_y", motion->fallDownDistanceY},
            {"fall_start_y", motion->fallDownStartY}, {"slide_normal", vec(slideNormal)},
            {"slide_slope_degrees", normalLength > 0.001f ?
                json(std::acos(std::clamp(std::abs(slideNormal.n[1] / normalLength), 0.0f, 1.0f)) *
                     (180.0f / 3.14159265358979323846f)) : json(nullptr)}};
    } else result["movement"] = nullptr;
    return result;
}

void restorePlayerInput() {
    if (pendingPlayerControl.inputStateSaved && zinput)
    {
        zinput->SetState(pendingPlayerControl.inputKey, pendingPlayerControl.savedInputState);
        if (pendingPlayerControl.secondaryInputKey)
            zinput->SetState(pendingPlayerControl.secondaryInputKey, pendingPlayerControl.savedSecondaryInputState);
    }
    pendingPlayerControl.inputStateSaved = false;
}

void completePlayerControl(bool success, const std::string& reason, bool positionSettled,
                           std::uint64_t settlementMs) {
    const PendingPlayerControl finished = pendingPlayerControl;
    restorePlayerInput();
    zCWorld* world = currentWorld();
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    bool orientationRestored = !finished.headingBasedStrafe || finished.orientationRestored;
    if (finished.headingBasedStrafe && world == finished.world && player && player == finished.player &&
        !player->IsDead() && !player->IsUnconscious() && !orientationRestored) {
        player->SetHeadingAtWorld(finished.originalHeading);
        orientationRestored = true;
    }
    pendingPlayerControl = PendingPlayerControl{};
    const zVEC3 finalPosition = player ? vobPosition(player) : finished.startPosition;
    const float moved = distanceBetween(finalPosition, finished.startPosition);
    std::string finalReason = reason;
    float targetDistance = 0.0f;
    bool targetReached = false;
    if (finished.walkTo && player) {
        targetDistance = distanceBetween(finalPosition, finished.targetPosition);
        targetReached = positionSettled && targetDistance <= finished.tolerance;
        if (reason == "target_reached" && !targetReached) {
            success = false;
            finalReason = positionSettled ? "target_overshot" : "movement_unsettled";
        }
    }
    if (success && !finished.expectedBodyState.empty() && !finished.modifierEffectObserved) {
        success = false;
        finalReason = "expected_body_state_not_observed";
    }
    json response = {{"ok", success}, {"reason", finalReason}, {"start_position", vec(finished.startPosition)},
        {"end_position", vec(finalPosition)}, {"distance_moved", moved},
        {"elapsed_ms", unixTimeMs() - finished.startMs}, {"input_released", true},
        {"position_settled", positionSettled}, {"settlement_ms", settlementMs},
        {"control_ai_frames", finished.controlAiFrames}, {"input_state_frames", finished.inputStateFrames},
        {"direction", finished.direction},
        {"movement_method", finished.walkTo ? "forward_to_target" :
            finished.headingBasedStrafe ? "lateral_heading_forward" : "engine_direction_input"},
        {"movement_modifier", finished.walkTo ? json("GAME_SLOW") : json(nullptr)},
        {"orientation_restored", orientationRestored},
        {"world_matched", world == finished.world}, {"player_available", player != nullptr}};
    if (!finished.expectedBodyState.empty()) {
        json observedStates = json::array();
        for (const int bodyState : finished.observedBodyStates)
            observedStates.push_back(std::string(devbridge::gameplay::describeBodyState(bodyState).name));
        response["movement_modifier"] = finished.modifierKeyName;
        response["experimental"] = true;
        response["expected_body_state"] = finished.expectedBodyState;
        response["modifier_effect_observed"] = finished.modifierEffectObserved;
        response["body_state_before"] = bodyStateJson(finished.bodyStateBefore);
        response["body_state_after"] = player ? bodyStateJson(player->GetBodyState()) : json(nullptr);
        response["body_states_observed"] = observedStates;
    }
    if (finished.walkTo) {
        response["target_position"] = vec(finished.targetPosition);
        response["target_distance"] = player ? json(targetDistance) : json(nullptr);
        response["target_reached"] = targetReached;
        response["player_health_start"] = finished.initialPlayerHealth;
        response["player_health_end"] = player ? json(player->GetAttribute(NPC_ATR_HITPOINTS)) : json(nullptr);
        response["combat_interrupted"] = finalReason == "combat_started" || finalReason == "player_damaged";
        if (finished.followActive && finished.followController) {
            response["follow"] = json{{"target_vob_id", finished.followTargetId},
                {"min_distance", finished.followMinDistance}, {"max_distance", finished.followMaxDistance},
                {"final_distance", distanceBetween(finalPosition, finished.followLastPosition)},
                {"max_distance_seen", finished.followController->maxDistanceSeen()},
                {"walk_ms", finished.followController->walkMs()}, {"hold_ms", finished.followController->holdMs()},
                {"transitions", finished.followController->transitions()},
                {"target_present_at_end", finished.followTargetPresent},
                {"note", "follow mode walks toward the NPC with a hold band; success means the duration elapsed without losing the target"}};
        }
        if (finished.routeTracker) {
            response["route"] = json{{"mode", "tracker"}, {"points", finished.routePoints.size()},
                {"replans", finished.routeReplans}, {"passage_scan_truncated", finished.routePassageScanTruncated}, {"replan_enabled", finished.routeSupervisor != nullptr},
                {"blocked_passage", finished.routeBlockedPassage},
                {"next_index", finished.routeNextIndex},
                {"status", (success && finished.routeStatus == "advancing") ? std::string("reached") : finished.routeStatus},
                {"off_route_distance", finished.routeOffRouteDistance}, {"teleported", false},
                {"terrain_probe", finished.routeProbe},
                {"note", "route progress is observed player movement; it is not a navigation proof of the graph"}};
        }
    }
    if (success) queueResponse(std::move(response), finished.id, finished.command);
    else {
        response["error_code"] = finalReason;
        response["error"] = finalReason == "movement_stalled" ? "player position stopped making progress" :
            finalReason == "target_overshot" ? "player stopped outside the target tolerance after overshooting" :
            finalReason == "movement_unsettled" ? "player position did not settle inside the target tolerance" :
            finalReason == "cancelled" ? "movement cancelled by client" :
            finalReason == "combat_started" ? "a combat target became active during player movement" :
            finalReason == "player_damaged" ? "player health decreased during player movement" :
            finalReason == "world_changed" ? "loaded world changed during player control" :
            finalReason == "player_unavailable" ? "player became unavailable or dead" :
            finalReason == "movement_timeout" ? "movement duration expired before reaching its target" :
            finalReason == "route_stuck" ? "player stopped making progress along the route" :
            finalReason == "route_off_route" ? "player left the route corridor" :
            finalReason == "route_blocked_by_passage" ? "a door or ladder on the route blocked progress; use vob_interact or re-plan with passage_policy avoid" :
            finalReason == "route_no_alternative" ? "no alternative route exists after blocking the failed segment" :
            finalReason == "route_replan_limit" ? "the maximum number of re-plans was used" :
            finalReason == "follow_target_lost" ? "the followed NPC disappeared or died" :
            finalReason == "expected_body_state_not_observed" ? "the engine did not enter the body state expected for this modifier" :
            "player movement operation failed";
        queueResponse(std::move(response), finished.id, finished.command);
        writeDiagnostic(finalReason, finished.id, finished.command);
    }
}

void finishPlayerControl(bool success, const std::string& reason) {
    if (!pendingPlayerControl.active || pendingPlayerControl.settling) return;
    zCWorld* world = currentWorld();
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    if (!world || world != pendingPlayerControl.world) {
        completePlayerControl(false, "world_changed", false, 0);
        return;
    }
    if (!player || player != pendingPlayerControl.player || player->IsDead() || player->IsUnconscious()) {
        completePlayerControl(false, "player_unavailable", false, 0);
        return;
    }

    restorePlayerInput();
    const std::uint64_t now = unixTimeMs();
    pendingPlayerControl.settling = true;
    pendingPlayerControl.settlementSuccess = success;
    pendingPlayerControl.settlementReason = reason;
    pendingPlayerControl.settleStartedMs = now;
    pendingPlayerControl.settleStableSinceMs = now;
    pendingPlayerControl.settleLastSampleMs = now;
    pendingPlayerControl.settleStablePosition = vobPosition(player);
    pendingPlayerControl.settlePositionValid = true;
}

void processPlayerControlSettlement() {
    if (!pendingPlayerControl.active || !pendingPlayerControl.settling) return;
    zCWorld* world = currentWorld();
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    if (!world || world != pendingPlayerControl.world) {
        completePlayerControl(false, "world_changed", false, unixTimeMs() - pendingPlayerControl.settleStartedMs);
        return;
    }
    if (!player || player != pendingPlayerControl.player || player->IsDead() || player->IsUnconscious()) {
        completePlayerControl(false, "player_unavailable", false, unixTimeMs() - pendingPlayerControl.settleStartedMs);
        return;
    }

    constexpr std::uint64_t sampleIntervalMs = 50;
    constexpr std::uint64_t stableDurationMs = 200;
    constexpr std::uint64_t maximumSettleMs = 1200;
    constexpr float stableRadius = 3.0f;
    const std::uint64_t now = unixTimeMs();
    if (!pendingPlayerControl.settlePositionValid) {
        pendingPlayerControl.settleStablePosition = vobPosition(player);
        pendingPlayerControl.settlePositionValid = true;
        pendingPlayerControl.settleStableSinceMs = now;
        pendingPlayerControl.settleLastSampleMs = now;
    } else if (now - pendingPlayerControl.settleLastSampleMs >= sampleIntervalMs) {
        const zVEC3 position = vobPosition(player);
        if (distanceBetween(position, pendingPlayerControl.settleStablePosition) > stableRadius) {
            pendingPlayerControl.settleStablePosition = position;
            pendingPlayerControl.settleStableSinceMs = now;
        }
        pendingPlayerControl.settleLastSampleMs = now;
    }

    const bool positionSettled = now - pendingPlayerControl.settleStableSinceMs >= stableDurationMs;
    const bool settleTimedOut = now - pendingPlayerControl.settleStartedMs >= maximumSettleMs;

    if (pendingPlayerControl.walkTo &&
        player->GetAttribute(NPC_ATR_HITPOINTS) < pendingPlayerControl.initialPlayerHealth) {
        completePlayerControl(false, "player_damaged", positionSettled,
            now - pendingPlayerControl.settleStartedMs);
        return;
    }
    if (pendingPlayerControl.walkTo && npcHasHostileCombatTarget(player)) {
        completePlayerControl(false, "combat_started", positionSettled,
            now - pendingPlayerControl.settleStartedMs);
        return;
    }
    try {
        checkRequestControl(pendingPlayerControl.id, pendingPlayerControl.requestDeadlineMs);
    } catch (const BridgeError& error) {
        const std::string reason = error.code == "timeout" ? "movement_timeout" : error.code;
        completePlayerControl(false, reason, positionSettled,
            now - pendingPlayerControl.settleStartedMs);
        return;
    } catch (...) {
        completePlayerControl(false, "movement_failed", positionSettled,
            now - pendingPlayerControl.settleStartedMs);
        return;
    }
    if (!positionSettled && !settleTimedOut) return;

    bool success = pendingPlayerControl.settlementSuccess;
    const std::string reason = pendingPlayerControl.settlementReason;
    std::string finalReason = reason;
    if (pendingPlayerControl.walkTo && reason == "target_reached") {
        const float targetDistance = distanceBetween(vobPosition(player), pendingPlayerControl.targetPosition);
        if (!positionSettled) {
            success = false;
            finalReason = "movement_unsettled";
        } else if (targetDistance > pendingPlayerControl.tolerance) {
            success = false;
            finalReason = "target_overshot";
        }
    }
    completePlayerControl(success, finalReason, positionSettled, now - pendingPlayerControl.settleStartedMs);
}

// Read-only terrain/obstacle probe in front of the player (raycasts only). It is a heuristic
// from sampled geometry and is never proof that a place can or cannot be walked through.
json terrainProbeAhead(zCWorld* world, oCNpc* player, float horizontal) {
    json probe = {{"horizontal_distance", horizontal}, {"heuristic", true}};
    zVEC3 heading;
    if (!world || !player || !unitHorizontalDirection(player->GetAtVectorWorld(), heading)) return probe;
    const zVEC3 position = vobPosition(player);
    constexpr int kFlags = 1058;
    const zVEC3 chest(position.n[0], position.n[1] + 100.0f, position.n[2]);
    const zVEC3 forward(heading.n[0] * 200.0f, 0.0f, heading.n[2] * 200.0f);
    probe["obstacle"] = rayResult(world, chest, forward, kFlags);
    auto groundAt = [&](float dist, bool& found) {
        const zVEC3 start(position.n[0] + heading.n[0] * dist, position.n[1] + 150.0f, position.n[2] + heading.n[2] * dist);
        const zVEC3 down(0.0f, -600.0f, 0.0f);
        const json hit = rayResult(world, start, down, kFlags);
        found = hit.value("hit", false);
        return found ? hit.value("height", 0.0f) : 0.0f;
    };
    bool hereFound = false, aheadFound = false;
    const float here = groundAt(0.0f, hereFound);
    const float ahead = groundAt(horizontal, aheadFound);
    probe["ground_here_found"] = hereFound;
    probe["ground_ahead_found"] = aheadFound;
    if (hereFound) probe["ground_here_y"] = here;
    if (aheadFound) probe["ground_ahead_y"] = ahead;
    if (hereFound) {
        const double delta = aheadFound ? ahead - here : 0.0;
        probe["height_delta"] = delta;
        probe["slope_degrees"] = devbridge::navigation::slopeDegrees(horizontal, delta);
        probe["terrain"] = devbridge::navigation::toString(
            devbridge::navigation::classifyTerrain(horizontal, delta, aheadFound));
    }
    return probe;
}

void setupRouteReplan(PendingPlayerControl& operation, const json& request, zCWorld* world);
// Returns true when the route continues on a new path; false when the operation must end
// (reason in `endReason`).
bool handleRouteFailure(const devbridge::navigation::ProgressUpdate& update, zCVob* player,
                        std::uint64_t now, std::string& endReason);

void beginPlayerControl(const json& request, const std::string& id, const char* command,
                        zCWorld* world, bool walkTo) {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowPlayerControl)
        fail("capability_disabled", "player control is disabled in local configuration");
    if (pendingPlayerControl.active || pendingDialogueAdvance.active || pendingNpcInteraction.active || pendingVobInteraction.active)
        fail("operation_busy", "another player action, dialogue advance, interaction, or movement operation is active");
    if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame->GetSelfPlayerVob();
    if (!player) fail("player_unavailable", "player NPC is unavailable");
    if (player->IsDead() || player->IsUnconscious()) fail("player_unavailable", "player is dead or unconscious");
    if (walkTo && npcHasHostileCombatTarget(player))
        fail("combat_started", "player walk-to is unavailable while a hostile target is active");
    if (!zinput) fail("input_unavailable", "game input system is unavailable");

    PendingPlayerControl operation;
    operation.active = true;
    operation.walkTo = walkTo;
    operation.id = id;
    operation.command = command;
    operation.world = world;
    operation.player = player;
    operation.initialPlayerHealth = player->GetAttribute(NPC_ATR_HITPOINTS);
    operation.startMs = unixTimeMs();
    operation.requestDeadlineMs = requestState.deadlineMs;
    operation.startPosition = vobPosition(player);
    const int duration = boundedRequestInt(request, "duration_ms", walkTo ? 5000 : 1000, 100, 30000);
    operation.endMs = operation.startMs + static_cast<std::uint64_t>(duration);
    operation.lastProgressMs = operation.startMs;

    if (walkTo) {
        operation.direction = "walk_to";
        if (request.contains("follow") && (request.contains("route") || request.contains("target") || request.contains("waypoint")))
            fail("invalid_request", "follow cannot be combined with route, target, or waypoint");
        if (request.contains("replan") && !request.contains("route"))
            fail("invalid_request", "replan requires route");
        if (request.contains("route") && (request.contains("target") || request.contains("waypoint")))
            fail("invalid_request", "provide route, target, or waypoint, not a combination");
        if (request.contains("follow")) {
            const json& follow = request.at("follow");
            if (!follow.is_object() || !follow.contains("target_vob_id") || !follow["target_vob_id"].is_string())
                fail("invalid_request", "follow requires an object with target_vob_id");
            operation.followTargetId = follow["target_vob_id"].get<std::string>();
            zCVob* followVob = resolveVobHandle(operation.followTargetId, world);
            if (!followVob || !classIsOrDerives(followVob, oCNpc::classDef) || followVob == player)
                fail("invalid_target", "follow target must be a live NPC other than the player");
            operation.followTarget = followVob;
            operation.followMinDistance = boundedRequestFloat(follow, "min_distance", 250.0f, 100.0f, 2000.0f);
            operation.followMaxDistance = boundedRequestFloat(follow, "max_distance", 600.0f, 150.0f, 4000.0f);
            if (operation.followMaxDistance < operation.followMinDistance + 50.0f)
                fail("invalid_request", "max_distance must exceed min_distance by at least 50");
            devbridge::navigation::FollowConfig config;
            config.minDistance = operation.followMinDistance;
            config.maxDistance = operation.followMaxDistance;
            config.lostAfterMs = static_cast<std::uint64_t>(boundedRequestInt(follow, "lost_after_ms", 5000, 500, 30000));
            operation.followController = std::make_shared<devbridge::navigation::FollowController>(config);
            operation.followActive = true;
            operation.followLastPosition = vobPosition(followVob);
            operation.targetPosition = operation.followLastPosition;
            operation.followNextCheckMs = operation.startMs + 200;
            operation.followHold = false;
        }
        if (request.contains("target") && request.contains("waypoint"))
            fail("invalid_request", "provide target or waypoint, not both");
        if (request.contains("route")) {
            const json& route = request.at("route");
            if (!route.is_array() || route.size() < 2 || route.size() > 64)
                fail("invalid_request", "route must contain 2 to 64 positions");
            // Entries may be [x,y,z] or objects with "position" (the "steps" array of waynet_route can be passed as is).
            for (const json& point : route)
                operation.routePoints.push_back(readVec(point.is_object() && point.contains("position") ? point.at("position") : point));
            operation.targetPosition = operation.routePoints.back();
        } else if (request.contains("target")) operation.targetPosition = readVec(request.at("target"));
        else if (request.contains("waypoint") && request["waypoint"].is_string() && world->wayNet) {
            const std::string waypointName = request["waypoint"].get<std::string>();
            if (waypointName.empty() || waypointName.size() > 128 || waypointName.find('\0') != std::string::npos)
                fail("invalid_request", "waypoint name must contain 1..128 characters");
            const std::string encoded = transcode(waypointName, CP_UTF8, 1250);
            zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
            if (!waypoint) fail("waypoint_not_found", "walk target waypoint was not found");
            operation.targetPosition = waypoint->GetPositionWorld();
        } else if (!operation.followActive) fail("invalid_request", "player_walk_to requires target coordinates, waypoint, route, or follow");
        operation.tolerance = boundedRequestFloat(request, "tolerance", 100.0f, 20.0f, 1000.0f);
        operation.stallLimitMs = static_cast<std::uint64_t>(boundedRequestInt(request, "stagnation_ms", 2500, 500, 10000));
        operation.lastDistance = distanceBetween(operation.startPosition, operation.targetPosition);
        if (!operation.routePoints.empty()) {
            operation.routeOffRouteDistance = boundedRequestFloat(request, "off_route_distance", 300.0f, 50.0f, 3000.0f);
            std::vector<devbridge::navigation::Vec3> points;
            for (const zVEC3& point : operation.routePoints)
                points.push_back({point.n[0], point.n[1], point.n[2]});
            operation.routeTracker = std::make_shared<devbridge::navigation::RouteTracker>(
                std::move(points), operation.tolerance, operation.routeOffRouteDistance, operation.stallLimitMs);
            operation.routeStatus = "advancing";
            if (request.contains("replan")) setupRouteReplan(operation, request, world);
        }
        checkRequestControl(id, requestState.deadlineMs);
        zVEC3 unitHeading;
        const zVEC3& firstAim = operation.routePoints.empty() ? operation.targetPosition : operation.routePoints[1];
        if (unitHorizontalDirection(
                zVEC3(firstAim.n[0] - operation.startPosition.n[0], 0.0f,
                      firstAim.n[2] - operation.startPosition.n[2]), unitHeading)) {
            player->SetHeadingAtWorld(unitHeading);
        }
        operation.inputKey = GAME_UP;
        operation.secondaryInputKey = GAME_SLOW;
    } else {
        if (!request.contains("direction") || !request["direction"].is_string())
            fail("invalid_request", "player_move requires direction: forward, backward, strafe_left, strafe_right, jump_forward, or sneak_forward");
        const std::string direction = request["direction"].get<std::string>();
        operation.direction = direction;
        if (direction == "forward") operation.inputKey = GAME_UP;
        else if (direction == "backward") operation.inputKey = GAME_DOWN;
        else if (direction == "jump_forward" || direction == "sneak_forward") {
            // Experimental: the modifier keys are engine input assumptions (GAME_SMOVE / GAME_SNEAK).
            operation.inputKey = GAME_UP;
            if (direction == "jump_forward") {
                operation.secondaryInputKey = GAME_SMOVE;
                operation.expectedBodyState = "jump";
                operation.modifierKeyName = "GAME_SMOVE";
            } else {
                operation.secondaryInputKey = GAME_SNEAK;
                operation.expectedBodyState = "sneak";
                operation.modifierKeyName = "GAME_SNEAK";
            }
            operation.bodyStateBefore = player->GetBodyState();
        }
        else if (direction == "strafe_left" || direction == "strafe_right") {
            operation.headingBasedStrafe = true;
            operation.inputKey = GAME_UP;
            if (!unitHorizontalDirection(player->GetAtVectorWorld(), operation.originalHeading))
                fail("movement_unavailable", "player heading is unavailable for lateral movement");
            zVEC3 lateralHeading;
            if (!unitHorizontalDirection(player->GetRightVectorWorld(), lateralHeading))
                fail("movement_unavailable", "player right vector is unavailable for lateral movement");
            if (direction == "strafe_left") {
                lateralHeading.n[0] = -lateralHeading.n[0];
                lateralHeading.n[2] = -lateralHeading.n[2];
            }
            operation.movementHeading = lateralHeading;
        }
        else if (direction == "keys") {
            // Experimental: up to two movement keys from a fixed allowlist, so a local agent can try
            // swim/dive/climb inputs without a rebuild. Success needs an observed body state.
            static const std::pair<const char*, unsigned short> allowedKeys[] = {
                {"GAME_UP", GAME_UP}, {"GAME_DOWN", GAME_DOWN}, {"GAME_STRAFELEFT", GAME_STRAFELEFT},
                {"GAME_STRAFERIGHT", GAME_STRAFERIGHT}, {"GAME_SMOVE", GAME_SMOVE}, {"GAME_SNEAK", GAME_SNEAK},
                {"GAME_SLOW", GAME_SLOW}};
            if (!request.contains("keys") || !request["keys"].is_array() || request["keys"].empty() || request["keys"].size() > 2)
                fail("invalid_request", "direction keys requires keys: one or two names from the movement key allowlist");
            std::string joined;
            unsigned short resolved[2] = {0, 0};
            std::size_t index = 0;
            for (const json& entry : request["keys"]) {
                bool known = false;
                if (entry.is_string())
                    for (const auto& allowed : allowedKeys)
                        if (entry.get<std::string>() == allowed.first) { resolved[index] = allowed.second; known = true; }
                if (!known) fail("invalid_request", "key is not in the movement key allowlist");
                joined += (index ? "+" : "") + entry.get<std::string>();
                ++index;
            }
            operation.inputKey = resolved[0];
            operation.secondaryInputKey = resolved[1];
            operation.modifierKeyName = joined;
            if (!request.contains("expect_body_state"))
                fail("invalid_request", "direction keys requires expect_body_state, because completion alone does not prove the effect");
        }
        else fail("invalid_request", "unsupported player movement direction");
        if (request.contains("expect_body_state")) {
            if (!request["expect_body_state"].is_string())
                fail("invalid_request", "expect_body_state must be a body state name");
            const std::string wanted = request["expect_body_state"].get<std::string>();
            bool knownState = false;
            for (int id = 0; id < devbridge::gameplay::kBsMax; ++id)
                if (devbridge::gameplay::describeBodyState(id).name == wanted) knownState = true;
            if (!knownState) fail("invalid_request", "expect_body_state is not a known body state name");
            operation.expectedBodyState = wanted;
            if (operation.modifierKeyName.empty()) operation.modifierKeyName = "none";
            operation.bodyStateBefore = player->GetBodyState();
        }
    }
    checkRequestControl(id, requestState.deadlineMs);
    operation.savedInputState = zinput->GetState(operation.inputKey) > 0.0f ? 1 : 0;
    operation.savedSecondaryInputState = operation.secondaryInputKey &&
        zinput->GetState(operation.secondaryInputKey) > 0.0f ? 1 : 0;
    operation.inputStateSaved = true;
    pendingPlayerControl = operation;
    if (operation.headingBasedStrafe) player->SetHeadingAtWorld(operation.movementHeading);
    zinput->SetState(operation.inputKey, 1);
}

void processPendingPlayerControl() {
    if (!pendingPlayerControl.active) return;
    if (pendingPlayerControl.settling) {
        processPlayerControlSettlement();
        return;
    }
    const std::string id = pendingPlayerControl.id;
    try {
        checkRequestControl(id, pendingPlayerControl.requestDeadlineMs);
        zCWorld* world = currentWorld();
        oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        if (!world || world != pendingPlayerControl.world) {
            finishPlayerControl(false, "world_changed");
            return;
        }
        if (!player || player != pendingPlayerControl.player || player->IsDead() || player->IsUnconscious()) {
            finishPlayerControl(false, "player_unavailable");
            return;
        }
        if (pendingPlayerControl.walkTo) {
            if (player->GetAttribute(NPC_ATR_HITPOINTS) < pendingPlayerControl.initialPlayerHealth) {
                finishPlayerControl(false, "player_damaged");
                return;
            }
            if (npcHasHostileCombatTarget(player)) {
                finishPlayerControl(false, "combat_started");
                return;
            }
        }
        const std::uint64_t now = unixTimeMs();
        if (!pendingPlayerControl.expectedBodyState.empty()) {
            const int bodyState = player->GetBodyState();
            std::vector<int>& observed = pendingPlayerControl.observedBodyStates;
            if (observed.size() < 16 && std::find(observed.begin(), observed.end(), bodyState) == observed.end())
                observed.push_back(bodyState);
            if (devbridge::gameplay::bodyStateMatchesExpectation(bodyState, pendingPlayerControl.expectedBodyState))
                pendingPlayerControl.modifierEffectObserved = true;
        }
        if (pendingPlayerControl.walkTo && pendingPlayerControl.followActive) {
            // Follow mode: the target position is refreshed from a handle-verified lookup every 200 ms;
            // between lookups the cached position is used and the pointer is not dereferenced.
            if (now >= pendingPlayerControl.followNextCheckMs) {
                zCVob* live = resolveVobHandle(pendingPlayerControl.followTargetId, pendingPlayerControl.world);
                pendingPlayerControl.followTargetPresent = live && live == pendingPlayerControl.followTarget &&
                    !static_cast<oCNpc*>(live)->IsDead();
                if (pendingPlayerControl.followTargetPresent) pendingPlayerControl.followLastPosition = vobPosition(live);
                pendingPlayerControl.followNextCheckMs = now + 200;
            }
            pendingPlayerControl.targetPosition = pendingPlayerControl.followLastPosition;
            const float followDistance = distanceBetween(vobPosition(player), pendingPlayerControl.followLastPosition);
            const auto action = pendingPlayerControl.followController->decide(
                now, pendingPlayerControl.followTargetPresent, followDistance);
            if (action == devbridge::navigation::FollowAction::Lost) {
                finishPlayerControl(false, "follow_target_lost");
                return;
            }
            const bool hold = action == devbridge::navigation::FollowAction::Hold;
            if (hold != pendingPlayerControl.followHold) {
                pendingPlayerControl.followHold = hold;
                zinput->SetState(pendingPlayerControl.inputKey, hold ? 0 : 1);
                // The secondary key is driven only inside the DoAI hook (RAII-restored every frame).
            }
            if (now >= pendingPlayerControl.endMs) {
                finishPlayerControl(true, "follow_completed");
                return;
            }
        } else if (pendingPlayerControl.walkTo) {
            const float distance = distanceBetween(vobPosition(player), pendingPlayerControl.targetPosition);
            if (distance <= pendingPlayerControl.tolerance) {
                finishPlayerControl(true, "target_reached");
                return;
            }
            if (pendingPlayerControl.routeTracker) {
                const devbridge::navigation::Vec3 here{vobPosition(player).n[0], vobPosition(player).n[1], vobPosition(player).n[2]};
                const auto update = pendingPlayerControl.routeTracker->observe(now, here);
                pendingPlayerControl.routeNextIndex = update.nextIndex;
                if (update.status == devbridge::navigation::ProgressStatus::OffRoute ||
                    update.status == devbridge::navigation::ProgressStatus::Stuck) {
                    const bool stuck = update.status == devbridge::navigation::ProgressStatus::Stuck;
                    pendingPlayerControl.routeStatus = stuck ? "stuck" : "off_route";
                    pendingPlayerControl.routeProbe = terrainProbeAhead(pendingPlayerControl.world, player, 120.0f);
                    if (pendingPlayerControl.routeSupervisor) {
                        std::string endReason;
                        if (handleRouteFailure(update, player, now, endReason)) return;   // continuing on a new route
                        finishPlayerControl(false, endReason);
                        return;
                    }
                    finishPlayerControl(false, stuck ? "route_stuck" : "route_off_route");
                    return;
                }
                if (update.status == devbridge::navigation::ProgressStatus::Advancing) {
                    const std::size_t next = static_cast<std::size_t>(std::min<int>(update.nextIndex,
                        static_cast<int>(pendingPlayerControl.routePoints.size()) - 1));
                    const zVEC3& aim = pendingPlayerControl.routePoints[next];
                    zVEC3 unitHeading;
                    const zVEC3 pos = vobPosition(player);
                    if (unitHorizontalDirection(zVEC3(aim.n[0] - pos.n[0], 0.0f, aim.n[2] - pos.n[2]), unitHeading))
                        player->SetHeadingAtWorld(unitHeading);
                }
            } else if (pendingPlayerControl.lastDistance - distance >= 10.0f) {
                pendingPlayerControl.lastDistance = distance;
                pendingPlayerControl.lastProgressMs = now;
            } else if (now - pendingPlayerControl.lastProgressMs >= pendingPlayerControl.stallLimitMs) {
                finishPlayerControl(false, "movement_stalled");
                return;
            }
        }
        if (now >= pendingPlayerControl.endMs) {
            finishPlayerControl(!pendingPlayerControl.walkTo,
                pendingPlayerControl.walkTo ? "movement_timeout" : "duration_elapsed");
            return;
        }
    } catch (const BridgeError& error) {
        const std::string code = error.code;
        finishPlayerControl(false, code == "timeout" ? "movement_timeout" : code);
    } catch (...) {
        finishPlayerControl(false, "movement_failed");
    }
}

json playerTeleport(const json& request, zCWorld* world) {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowPlayerControl)
        fail("capability_disabled", "player control is disabled in local configuration");
    if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame->GetSelfPlayerVob();
    if (!player) fail("player_unavailable", "player NPC is unavailable");
    if (player->IsDead() || player->IsUnconscious()) fail("player_unavailable", "player is dead or unconscious");
    if (request.contains("position") && request.contains("waypoint"))
        fail("invalid_request", "provide position or waypoint, not both");
    zVEC3 target(0, 0, 0);
    std::string teleportApi = "zCVob::SetPositionWorld";
    int engineResult = -1;
    if (request.contains("position")) target = readVec(request.at("position"));
    else if (request.contains("waypoint") && request["waypoint"].is_string() && world->wayNet) {
        const std::string name = request["waypoint"].get<std::string>();
        const std::string encoded = transcode(name, CP_UTF8, 1250);
        zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
        if (!waypoint) fail("waypoint_not_found", "teleport waypoint was not found");
        target = waypoint->GetPositionWorld();
        teleportApi = "oCNpc::BeamTo";
        checkRequestControl(requestState.id, requestState.deadlineMs);
        const zVEC3 before = vobPosition(player);
        engineResult = player->BeamTo(zSTRING(encoded.c_str()));
        if (request.contains("look_at")) {
            const zVEC3 lookAt = readVec(request.at("look_at"));
            const zVEC3 heading(lookAt.n[0] - target.n[0], 0.0f, lookAt.n[2] - target.n[2]);
            zVEC3 unitHeading;
            if (unitHorizontalDirection(heading, unitHeading)) player->SetHeadingAtWorld(unitHeading);
        }
        const zVEC3 after = vobPosition(player);
        return json{{"ok", true}, {"before", vec(before)}, {"requested_position", vec(target)},
            {"actual_position", vec(after)}, {"movement_distance", distanceBetween(before, after)},
            {"teleport_api", teleportApi}, {"engine_result", engineResult},
            {"collision_revalidation", "engine BeamTo"}};
    } else fail("invalid_request", "player_teleport requires position or waypoint");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    const zVEC3 before = vobPosition(player);
    player->SetPositionWorld(target);
    if (request.contains("look_at")) {
        const zVEC3 lookAt = readVec(request.at("look_at"));
        const zVEC3 heading(lookAt.n[0] - target.n[0], 0.0f, lookAt.n[2] - target.n[2]);
        zVEC3 unitHeading;
        if (unitHorizontalDirection(heading, unitHeading)) player->SetHeadingAtWorld(unitHeading);
    }
    const zVEC3 after = vobPosition(player);
    return json{{"ok", true}, {"before", vec(before)}, {"requested_position", vec(target)},
        {"actual_position", vec(after)}, {"movement_distance", distanceBetween(before, after)},
        {"teleport_api", teleportApi}, {"engine_result", engineResult},
        {"collision_revalidation", "next engine movement frame"}};
}

json playerTurn(const json& request, zCWorld* world) {
    const BridgeSettings& settings = bridgeSettings();
    if (!settings.configValid || !settings.allowPlayerControl)
        fail("capability_disabled", "player control is disabled in local configuration");
    if (!world || !ogame) fail("world_not_ready", "no world is currently loaded");
    oCNpc* player = ogame->GetSelfPlayerVob();
    if (!player || player->IsDead() || player->IsUnconscious()) fail("player_unavailable", "player NPC is unavailable");
    if (!request.contains("look_at")) fail("invalid_request", "player_turn requires look_at coordinates");
    const zVEC3 position = vobPosition(player);
    const zVEC3 lookAt = readVec(request.at("look_at"));
    const zVEC3 heading(lookAt.n[0] - position.n[0], 0.0f, lookAt.n[2] - position.n[2]);
    zVEC3 unitHeading;
    if (!unitHorizontalDirection(heading, unitHeading))
        fail("invalid_request", "look_at must differ horizontally from player position");
    checkRequestControl(requestState.id, requestState.deadlineMs);
    player->SetHeadingAtWorld(unitHeading);
    return json{{"ok", true}, {"position", vec(position)}, {"look_at", vec(lookAt)},
        {"heading", vec(player->GetAtVectorWorld())}};
}

void beginScreenshot(const std::string& id) {
    if (pendingScreenshot.active) fail("operation_busy", "a screenshot is already pending");
    pendingScreenshot.active = true;
    pendingScreenshot.id = id;
    pendingScreenshot.filename = "devbridge-" + id + ".tga";
}

void capturePendingScreenshot() {
    if (!pendingScreenshot.active) return;
    const std::string id = pendingScreenshot.id;
    const std::string filename = pendingScreenshot.filename;
    pendingScreenshot = PendingScreenshot{};
    try {
        checkRequestControl(id, requestState.deadlineMs);
        if (!zrenderer) fail("renderer_unavailable", "renderer is unavailable");
        const auto dir = exchangeDirectory();
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        if (ec) fail("screenshot_directory_unavailable", "cannot create screenshot output directory");
        const auto path = dir / std::filesystem::path(filename);
        if (std::filesystem::exists(path, ec)) fail("screenshot_exists", "screenshot path already exists");
        std::unique_ptr<zCTextureConvert> image(zrenderer->CreateTextureConvert());
        if (!image) fail("screenshot_capture_failed", "renderer could not create a texture conversion buffer");
        if (!zrenderer->Vid_GetFrontBufferCopy(*image)) fail("screenshot_capture_failed", "renderer could not copy the front buffer");
        zTRnd_TextureFormat outputFormat = zRND_TEX_FORMAT_BGRA_8888;
        image->ConvertToNewFormat(outputFormat);
        const zCTextureInfo textureInfo = image->GetTextureInfo();
        if (textureInfo.sizeX <= 0 || textureInfo.sizeY <= 0 ||
            textureInfo.sizeX > 65535 || textureInfo.sizeY > 65535 ||
            textureInfo.texFormat != zRND_TEX_FORMAT_BGRA_8888)
            fail("screenshot_capture_failed", "renderer returned an unsupported screenshot buffer");
        const std::size_t pixelBytes = static_cast<std::size_t>(textureInfo.sizeX) *
            static_cast<std::size_t>(textureInfo.sizeY) * 4;
        if (pixelBytes > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            fail("screenshot_capture_failed", "screenshot buffer exceeds the supported size");

        std::vector<unsigned char> pixels(pixelBytes);
        const int rowPitch = textureInfo.sizeX * 4;
        if (!image->CopyTextureDataTo(0, pixels.data(), rowPitch))
            fail("screenshot_capture_failed", "renderer could not copy screenshot pixels");

        unsigned char header[18]{};
        header[2] = 2; // Uncompressed true-color TGA.
        header[12] = static_cast<unsigned char>(textureInfo.sizeX & 0xff);
        header[13] = static_cast<unsigned char>((textureInfo.sizeX >> 8) & 0xff);
        header[14] = static_cast<unsigned char>(textureInfo.sizeY & 0xff);
        header[15] = static_cast<unsigned char>((textureInfo.sizeY >> 8) & 0xff);
        header[16] = 32;
        header[17] = 0x28; // Eight alpha bits, top-left image origin.
        std::ofstream output(path, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!output) fail("screenshot_save_failed", "screenshot output file could not be opened");
        output.write(reinterpret_cast<const char*>(header), sizeof(header));
        output.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixelBytes));
        output.flush();
        if (!output) {
            output.close();
            std::filesystem::remove(path, ec);
            fail("screenshot_save_failed", "screenshot image data could not be written");
        }
        output.close();
        ec.clear();
        const auto bytes = std::filesystem::file_size(path, ec);
        if (ec || bytes == 0) fail("screenshot_save_failed", "screenshot file is missing or empty");
        json response = {{"ok", true}, {"filename", filename}, {"path", path.string()},
            {"format", "TGA"}, {"bytes", bytes}, {"capture_stage", "after_render_blit"}};
        queueResponse(std::move(response), id, "screenshot");
    } catch (const BridgeError& error) {
        queueError(id, "screenshot", error.code, error.what());
    } catch (const std::exception& error) {
        queueError(id, "screenshot", "screenshot_failed", safeErrorText(error.what()));
    } catch (...) {
        queueError(id, "screenshot", "screenshot_failed", "unexpected screenshot error");
    }
}

void finishMonitorImpl(bool success, const std::string& reason) {
    const PendingMonitor finished = pendingMonitor;
    pendingMonitor = PendingMonitor{};
    if (!success) {
        queueError(finished.id, "monitor", reason.empty() ? "monitor_failed" : reason,
                   reason == "world_changed" ? "loaded world changed during monitoring" :
                   reason == "target_not_found" ? "monitored target is no longer available" :
                   reason == "cancelled" ? "monitoring cancelled by client" :
                   reason == "timeout" ? "monitoring deadline expired" : "monitoring failed");
        return;
    }
    json response = {{"ok", true}, {"reason", reason}, {"target_type", finished.targetType},
        {"target", finished.targetName.empty() ? json(nullptr) : json(finished.targetName)},
        {"reference_vob", finished.referenceName.empty() ? json(nullptr) : json(finished.referenceName)},
        {"duration_ms", unixTimeMs() - finished.startMs}, {"sample_count", finished.samples.size()},
        {"stalled", finished.stalled}, {"no_progress_detected", finished.stalled},
        {"samples", finished.samples}};
    if (finished.targetType == "performance") {
        const auto summaryJson = [](const devbridge::diagnostics::SampleSummary& v) {
            return json{{"count", v.count}, {"min", v.min}, {"max", v.max}, {"mean", v.mean},
                        {"stddev", v.stddev}, {"p50", v.p50}, {"p95", v.p95}, {"p99", v.p99}};
        };
        const auto frames = devbridge::diagnostics::summarize(finished.perfFrameMs);
        json performance = {
            {"frames_observed", frames.count}, {"frame_time_ms", summaryJson(frames)},
            {"fps_from_mean_frame_time", devbridge::diagnostics::fpsFromFrameMs(frames.mean)},
            {"fps_from_p95_frame_time", devbridge::diagnostics::fpsFromFrameMs(frames.p95)},
            {"working_set_bytes", summaryJson(devbridge::diagnostics::summarize(finished.perfWorkingSet))},
            {"cpu_percent_of_one_core", summaryJson(devbridge::diagnostics::summarize(finished.perfCpuPercent))},
            {"notes", json::array({
                "frame times are engine timer values per distinct frame while the monitor ran",
                "memory and CPU are for the whole Gothic process, not for the bridge alone",
                "the monitor itself adds a small per-frame cost; compare against a run without it for overhead"})}};
        response["performance"] = std::move(performance);
    }
    if (finished.targetType == "npc" && !finished.referenceName.empty()) {
        // Escort observation: the NPC is the escorted one, reference_vob the player (or another VOb).
        std::vector<devbridge::navigation::EscortSample> escortSamples;
        for (const json& entry : finished.samples) {
            if (!entry.is_object() || !entry.contains("reference_distance")) continue;
            devbridge::navigation::EscortSample sample;
            sample.elapsedMs = entry.value("elapsed_ms", static_cast<std::uint64_t>(0));
            sample.npcPresent = !entry.value("dead", false);
            sample.distance = entry["reference_distance"].get<double>();
            escortSamples.push_back(sample);
        }
        const auto escort = devbridge::navigation::analyzeEscort(escortSamples);
        response["escort_analysis"] = {{"verdict", escort.verdict}, {"sample_count", escort.sampleCount},
            {"max_distance", escort.maxDistance}, {"mean_distance", escort.meanDistance},
            {"time_beyond_close_ms", escort.timeBeyondCloseMs},
            {"longest_beyond_left_behind_ms", escort.longestBeyondLeftBehindMs},
            {"missing_samples", escort.missingSamples},
            {"thresholds", {{"close_distance", 600}, {"left_behind_distance", 2000}, {"left_behind_ms", 5000}}},
            {"note", "observation of distance samples only; the bridge does not command the NPC to follow"}};
    }
    if (finished.targetType == "npc" || finished.targetType == "player") {
        // Heuristic summary over the collected samples (portable analyzer, no engine access).
        std::vector<devbridge::gameplay::NpcSample> npcSamples;
        for (const json& entry : finished.samples) {
            if (!entry.is_object() || !entry.contains("position") || !entry["position"].is_array() ||
                entry["position"].size() != 3) continue;
            devbridge::gameplay::NpcSample sample;
            sample.elapsedMs = entry.value("elapsed_ms", static_cast<std::uint64_t>(0));
            sample.x = entry["position"][0].get<float>();
            sample.y = entry["position"][1].get<float>();
            sample.z = entry["position"][2].get<float>();
            sample.aiState = entry.value("ai_state", std::string{});
            sample.action = entry.value("action", std::string{});
            sample.routine = entry.value("routine", std::string{});
            sample.dead = entry.value("dead", false);
            npcSamples.push_back(std::move(sample));
        }
        const auto report = devbridge::gameplay::analyzeNpcBehavior(npcSamples);
        json findings = json::array();
        for (const auto& finding : report.findings)
            findings.push_back({{"code", finding.code}, {"detail", finding.detail}, {"inference", finding.inference}});
        response["behavior_analysis"] = {
            {"classification", devbridge::gameplay::toString(report.classification)},
            {"method", "heuristic_over_samples"}, {"sample_count", report.sampleCount},
            {"path_length", report.pathLength}, {"net_displacement", report.netDisplacement},
            {"longest_stationary_ms", report.longestStationaryMs}, {"state_changes", report.stateChanges},
            {"routine_changes", report.routineChanges}, {"direction_reversals", report.directionReversals},
            {"distinct_states", report.distinctStates}, {"findings", findings}};
    }
    queueResponse(std::move(response), finished.id, "monitor");
}

void beginMonitor(const json& request, const std::string& id, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    if (pendingMonitor.active) fail("operation_busy", "a monitor request is already active");
    const std::string targetType = request.value("target_type", std::string{});
    if (targetType != "player" && targetType != "npc" && targetType != "mover" && targetType != "daedalus" &&
        targetType != "performance")
        fail("invalid_request", "target_type must be player, npc, mover, daedalus, or performance");
    PendingMonitor monitor;
    monitor.active = true;
    monitor.id = id;
    monitor.targetType = targetType;
    monitor.world = world;
    monitor.startMs = unixTimeMs();
    monitor.endMs = monitor.startMs + static_cast<std::uint64_t>(boundedRequestInt(request, "duration_ms", 5000, 100, 30000));
    monitor.intervalMs = boundedRequestInt(request, "interval_ms", 250, 50, 5000);
    monitor.maxSamples = boundedRequestInt(request, "max_samples", 100, 1, 256);
    monitor.stallLimitMs = static_cast<std::uint64_t>(boundedRequestInt(request, "stagnation_ms", 0, 0, 10000));
    monitor.requestDeadlineMs = requestState.deadlineMs;
    monitor.nextSampleMs = monitor.startMs;
    if (targetType == "performance") {
        if (!ztimer) fail("timer_unavailable", "engine timer is unavailable");
        monitor.perfLastCpu100ns = processCpuTime100ns();
        monitor.perfLastWallMs = monitor.startMs;
        monitor.samples.reserve(static_cast<size_t>(monitor.maxSamples));
        monitor.perfFrameMs.reserve(4096);
        pendingMonitor = std::move(monitor);
        return;
    }
    if (targetType == "daedalus") {
        if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
        if (!request.contains("symbols") || !request["symbols"].is_array() || request["symbols"].empty() ||
            request["symbols"].size() > 8)
            fail("invalid_request", "daedalus monitoring requires 1..8 symbol names in symbols");
        for (const json& entry : request["symbols"]) {
            if (!entry.is_string()) fail("invalid_request", "symbols must contain only strings");
            const std::string name = entry.get<std::string>();
            if (!validSymbolName(name)) fail("invalid_request", "symbol name must be printable ASCII and at most 128 characters");
            const int index = parser->GetIndex(zSTRING(name.c_str()));
            zCPar_Symbol* symbol = index >= 0 ? parser->GetSymbol(index) : nullptr;
            if (!symbol) fail("configured_symbol_missing", "Daedalus symbol was not found");
            const bool supported = symbol->type == zPAR_TYPE_INT || symbol->type == zPAR_TYPE_FLOAT || symbol->type == zPAR_TYPE_STRING;
            if (!supported || (symbol->flags & zPAR_FLAG_CLASSVAR) != 0 || symbol->ele == 0)
                fail("invalid_request", "only global int, float, and string symbols can be monitored");
            monitor.daedalusSymbols.push_back(name);
        }
        if (request.contains("stop_on_change")) {
            if (!request["stop_on_change"].is_boolean()) fail("invalid_request", "stop_on_change must be a boolean");
            monitor.stopOnChange = request["stop_on_change"].get<bool>();
        }
        monitor.samples.reserve(static_cast<size_t>(monitor.maxSamples));
        pendingMonitor = std::move(monitor);
        return;
    }
    if (targetType == "npc" || targetType == "mover") {
        if (!request.contains("target") || !request["target"].is_string())
            fail("invalid_request", "npc and mover monitoring require target name");
        monitor.targetName = request["target"].get<std::string>();
        if (monitor.targetName.empty() || monitor.targetName.size() > 128)
            fail("invalid_request", "monitor target name must contain 1..128 characters");
        zCVob* target = findVobByName(world, monitor.targetName);
        if (!target) fail("target_not_found", "monitored VOb was not found");
        const std::string type = className(target);
        if (targetType == "npc" && type.find("oCNpc") == std::string::npos)
            fail("object_not_npc", "monitor target is not an NPC");
        if (targetType == "mover" && type.find("zCMover") == std::string::npos)
            fail("object_not_mover", "monitor target is not a mover");
    } else {
        monitor.initialPlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        if (!monitor.initialPlayer) fail("player_unavailable", "player NPC is unavailable");
    }
    if (request.contains("reference_vob")) {
        if (!request["reference_vob"].is_string()) fail("invalid_request", "reference_vob must be a string");
        monitor.referenceName = request["reference_vob"].get<std::string>();
        if (!findVobByName(world, monitor.referenceName)) fail("vob_not_found", "reference VOb was not found");
    }
    monitor.samples.reserve(static_cast<size_t>(monitor.maxSamples));
    pendingMonitor = std::move(monitor);
}

// Wrapper: an exception while building the response must still answer the original request id
// (pendingMonitor is reset inside the implementation; audit A1 P3).
void finishMonitor(bool success, const std::string& reason = {}) {
    const std::string requestId = pendingMonitor.id;
    try {
        finishMonitorImpl(success, reason);
    } catch (...) {
        pendingMonitor = PendingMonitor{};
        try { queueError(requestId, "monitor", "monitor_failed", "monitor result could not be built"); } catch (...) {}
    }
}

void processPendingMonitor() {
    if (!pendingMonitor.active) return;
    const std::string id = pendingMonitor.id;
    try {
        checkRequestControl(id, pendingMonitor.requestDeadlineMs);
        zCWorld* world = currentWorld();
        if (!world || world != pendingMonitor.world) {
            finishMonitor(false, "world_changed");
            return;
        }
        const std::uint64_t now = unixTimeMs();
        if (pendingMonitor.targetType == "performance") {
            if (!ztimer) {
                finishMonitor(false, "timer_unavailable");
                return;
            }
            // Record each distinct engine frame (totalTime advances once per frame).
            if (!pendingMonitor.perfSeenFrame || ztimer->totalTime != pendingMonitor.perfLastTotalTime) {
                pendingMonitor.perfSeenFrame = true;
                pendingMonitor.perfLastTotalTime = ztimer->totalTime;
                const double frameMs = static_cast<double>(ztimer->frameTimeFloat);
                if (pendingMonitor.perfFrameMs.size() < 60000) pendingMonitor.perfFrameMs.push_back(frameMs);
                ++pendingMonitor.perfWindowFrames;
                pendingMonitor.perfWindowMaxFrameMs = (std::max)(pendingMonitor.perfWindowMaxFrameMs, frameMs);
            }
            if (now < pendingMonitor.nextSampleMs) return;
            json sample = {{"index", pendingMonitor.samples.size()}, {"elapsed_ms", now - pendingMonitor.startMs}};
            const double frameMs = static_cast<double>(ztimer->frameTimeFloat);
            sample["frame_time_ms"] = frameMs;
            sample["fps"] = devbridge::diagnostics::fpsFromFrameMs(frameMs);
            sample["motion_factor"] = ztimer->factorMotion;
            sample["window_frames"] = pendingMonitor.perfWindowFrames;
            sample["window_max_frame_ms"] = pendingMonitor.perfWindowMaxFrameMs;
            pendingMonitor.perfWindowFrames = 0;
            pendingMonitor.perfWindowMaxFrameMs = 0.0;
            PROCESS_MEMORY_COUNTERS_EX memory{};
            memory.cb = sizeof(memory);
            if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory))) {
                sample["working_set_bytes"] = static_cast<std::uint64_t>(memory.WorkingSetSize);
                sample["private_bytes"] = static_cast<std::uint64_t>(memory.PrivateUsage);
                pendingMonitor.perfWorkingSet.push_back(static_cast<double>(memory.WorkingSetSize));
            }
            const std::uint64_t cpu = processCpuTime100ns();
            // cpu == 0 means GetProcessTimes failed: do not update the baseline (no spurious spike).
            if (cpu != 0 && pendingMonitor.perfLastCpu100ns != 0 && now > pendingMonitor.perfLastWallMs &&
                cpu >= pendingMonitor.perfLastCpu100ns) {
                const double percent = static_cast<double>(cpu - pendingMonitor.perfLastCpu100ns) /
                    (static_cast<double>(now - pendingMonitor.perfLastWallMs) * 10000.0) * 100.0;
                sample["cpu_percent_of_one_core"] = percent;
                pendingMonitor.perfCpuPercent.push_back(percent);
            }
            if (cpu != 0) {
                pendingMonitor.perfLastCpu100ns = cpu;
                pendingMonitor.perfLastWallMs = now;
            }
            pendingMonitor.samples.push_back(std::move(sample));
            pendingMonitor.nextSampleMs = now + static_cast<std::uint64_t>(pendingMonitor.intervalMs);
            const bool sampleLimit = pendingMonitor.samples.size() >= static_cast<size_t>(pendingMonitor.maxSamples);
            if (now >= pendingMonitor.endMs || sampleLimit)
                finishMonitor(true, sampleLimit ? "sample_limit" : "completed");
            return;
        }
        if (now < pendingMonitor.nextSampleMs) return;

        if (pendingMonitor.targetType == "daedalus") {
            if (!parser) {
                finishMonitor(false, "parser_unavailable");
                return;
            }
            json values = json::object();
            for (const std::string& name : pendingMonitor.daedalusSymbols) {
                const int index = parser->GetIndex(zSTRING(name.c_str()));
                zCPar_Symbol* symbol = index >= 0 ? parser->GetSymbol(index) : nullptr;
                if (!symbol) {
                    finishMonitor(false, "target_not_found");
                    return;
                }
                if (symbol->type == zPAR_TYPE_INT) {
                    int value = 0; symbol->GetValue(value, 0); values[name] = value;
                } else if (symbol->type == zPAR_TYPE_FLOAT) {
                    float value = 0.0f; symbol->GetValue(value, 0);
                    values[name] = std::isfinite(value) ? json(value) : json(nullptr);
                } else {
                    zSTRING value; symbol->GetValue(value, 0);
                    std::string text = transcode(value.ToChar(), 1250, CP_UTF8);
                    if (text.size() > 512) text.resize(512);
                    values[name] = text;
                }
            }
            json changed = json::array();
            if (pendingMonitor.daedalusLast.is_object())
                for (auto it = values.begin(); it != values.end(); ++it)
                    if (pendingMonitor.daedalusLast.value(it.key(), json(nullptr)) != it.value()) changed.push_back(it.key());
            json sample = {{"index", pendingMonitor.samples.size()}, {"elapsed_ms", now - pendingMonitor.startMs},
                {"values", values}, {"changed", changed}};
            const bool anyChange = !changed.empty();
            pendingMonitor.daedalusLast = values;
            if (pendingMonitor.stallLimitMs > 0) {
                if (anyChange || !pendingMonitor.hasPosition) pendingMonitor.lastProgressMs = now;
                pendingMonitor.stalled = pendingMonitor.hasPosition &&
                    now - pendingMonitor.lastProgressMs >= pendingMonitor.stallLimitMs;
            }
            pendingMonitor.hasPosition = true;
            pendingMonitor.samples.push_back(std::move(sample));
            pendingMonitor.nextSampleMs = now + static_cast<std::uint64_t>(pendingMonitor.intervalMs);
            const bool sampleLimit = pendingMonitor.samples.size() >= static_cast<size_t>(pendingMonitor.maxSamples);
            if (pendingMonitor.stopOnChange && anyChange) finishMonitor(true, "value_changed");
            else if (pendingMonitor.stalled) finishMonitor(true, "no_progress");
            else if (now >= pendingMonitor.endMs || sampleLimit) finishMonitor(true, sampleLimit ? "sample_limit" : "completed");
            return;
        }

        zCVob* targetVob = nullptr;
        oCNpc* npc = nullptr;
        if (pendingMonitor.targetType == "player") {
            npc = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
            if (npc != pendingMonitor.initialPlayer) {
                finishMonitor(false, "player_changed");
                return;
            }
            targetVob = npc;
        } else {
            targetVob = findVobByName(world, pendingMonitor.targetName);
            if (targetVob && pendingMonitor.targetType == "npc" &&
                className(targetVob).find("oCNpc") != std::string::npos)
                npc = static_cast<oCNpc*>(targetVob);
        }
        if (!targetVob || (pendingMonitor.targetType == "npc" && !npc) ||
            (pendingMonitor.targetType == "player" && (!npc || npc->IsDead()))) {
            finishMonitor(false, "target_not_found");
            return;
        }
        const zVEC3 position = vobPosition(targetVob);
        json sample = {{"index", pendingMonitor.samples.size()}, {"elapsed_ms", now - pendingMonitor.startMs},
            {"name", vobNameUtf8(targetVob)}, {"class", className(targetVob)}, {"position", vec(position)}};
        if (npc) {
            const zSTRING instance = npc->GetInstanceName();
            const zSTRING aiState = npc->state.GetStateInfo();
            sample["instance"] = transcode(instance.ToChar(), 1250, CP_UTF8);
            sample["health"] = npc->GetAttribute(NPC_ATR_HITPOINTS);
            sample["health_max"] = npc->GetAttribute(NPC_ATR_HITPOINTSMAX);
            sample["dead"] = npc->IsDead() != 0;
            sample["ai_state"] = transcode(aiState.ToChar(), 1250, CP_UTF8);
            sample["action"] = transcode(npc->state.curState.name.ToChar(), 1250, CP_UTF8);
            sample["routine"] = transcode(npc->state.GetRoutineName().ToChar(), 1250, CP_UTF8);
            if (npc->human_ai) {
                sample["velocity"] = vec(npc->human_ai->velocity);
                sample["fall_distance_y"] = npc->human_ai->fallDownDistanceY;
                sample["above_floor"] = npc->human_ai->aboveFloor;
                sample["ground_contact"] = npc->human_ai->aboveFloor <= 1.0f &&
                    npc->human_ai->fallDownDistanceY < 1.0f;
            }
        }
        if (pendingMonitor.targetType == "mover") {
            auto* mover = static_cast<zCMover*>(targetVob);
            sample["mover_state"] = static_cast<int>(mover->moverState);
            sample["current_keyframe"] = mover->actKeyframe;
            sample["next_keyframe"] = mover->nextKeyframe;
            sample["keyframe_fraction"] = mover->actKeyframeF;
        }
        if (!pendingMonitor.referenceName.empty()) {
            zCVob* reference = findVobByName(world, pendingMonitor.referenceName);
            if (!reference) {
                finishMonitor(false, "reference_not_found");
                return;
            }
            sample["reference_distance"] = distanceBetween(position, vobPosition(reference));
        }
        if (pendingMonitor.stallLimitMs > 0) {
            if (pendingMonitor.hasPosition && distanceBetween(position, pendingMonitor.lastPosition) >= 10.0f)
                pendingMonitor.lastProgressMs = now;
            else if (!pendingMonitor.hasPosition) pendingMonitor.lastProgressMs = now;
            pendingMonitor.stalled = pendingMonitor.hasPosition &&
                now - pendingMonitor.lastProgressMs >= pendingMonitor.stallLimitMs;
        }
        pendingMonitor.lastPosition = position;
        pendingMonitor.hasPosition = true;
        pendingMonitor.samples.push_back(std::move(sample));
        pendingMonitor.nextSampleMs = now + static_cast<std::uint64_t>(pendingMonitor.intervalMs);

        if (pendingMonitor.stalled || now >= pendingMonitor.endMs ||
            pendingMonitor.samples.size() >= static_cast<size_t>(pendingMonitor.maxSamples))
            finishMonitor(true, pendingMonitor.stalled ? "no_progress" :
                pendingMonitor.samples.size() >= static_cast<size_t>(pendingMonitor.maxSamples) ? "sample_limit" : "completed");
    } catch (const BridgeError& error) {
        finishMonitor(false, error.code);
    } catch (...) {
        finishMonitor(false, "monitor_failed");
    }
}

std::vector<zCWaypoint*> waypointsInWorld(zCWayNet* net) {
    std::vector<zCWaypoint*> result;
    if (!net) return result;
    for (zCListSort<zCWaypoint>* item = net->wplist.next; item; item = item->next) {
        if (item->data) result.push_back(item->data);
        if (result.size() >= 100000) break;
    }
    return result;
}

json waypointSummary(zCWaypoint* waypoint) {
    if (!waypoint) return nullptr;
    const zSTRING name = waypoint->GetName();
    return json{{"name", transcode(name.ToChar(), 1250, CP_UTF8)},
                {"position", vec(waypoint->GetPositionWorld())},
                {"water_depth", waypoint->waterDepth}, {"under_water", waypoint->underWater != 0}};
}

json waypointDetail(zCWaypoint* waypoint) {
    if (!waypoint) fail("waypoint_not_found", "waypoint was not found");
    json edges = json::array();
    int edgeCount = 0;
    for (zCList<zCWay>* item = waypoint->wayList.next; item && edgeCount < 512; item = item->next) {
        zCWay* way = item->data;
        if (!way) continue;
        zCWaypoint* goal = way->GetGoalWaypoint(waypoint);
        json edge = {{"target", waypointSummary(goal)}, {"cost", way->cost},
            {"length", way->GetLength()}, {"chasm", way->chasm != 0},
            {"chasm_depth", way->chasmDepth}, {"jump", way->jump != 0}};
        edges.push_back(std::move(edge));
        ++edgeCount;
    }
    json result = waypointSummary(waypoint);
    result["connections"] = std::move(edges);
    result["connection_count"] = edgeCount;
    result["connections_truncated"] = edgeCount >= 512;
    return result;
}

json waypointSearch(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    const std::string contains = request.value("name_contains", std::string{});
    const std::string exact = request.value("name", std::string{});
    if (contains.size() > 128 || contains.find('\0') != std::string::npos)
        fail("invalid_request", "name_contains must be at most 128 characters");
    if (exact.size() > 128 || exact.find('\0') != std::string::npos)
        fail("invalid_request", "name must be at most 128 characters");
    const int limit = boundedRequestInt(request, "limit", 64, 1, 256);
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const std::string containsEncoded = transcode(contains, CP_UTF8, 1250);
    const std::string exactEncoded = transcode(exact, CP_UTF8, 1250);
    json rows = json::array();
    int matched = 0;
    const auto waypoints = waypointsInWorld(world->wayNet);
    for (zCWaypoint* waypoint : waypoints) {
        const zSTRING name = waypoint->GetName();
        if ((!containsEncoded.empty() && std::string(name.ToChar()).find(containsEncoded) == std::string::npos) ||
            (!exactEncoded.empty() && std::string(name.ToChar()) != exactEncoded)) continue;
        if (matched >= offset && rows.size() < static_cast<size_t>(limit)) rows.push_back(waypointDetail(waypoint));
        ++matched;
    }
    return json{{"ok", true}, {"results", std::move(rows)}, {"total_matches", matched},
                {"offset", offset}, {"limit", limit}, {"waypoint_count", waypoints.size()}};
}

json waypointInspect(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    if (!request.contains("name") || !request["name"].is_string())
        fail("invalid_request", "waypoint_inspect requires a waypoint name");
    const std::string name = request["name"].get<std::string>();
    if (name.empty() || name.size() > 128 || name.find('\0') != std::string::npos)
        fail("invalid_request", "waypoint name must contain 1..128 characters");
    const std::string encoded = transcode(name, CP_UTF8, 1250);
    zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
    if (!waypoint) fail("waypoint_not_found", "waypoint was not found");
    json result = waypointDetail(waypoint);
    result["ok"] = true;
    return result;
}

json waynetLocalGraph(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    if (!request.contains("center") || !request["center"].is_string())
        fail("invalid_request", "waynet_local_graph requires a center waypoint name");
    const std::string centerName = request["center"].get<std::string>();
    if (centerName.empty() || centerName.size() > 128 || centerName.find('\0') != std::string::npos)
        fail("invalid_request", "center waypoint name must contain 1..128 characters");
    const std::string encoded = transcode(centerName, CP_UTF8, 1250);
    zCWaypoint* center = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
    if (!center) fail("waypoint_not_found", "center waypoint was not found");
    const int depthLimit = boundedRequestInt(request, "depth", 2, 0, 8);
    const int nodeLimit = boundedRequestInt(request, "max_nodes", 64, 1, 256);
    struct Node { zCWaypoint* waypoint; int depth; };
    std::queue<Node> queue;
    std::unordered_set<zCWaypoint*> visited;
    std::vector<json> rows;
    queue.push(Node{center, 0});
    visited.insert(center);
    bool truncated = false;
    while (!queue.empty()) {
        checkRequestControl(requestState.id, requestState.deadlineMs);
        if (static_cast<int>(rows.size()) >= nodeLimit) { truncated = true; break; }
        const Node node = queue.front();
        queue.pop();
        json row = waypointDetail(node.waypoint);
        row["depth"] = node.depth;
        rows.push_back(std::move(row));
        if (node.depth >= depthLimit) continue;
        for (zCList<zCWay>* item = node.waypoint->wayList.next; item; item = item->next) {
            zCWay* way = item->data;
            if (!way) continue;
            zCWaypoint* next = way->GetGoalWaypoint(node.waypoint);
            if (next && visited.insert(next).second) queue.push(Node{next, node.depth + 1});
        }
    }
    const size_t nodeCount = rows.size();
    return json{{"ok", true}, {"center", waypointSummary(center)}, {"depth", depthLimit},
        {"nodes", std::move(rows)}, {"node_count", nodeCount}, {"truncated", truncated},
        {"graph_direction", "WayNet adjacency as exposed by each waypoint"},
        {"physical_walkability_verified", false}};
}

json waynetNearest(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    zVEC3 position(0, 0, 0);
    if (request.contains("position")) position = readVec(request.at("position"));
    else if (request.contains("vob") && request["vob"].is_string()) {
        zCVob* vob = findVobByName(world, request["vob"].get<std::string>());
        if (!vob) fail("vob_not_found", "VOb was not found");
        position = vobPosition(vob);
    } else fail("invalid_request", "waynet_nearest requires position or vob");
    zCWaypoint* nearest = world->wayNet->GetNearestWaypoint(position);
    if (!nearest) fail("waypoint_not_found", "WayNet has no nearest waypoint");
    json result = waypointDetail(nearest);
    result["ok"] = true;
    result["query_position"] = vec(position);
    result["distance"] = distanceBetween(position, nearest->GetPositionWorld());
    return result;
}

json waynetCheck(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    const auto waypoints = waypointsInWorld(world->wayNet);
    std::unordered_set<zCWaypoint*> members(waypoints.begin(), waypoints.end());
    std::unordered_map<zCWaypoint*, int> degree;
    for (zCWaypoint* waypoint : waypoints) degree.emplace(waypoint, 0);
    int edgeCount = 0, isolatedCount = 0, danglingCount = 0;
    json isolated = json::array(), dangling = json::array();
    for (zCWaypoint* waypoint : waypoints) {
        for (zCList<zCWay>* item = waypoint->wayList.next; item; item = item->next) {
            if (!item->data) continue;
            ++edgeCount;
            zCWaypoint* goal = item->data->GetGoalWaypoint(waypoint);
            if (!goal || members.find(goal) == members.end()) {
                ++danglingCount;
                if (dangling.size() < 64) dangling.push_back(waypointSummary(waypoint));
            } else {
                ++degree[waypoint];
                ++degree[goal];
            }
        }
    }
    for (zCWaypoint* waypoint : waypoints) if (degree[waypoint] == 0) {
        ++isolatedCount;
        if (isolated.size() < 128) isolated.push_back(waypointSummary(waypoint));
    }
    const int componentLimit = boundedRequestInt(request, "component_scan_limit", 100000, 1, 100000);
    std::unordered_map<zCWaypoint*, std::vector<zCWaypoint*>> adjacency;
    std::unordered_set<zCWaypoint*> visited;
    json components = json::array();
    int componentCount = 0, nonIsolatedComponents = 0;
    const size_t waypointLimit = std::min(waypoints.size(), static_cast<size_t>(componentLimit));
    for (size_t i = 0; i < waypointLimit; ++i) {
        zCWaypoint* waypoint = waypoints[i];
        if (!visited.insert(waypoint).second) continue;
        std::queue<zCWaypoint*> queue;
        queue.push(waypoint);
        int componentSize = 0;
        json samples = json::array();
        while (!queue.empty()) {
            zCWaypoint* current = queue.front(); queue.pop();
            ++componentSize;
            if (samples.size() < 8) samples.push_back(waypointSummary(current));
            for (zCList<zCWay>* item = current->wayList.next; item; item = item->next) {
                zCWay* way = item->data;
                zCWaypoint* next = way ? way->GetGoalWaypoint(current) : nullptr;
                if (next && members.count(next) && visited.insert(next).second) queue.push(next);
            }
        }
        ++componentCount;
        if (componentSize > 1) ++nonIsolatedComponents;
        if (components.size() < 128)
            components.push_back(json{{"size", componentSize}, {"sample_waypoints", std::move(samples)}});
    }
    return json{{"ok", true}, {"waypoint_count", waypoints.size()}, {"directed_edge_count", edgeCount},
        {"isolated_count", isolatedCount}, {"isolated_waypoints", std::move(isolated)},
        {"dangling_edge_count", danglingCount}, {"dangling_from", std::move(dangling)},
        {"isolated_list_truncated", isolatedCount > 128}, {"dangling_list_truncated", danglingCount > 64},
        {"weak_component_count", componentCount}, {"non_isolated_component_count", nonIsolatedComponents},
        {"weak_components", std::move(components)},
        {"components_truncated", waypoints.size() > waypointLimit || componentCount > 128},
        {"component_scan_limit", componentLimit}};
}

// v0.5.5: planner mode of waynet_route (alternatives, avoid_waypoints). The legacy Dijkstra
// below stays the default so existing clients keep byte-compatible behaviour.
struct WaynetGraphData {
    devbridge::navigation::Graph graph;
    std::unordered_map<zCWaypoint*, int> indexOf;
};

WaynetGraphData buildWaynetGraph(const std::vector<zCWaypoint*>& waypoints) {
    namespace nav = devbridge::navigation;
    WaynetGraphData data;
    data.indexOf.reserve(waypoints.size());
    for (zCWaypoint* waypoint : waypoints) {
        const zVEC3 position = waypoint->GetPositionWorld();
        data.indexOf[waypoint] = data.graph.addNode(nav::Vec3{position.n[0], position.n[1], position.n[2]});
    }
    for (zCWaypoint* waypoint : waypoints) {
        for (zCList<zCWay>* item = waypoint->wayList.next; item; item = item->next) {
            zCWay* way = item->data;
            if (!way) continue;
            zCWaypoint* next = way->GetGoalWaypoint(waypoint);
            const auto to = next ? data.indexOf.find(next) : data.indexOf.end();
            if (to == data.indexOf.end()) continue;
            const double weight = way->cost > 0 ? static_cast<double>(way->cost) :
                static_cast<double>(distanceBetween(waypoint->GetPositionWorld(), next->GetPositionWorld()));
            data.graph.addEdge(data.indexOf[waypoint], to->second, weight);
        }
    }
    return data;
}

// Doors and ladders (oCMobDoor / oCMobLadder) near a graph edge. The association is geometric
// (distance from the mob to the edge segment) and therefore a heuristic: the WayNet itself carries
// no passage information.
struct PassageScan {
    std::vector<devbridge::navigation::Passage> passages;
    std::vector<std::string> vobIds;
    bool truncated = false;
};

PassageScan scanPassages(zCWorld* world, const devbridge::navigation::Graph& graph, float radius) {
    namespace nav = devbridge::navigation;
    PassageScan scan;
    if (!world || !oCMobInter::classDef) return scan;
    zCArray<zCVob*> vobs;
    world->SearchVobListByBaseClass(oCMobInter::classDef, vobs, &world->globalVobTree);
    const auto started = std::chrono::steady_clock::now();
    for (int i = 0; i < std::max(0, vobs.numInArray); ++i) {
        zCVob* vob = vobs[i];
        const std::string cls = vob ? className(vob) : std::string{};
        const bool door = cls == "oCMobDoor";
        const bool ladder = cls == "oCMobLadder";
        if (!door && !ladder) continue;
        if (scan.passages.size() >= 512 ||
            std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(60)) {
            scan.truncated = true;
            break;
        }
        const zVEC3 position = vobPosition(vob);
        const nav::Vec3 p{position.n[0], position.n[1], position.n[2]};
        std::vector<std::pair<double, std::pair<int, int>>> closeEdges;
        for (int a = 0; a < graph.nodeCount(); ++a)
            for (const nav::Edge& edge : graph.adjacency[static_cast<std::size_t>(a)]) {
                if (edge.to < 0 || edge.to >= graph.nodeCount() || edge.to == a) continue;
                if (edge.to < a) {
                    // Pair seen from the higher node: skip it when the reverse edge exists (it is handled when
                    // iterating the lower node); keep it when this direction is the only one.
                    bool reverseExists = false;
                    for (const nav::Edge& back : graph.adjacency[static_cast<std::size_t>(edge.to)])
                        if (back.to == a) { reverseExists = true; break; }
                    if (reverseExists) continue;
                }
                const int lo = std::min(a, edge.to), hi = std::max(a, edge.to);
                const double d = nav::distanceToSegment(p, graph.positions[static_cast<std::size_t>(lo)],
                                                        graph.positions[static_cast<std::size_t>(hi)]);
                if (d <= radius) closeEdges.push_back({d, {lo, hi}});
            }
        std::sort(closeEdges.begin(), closeEdges.end());
        if (closeEdges.size() > 3) closeEdges.resize(3);
        for (const auto& entry : closeEdges) {
            scan.passages.push_back({entry.second.first, entry.second.second,
                door ? nav::PassageKind::Door : nav::PassageKind::Ladder, vobNameUtf8(vob)});
            scan.vobIds.push_back(vobHandle(vob));
        }
    }
    return scan;
}

json passageJson(const devbridge::navigation::Passage& passage, const std::vector<zCWaypoint*>& waypoints,
                 const std::string& vobId) {
    return json{{"from", waypointSummary(waypoints[static_cast<std::size_t>(passage.from)])["name"]},
                {"to", waypointSummary(waypoints[static_cast<std::size_t>(passage.to)])["name"]},
                {"kind", devbridge::navigation::toString(passage.kind)}, {"vob_id", vobId}, {"vob_name", passage.vobName},
                {"suggested_command", "vob_interact"}, {"association", "geometric_heuristic"}};
}

json waynetPlannedRoute(const json& request, zCWorld* world, zCWaypoint* start, zCWaypoint* target,
                        const std::vector<zCWaypoint*>& waypoints, int limit) {
    namespace nav = devbridge::navigation;
    WaynetGraphData data = buildWaynetGraph(waypoints);
    const nav::Graph& graph = data.graph;
    std::unordered_map<zCWaypoint*, int>& indexOf = data.indexOf;
    nav::PlanOptions options;
    options.maxExpanded = limit;
    json avoided = json::array();
    if (request.contains("avoid_waypoints")) {
        if (!request["avoid_waypoints"].is_array() || request["avoid_waypoints"].size() > 64)
            fail("invalid_request", "avoid_waypoints must be an array of at most 64 waypoint names");
        for (const json& entry : request["avoid_waypoints"]) {
            if (!entry.is_string()) fail("invalid_request", "avoid_waypoints must contain only strings");
            const std::string name = entry.get<std::string>();
            if (name.empty() || name.size() > 128) fail("invalid_request", "waypoint names must contain 1..128 characters");
            const std::string encoded = transcode(name, CP_UTF8, 1250);
            zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
            const auto found = waypoint ? indexOf.find(waypoint) : indexOf.end();
            if (found == indexOf.end()) fail("waypoint_not_found", "avoid_waypoints entry is not in the current WayNet");
            options.blockedNodes.insert(found->second);
            avoided.push_back(name);
        }
    }
    // avoid_edges: [["WP_A","WP_B"], ...] blocks the edge in both directions (client-side re-planning
    // after a stuck segment: pass the segment that failed).
    json avoidedEdges = json::array();
    if (request.contains("avoid_edges")) {
        if (!request["avoid_edges"].is_array() || request["avoid_edges"].size() > 64)
            fail("invalid_request", "avoid_edges must be an array of at most 64 waypoint name pairs");
        for (const json& entry : request["avoid_edges"]) {
            if (!entry.is_array() || entry.size() != 2 || !entry[0].is_string() || !entry[1].is_string())
                fail("invalid_request", "avoid_edges entries must be [from, to] waypoint names");
            int nodes[2] = {-1, -1};
            for (int k = 0; k < 2; ++k) {
                const std::string name = entry[static_cast<std::size_t>(k)].get<std::string>();
                if (name.empty() || name.size() > 128) fail("invalid_request", "waypoint names must contain 1..128 characters");
                zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(transcode(name, CP_UTF8, 1250).c_str()));
                const auto found = waypoint ? indexOf.find(waypoint) : indexOf.end();
                if (found == indexOf.end()) fail("waypoint_not_found", "avoid_edges entry is not in the current WayNet");
                nodes[k] = found->second;
            }
            options.blockedEdges.insert({nodes[0], nodes[1]});
            options.blockedEdges.insert({nodes[1], nodes[0]});
            avoidedEdges.push_back(entry);
        }
    }
    const int alternatives = boundedRequestInt(request, "alternatives", 1, 1, 5);
    const std::vector<nav::Route> routes = nav::planAlternatives(graph, indexOf[start], indexOf[target], alternatives, options);
    if (routes.empty())
        return json{{"ok", true}, {"found", false}, {"algorithm", "Dijkstra over WayNet edges (portable planner)"},
            {"avoided_waypoints", avoided}, {"avoided_edges", avoidedEdges}, {"physical_walkability_verified", false}};
    const auto stepsOf = [&waypoints](const nav::Route& route) {
        json steps = json::array();
        for (const int node : route.nodes) steps.push_back(waypointSummary(waypoints[static_cast<std::size_t>(node)]));
        return steps;
    };
    PassageScan passages;
    const bool includePassages = request.value("include_passages", false);
    if (includePassages)
        passages = scanPassages(world, graph, boundedRequestFloat(request, "passage_radius", 150.0f, 50.0f, 500.0f));
    const auto passagesOf = [&](const nav::Route& route) {
        json rows = json::array();
        for (std::size_t i = 0; i + 1 < route.nodes.size(); ++i)
            for (std::size_t k = 0; k < passages.passages.size(); ++k) {
                const nav::Passage& passage = passages.passages[k];
                const bool match = (passage.from == route.nodes[i] && passage.to == route.nodes[i + 1]) ||
                                   (passage.to == route.nodes[i] && passage.from == route.nodes[i + 1]);
                if (!match) continue;
                json row = passageJson(passage, waypoints, passages.vobIds[k]);
                row["step_index"] = i;
                rows.push_back(std::move(row));
            }
        return rows;
    };
    json result = {{"ok", true}, {"found", true}, {"cost", routes[0].cost}, {"steps", stepsOf(routes[0])},
        {"expanded", routes[0].expanded}, {"truncated", false},
        {"algorithm", "Dijkstra over WayNet edges (portable planner)"}, {"avoided_waypoints", avoided},
        {"avoided_edges", avoidedEdges}, {"physical_walkability_verified", false}};
    if (includePassages) {
        result["passages"] = passagesOf(routes[0]);
        result["passage_scan"] = {{"mobs_matched_edges", passages.passages.size()}, {"truncated", passages.truncated},
            {"note", "doors and ladders are associated with edges by distance; the graph has no passage data"}};
    }
    json alternativeRows = json::array();
    for (std::size_t i = 0; i < routes.size(); ++i) {
        json row = {{"index", i}, {"cost", routes[i].cost}, {"step_count", routes[i].nodes.size()},
            {"overlap_with_primary", i == 0 ? 1.0 : nav::routeOverlap(routes[0], routes[i])},
            {"steps", stepsOf(routes[i])}};
        if (includePassages) row["passages"] = passagesOf(routes[i]);
        alternativeRows.push_back(std::move(row));
    }
    result["alternatives"] = alternativeRows;
    return result;
}

void setupRouteReplan(PendingPlayerControl& operation, const json& request, zCWorld* world) {
    namespace nav = devbridge::navigation;
    const json& replan = request.at("replan");
    if (!replan.is_object()) fail("invalid_request", "replan must be an object");
    if (!world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    const json& route = request.at("route");
    nav::SupervisorOptions options;
    options.maxReplans = boundedRequestInt(replan, "max_replans", 2, 1, 5);
    const std::string policy = replan.value("passage_policy", std::string("report"));
    if (policy != "report" && policy != "avoid") fail("invalid_request", "passage_policy must be report or avoid");
    options.passagePolicy = policy == "avoid" ? nav::PassagePolicy::Avoid : nav::PassagePolicy::Report;
    const std::vector<zCWaypoint*> waypoints = waypointsInWorld(world->wayNet);
    WaynetGraphData data = buildWaynetGraph(waypoints);
    std::vector<int> nodes;
    for (const json& entry : route) {
        if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string())
            fail("invalid_request", "replan requires route entries with waypoint names (use waynet_route steps)");
        const std::string name = entry["name"].get<std::string>();
        zCWaypoint* waypoint = name.empty() || name.size() > 128 ? nullptr :
            world->wayNet->GetWaypoint(zSTRING(transcode(name, CP_UTF8, 1250).c_str()));
        const auto found = waypoint ? data.indexOf.find(waypoint) : data.indexOf.end();
        if (found == data.indexOf.end()) fail("waypoint_not_found", "route entry is not in the current WayNet");
        nodes.push_back(found->second);
    }
    PassageScan scan = scanPassages(world, data.graph, boundedRequestFloat(replan, "passage_radius", 150.0f, 50.0f, 500.0f));
    operation.routeSupervisor = std::make_shared<nav::RouteSupervisor>(
        std::move(data.graph), nodes.back(), scan.passages, options);
    operation.routePassageScanTruncated = scan.truncated;
    operation.routePassages = std::move(scan.passages);
    operation.routePassageVobIds = std::move(scan.vobIds);
    operation.routeGraphWaypoints = waypoints;
    operation.routeWayNet = world->wayNet;
    operation.routeWorldGeneration = vobHandleRegistry.worldGeneration;
    operation.routeNodes = std::move(nodes);
}

bool handleRouteFailure(const devbridge::navigation::ProgressUpdate& update, zCVob* player,
                        std::uint64_t now, std::string& endReason) {
    namespace nav = devbridge::navigation;
    PendingPlayerControl& op = pendingPlayerControl;
    // The cached zCWaypoint* are only valid for the WayNet they were taken from (audit A1 P2).
    zCWorld* liveWorld = currentWorld();
    if (!liveWorld || !liveWorld->wayNet || static_cast<const void*>(liveWorld->wayNet) != op.routeWayNet ||
        op.routeWorldGeneration != vobHandleRegistry.worldGeneration || op.routeGraphWaypoints.empty()) {
        endReason = "world_changed";
        return false;
    }
    const int count = static_cast<int>(op.routeNodes.size());
    const int fromIndex = std::clamp(update.segmentFrom, 0, count - 1);
    const int toIndex = std::clamp(update.segmentTo, 0, count - 1);
    // Nearest graph node to the player is where the new route starts.
    const zVEC3 here = vobPosition(player);
    int current = op.routeNodes[static_cast<std::size_t>(fromIndex)];
    float best = 1e30f;
    for (std::size_t i = 0; i < op.routeGraphWaypoints.size(); ++i) {
        const float d = distanceBetween(here, op.routeGraphWaypoints[i]->GetPositionWorld());
        if (d < best) { best = d; current = static_cast<int>(i); }
    }
    const int segmentFrom = op.routeNodes[static_cast<std::size_t>(fromIndex)];
    const int segmentTo = op.routeNodes[static_cast<std::size_t>(toIndex)];
    nav::SupervisorDecision decision = op.routeSupervisor->onFailure(segmentFrom, segmentTo, current);
    const auto nameOf = [&op](int node) {
        return waypointSummary(op.routeGraphWaypoints[static_cast<std::size_t>(node)])["name"];
    };
    json entry = {{"at_ms", now}, {"action", nav::toString(decision.action)}, {"failed_status", op.routeStatus},
                  {"segment_from", nameOf(segmentFrom)}, {"segment_to", nameOf(segmentTo)},
                  {"restart_node", nameOf(current)}};
    if (decision.hasPassage) {
        std::string vobId;
        for (std::size_t k = 0; k < op.routePassages.size(); ++k)
            if (op.routePassages[k].vobName == decision.passage.vobName &&
                op.routePassages[k].from == decision.passage.from && op.routePassages[k].to == decision.passage.to)
                vobId = op.routePassageVobIds[k];
        entry["passage"] = passageJson(decision.passage, op.routeGraphWaypoints, vobId);
        if (decision.action == nav::SupervisorAction::PassageBlocked) op.routeBlockedPassage = entry["passage"];
    }
    if (decision.action == nav::SupervisorAction::Replanned) entry["new_route_nodes"] = decision.route.nodes.size();
    op.routeReplans.push_back(std::move(entry));
    if (decision.action == nav::SupervisorAction::Replanned) {
        std::vector<nav::Vec3> points;
        op.routePoints.clear();
        for (const int node : decision.route.nodes) {
            const zVEC3 position = op.routeGraphWaypoints[static_cast<std::size_t>(node)]->GetPositionWorld();
            op.routePoints.push_back(position);
            points.push_back({position.n[0], position.n[1], position.n[2]});
        }
        if (points.size() == 1) {
            // The nearest node already is the goal node: walk the last metres from here to it.
            const zVEC3 goal = op.routePoints.front();
            op.routePoints.clear();
            op.routePoints.push_back(here);
            op.routePoints.push_back(goal);
            points = {{here.n[0], here.n[1], here.n[2]}, {goal.n[0], goal.n[1], goal.n[2]}};
            decision.route.nodes.push_back(decision.route.nodes.front());
        }
        if (points.size() < 2) { endReason = "route_no_alternative"; return false; }
        op.routeNodes = decision.route.nodes;
        op.routeTracker = std::make_shared<nav::RouteTracker>(std::move(points), op.tolerance,
                                                              op.routeOffRouteDistance, op.stallLimitMs);
        op.routeNextIndex = 1;
        op.routeStatus = "advancing";
        op.lastProgressMs = now;
        return true;
    }
    endReason = decision.action == nav::SupervisorAction::PassageBlocked ? "route_blocked_by_passage" :
        decision.action == nav::SupervisorAction::ReplanLimit ? "route_replan_limit" : "route_no_alternative";
    return false;
}

json waynetRoute(const json& request, zCWorld* world) {
    if (!world || !world->wayNet) fail("waynet_unavailable", "WayNet is unavailable");
    if (!request.contains("start") || !request["start"].is_string() ||
        !request.contains("target") || !request["target"].is_string())
        fail("invalid_request", "waynet_route requires start and target waypoint names");
    const std::string startName = request["start"].get<std::string>();
    const std::string targetName = request["target"].get<std::string>();
    if (startName.empty() || targetName.empty() || startName.size() > 128 || targetName.size() > 128)
        fail("invalid_request", "waypoint names must contain 1..128 characters");
    const std::string startEncoded = transcode(startName, CP_UTF8, 1250);
    const std::string targetEncoded = transcode(targetName, CP_UTF8, 1250);
    const zSTRING startZ(startEncoded.c_str()), targetZ(targetEncoded.c_str());
    zCWaypoint* start = world->wayNet->GetWaypoint(startZ);
    zCWaypoint* target = world->wayNet->GetWaypoint(targetZ);
    if (!start || !target) fail("waypoint_not_found", "start or target waypoint was not found");
    const auto waypoints = waypointsInWorld(world->wayNet);
    const int limit = boundedRequestInt(request, "max_nodes", static_cast<int>(std::min<size_t>(waypoints.size(), 20000)),
                                         1, 100000);
    std::unordered_set<zCWaypoint*> members(waypoints.begin(), waypoints.end());
    if (!members.count(start) || !members.count(target)) fail("waypoint_not_found", "waypoint is not in the current WayNet");
    if (request.contains("alternatives") || request.contains("avoid_waypoints") ||
        request.contains("avoid_edges") || request.value("include_passages", false))
        return waynetPlannedRoute(request, world, start, target, waypoints, limit);
    struct Entry { double cost; zCWaypoint* waypoint; bool operator>(const Entry& rhs) const { return cost > rhs.cost; } };
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    std::unordered_map<zCWaypoint*, double> costs;
    std::unordered_map<zCWaypoint*, zCWaypoint*> parents;
    costs[start] = 0.0;
    parents[start] = nullptr;
    open.push(Entry{0.0, start});
    int expanded = 0;
    while (!open.empty() && expanded < limit) {
        const Entry current = open.top(); open.pop();
        const auto currentCost = costs.find(current.waypoint);
        if (currentCost == costs.end() || current.cost != currentCost->second) continue;
        ++expanded;
        if (current.waypoint == target) break;
        for (zCList<zCWay>* item = current.waypoint->wayList.next; item; item = item->next) {
            zCWay* way = item->data;
            if (!way) continue;
            zCWaypoint* next = way->GetGoalWaypoint(current.waypoint);
            if (!next || !members.count(next)) continue;
            double weight = way->cost > 0 ? static_cast<double>(way->cost) :
                static_cast<double>(distanceBetween(current.waypoint->GetPositionWorld(), next->GetPositionWorld()));
            if (!std::isfinite(weight) || weight < 0.0) continue;
            const double candidate = current.cost + weight;
            const auto known = costs.find(next);
            if (known == costs.end() || candidate < known->second) {
                costs[next] = candidate;
                parents[next] = current.waypoint;
                open.push(Entry{candidate, next});
            }
        }
    }
    if (parents.find(target) == parents.end())
        return json{{"ok", true}, {"found", false}, {"expanded", expanded},
            {"truncated", !open.empty() && expanded >= limit}, {"algorithm", "Dijkstra over WayNet edges"},
            {"physical_walkability_verified", false}};
    std::vector<zCWaypoint*> route;
    for (zCWaypoint* node = target; node; node = parents[node]) route.push_back(node);
    std::reverse(route.begin(), route.end());
    json steps = json::array();
    for (zCWaypoint* waypoint : route) steps.push_back(waypointSummary(waypoint));
    return json{{"ok", true}, {"found", true}, {"cost", costs[target]}, {"steps", std::move(steps)},
        {"expanded", expanded}, {"truncated", false}, {"algorithm", "Dijkstra over WayNet edges"},
        {"physical_walkability_verified", false}};
}

const char* daedalusTypeName(unsigned int type) {
    switch (type) {
    case zPAR_TYPE_VOID: return "void";
    case zPAR_TYPE_FLOAT: return "float";
    case zPAR_TYPE_INT: return "int";
    case zPAR_TYPE_STRING: return "string";
    case zPAR_TYPE_CLASS: return "class";
    case zPAR_TYPE_FUNC: return "function";
    case zPAR_TYPE_PROTOTYPE: return "prototype";
    case zPAR_TYPE_INSTANCE: return "instance";
    default: return "unknown";
    }
}

json daedalusSymbolInfo(zCPar_Symbol* symbol, int index) {
    if (!symbol) return nullptr;
    const zSTRING name = symbol->name;
    json result = {{"name", transcode(name.ToChar(), 1250, CP_UTF8)}, {"index", index},
        {"type", daedalusTypeName(symbol->type)}, {"type_id", static_cast<int>(symbol->type)},
        {"element_count", static_cast<int>(symbol->ele)},
        {"constant", (symbol->flags & zPAR_FLAG_CONST) != 0},
        {"class_variable", (symbol->flags & zPAR_FLAG_CLASSVAR) != 0},
        {"flags", static_cast<int>(symbol->flags)},
        {"value_read_supported", symbol->type == zPAR_TYPE_INT || symbol->type == zPAR_TYPE_FLOAT || symbol->type == zPAR_TYPE_STRING}};
    if (symbol->parent) {
        const zSTRING parentName = symbol->parent->name;
        result["parent"] = transcode(parentName.ToChar(), 1250, CP_UTF8);
    } else result["parent"] = nullptr;
    return result;
}

json daedalusSearch(const json& request) {
    if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
    const std::string contains = request.value("name_contains", std::string{});
    if (contains.size() > 128 || contains.find('\0') != std::string::npos)
        fail("invalid_request", "name_contains must be at most 128 characters");
    const int limit = boundedRequestInt(request, "limit", 64, 1, 256);
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int scanLimit = boundedRequestInt(request, "scan_limit", 20000, 1, 100000);
    json rows = json::array();
    int scanned = 0, matches = 0;
    const auto scanStart = std::chrono::steady_clock::now();
    bool timeLimited = false;
    zCPar_Symbol* symbol = parser->symtab.firstsym;
    for (; symbol && scanned < scanLimit; symbol = symbol->next) {
        if ((scanned & 63) == 0) {
            checkRequestControl(requestState.id, requestState.deadlineMs);
            if (std::chrono::steady_clock::now() - scanStart >= std::chrono::milliseconds(15)) {
                timeLimited = true;
                break;
            }
        }
        ++scanned;
        const zSTRING name = symbol->name;
        const std::string text = transcode(name.ToChar(), 1250, CP_UTF8);
        if (contains.empty() || text.find(contains) != std::string::npos) {
            if (matches >= offset && rows.size() < static_cast<size_t>(limit))
                rows.push_back(daedalusSymbolInfo(symbol, parser->GetIndex(name)));
            ++matches;
        }
    }
    return json{{"ok", true}, {"results", std::move(rows)}, {"matches_found", matches},
        {"symbols_scanned", scanned}, {"scan_limit", scanLimit}, {"offset", offset}, {"limit", limit},
        {"scan_truncated", symbol != nullptr}, {"scan_time_limited", timeLimited}};
}

json daedalusRead(const json& request) {
    if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
    if (!request.contains("symbol") || !request["symbol"].is_string())
        fail("invalid_request", "daedalus_read requires a symbol name");
    const std::string name = request["symbol"].get<std::string>();
    if (!validSymbolName(name)) fail("invalid_request", "symbol name must be printable ASCII and at most 128 characters");
    const zSTRING symbolName(name.c_str());
    const int index = parser->GetIndex(symbolName);
    if (index < 0) fail("configured_symbol_missing", "Daedalus symbol was not found");
    zCPar_Symbol* symbol = parser->GetSymbol(index);
    if (!symbol) fail("configured_symbol_unavailable", "Daedalus symbol is unavailable");
    json result = daedalusSymbolInfo(symbol, index);
    result["ok"] = true;
    const int count = boundedRequestInt(request, "count", 1, 1, 256);
    const int start = boundedRequestInt(request, "start_index", 0, 0, 4095);
    json values = json::array();
    const bool supported = symbol->type == zPAR_TYPE_INT || symbol->type == zPAR_TYPE_FLOAT || symbol->type == zPAR_TYPE_STRING;
    const bool instanceScoped = (symbol->flags & zPAR_FLAG_CLASSVAR) != 0;
    if (!supported || instanceScoped) {
        result["value_available"] = false;
        result["value_reason"] = instanceScoped ? "instance_scoped_symbol_requires_an_active_parser_instance" : "symbol_type_is_metadata_only";
        return result;
    }
    if (symbol->ele == 0 || start >= static_cast<int>(symbol->ele))
        fail("invalid_request", "start_index is outside the symbol array");
    const int actualCount = std::min(count, static_cast<int>(symbol->ele) - start);
    for (int offset = 0; offset < actualCount; ++offset) {
        const int element = start + offset;
        if (symbol->type == zPAR_TYPE_INT) {
            int value = 0; symbol->GetValue(value, element); values.push_back(value);
        } else if (symbol->type == zPAR_TYPE_FLOAT) {
            float value = 0.0f; symbol->GetValue(value, element);
            if (!std::isfinite(value)) values.push_back(nullptr); else values.push_back(value);
        } else {
            zSTRING value; symbol->GetValue(value, element);
            std::string text = transcode(value.ToChar(), 1250, CP_UTF8);
            const bool valueTruncated = text.size() > 4096;
            if (valueTruncated) text.resize(4096);
            values.push_back(text);
            if (valueTruncated) result["string_value_truncated"] = true;
        }
    }
    result["value_available"] = true;
    result["start_index"] = start;
    result["values"] = std::move(values);
    result["values_returned"] = actualCount;
    result["truncated"] = actualCount < count;
    return result;
}

json moverInspect(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    if (!request.contains("name") || !request["name"].is_string())
        fail("invalid_request", "mover_inspect requires a VOb name");
    zCVob* vob = findVobByName(world, request["name"].get<std::string>());
    if (!vob) fail("vob_not_found", "VOb was not found");
    if (className(vob).find("zCMover") == std::string::npos)
        fail("object_not_mover", "the named VOb is not a mover");
    zCMover* mover = static_cast<zCMover*>(vob);
    const char* state = "unknown";
    switch (mover->moverState) {
    case zCMover::MOVER_STATE_OPEN: state = "open"; break;
    case zCMover::MOVER_STATE_OPENING: state = "opening"; break;
    case zCMover::MOVER_STATE_CLOSED: state = "closed"; break;
    case zCMover::MOVER_STATE_CLOSING: state = "closing"; break;
    }
    json keyframes = json::array();
    const int keyframeCount = std::clamp(mover->keyframeList.numInArray, 0, 64);
    for (int i = 0; i < keyframeCount; ++i)
        keyframes.push_back(json{{"index", i}, {"position", vec(mover->keyframeList[i].pos)}});
    const zSTRING triggerTarget = mover->GetTriggerTarget();
    const std::string triggerTargetUtf8 = transcode(triggerTarget.ToChar(), 1250, CP_UTF8);
    zCVob* relatedTarget = triggerTargetUtf8.empty() ? nullptr : findVobByName(world, triggerTargetUtf8);
    return json{{"ok", true}, {"vob", vobSummary(vob)}, {"state", state},
        {"state_id", static_cast<int>(mover->moverState)}, {"animation_type", static_cast<int>(mover->moverAniType)},
        {"behavior", static_cast<int>(mover->moverBehavior)}, {"touch_behavior", static_cast<int>(mover->touchBehavior)},
        {"position_lerp_type", static_cast<int>(mover->posLerpType)}, {"speed_type", static_cast<int>(mover->speedType)},
        {"current_keyframe", mover->actKeyframe}, {"next_keyframe", mover->nextKeyframe},
        {"keyframe_fraction", mover->actKeyframeF}, {"move_speed", mover->moveSpeed},
        {"move_speed_unit", mover->moveSpeedUnit}, {"advance_direction", mover->advanceDir},
        {"locked", mover->moverLocked != 0}, {"auto_link_enabled", mover->autoLinkEnabled != 0},
        {"auto_rotate", mover->autoRotate != 0}, {"keyframes", std::move(keyframes)},
        {"keyframes_total", std::max(0, mover->keyframeList.numInArray)},
        {"keyframes_truncated", mover->keyframeList.numInArray > keyframeCount},
        {"trigger_target_name", triggerTargetUtf8}, {"related_target", vobReference(relatedTarget)},
        {"trigger_invoked", false}};
}

json triggerInformation(zCVob* vob, zCWorld* world) {
    if (!vob || !classIsOrDerives(vob, zCTriggerBase::classDef))
        fail("object_not_trigger", "VOb is not a trigger or trigger-derived object");
    auto* base = static_cast<zCTriggerBase*>(vob);
    const std::string configuredTarget = transcode(base->triggerTarget.ToChar(), 1250, CP_UTF8);
    zCVob* resolvedTarget = configuredTarget.empty() ? nullptr : findVobByName(world, configuredTarget);
    json result = { {"ok", true}, {"vob", vobSummary(vob)}, {"trigger_target_name", configuredTarget},
        {"configured_target", configuredTarget.empty() ? json(nullptr) : json(configuredTarget)},
        {"resolved_target", resolvedTarget ? vobReference(resolvedTarget) : json(nullptr)},
        {"target_resolution", configuredTarget.empty() ? "not_configured" : resolvedTarget ? "resolved_by_name" : "unresolved"},
        {"activation_history_available", false}, {"dynamic_script_links_enumerated", false} };
    if (zCCodeMaster::classDef && classIsOrDerives(vob, zCCodeMaster::classDef)) {
        auto* codeMaster = static_cast<zCCodeMaster*>(vob);
        json configuredSlaves = json::array();
        for (int index = 0; index < MAX_SLAVES; ++index) {
            const std::string slaveName = transcode(codeMaster->slaveVobNameList[index].ToChar(), 1250, CP_UTF8);
            if (slaveName.empty()) continue;
            zCVob* resolvedSlave = findVobByName(world, slaveName);
            configuredSlaves.push_back({
                {"index", index}, {"name", slaveName},
                {"resolved_vob", resolvedSlave ? vobReference(resolvedSlave) : json(nullptr)},
                {"resolution", resolvedSlave ? "resolved_by_name" : "unresolved"}
            });
        }
        const int triggeredRaw = codeMaster->numSlavesTriggered;
        const int triggeredCount = std::max(0, std::min(MAX_SLAVES, triggeredRaw));
        result["code_master"] = {
            {"failure_target_name", transcode(codeMaster->triggerTargetFailure.ToChar(), 1250, CP_UTF8)},
            {"order_relevant", codeMaster->flags.orderRelevant != 0},
            {"untrigger_cancels", codeMaster->flags.untriggerCancels != 0},
            {"first_false_is_failure", codeMaster->flags.firstFalseIsFailure != 0},
            {"num_slaves_configured", configuredSlaves.size()},
            {"configured_slaves", std::move(configuredSlaves)},
            {"num_slaves_triggered_raw", triggeredRaw},
            {"num_slaves_triggered_clamped", triggeredCount},
            {"triggered_slave_vob_ids", codeMasterTriggeredSlaves(codeMaster)},
            {"triggered_list_truncated", triggeredRaw < 0 || triggeredRaw > MAX_SLAVES}
        };
    } else result["code_master"] = nullptr;
    if (classIsOrDerives(vob, zCTrigger::classDef)) {
        auto* trigger = static_cast<zCTrigger*>(vob);
        const int remaining = trigger->numCanBeActivated < 0 ? -1 :
            std::max(0, static_cast<int>(trigger->numCanBeActivated) - static_cast<int>(trigger->countCanBeActivated));
        result["trigger"] = {
            {"react_to_on_trigger", trigger->filterFlags.reactToOnTrigger != 0},
            {"react_to_on_touch", trigger->filterFlags.reactToOnTouch != 0},
            {"react_to_on_damage", trigger->filterFlags.reactToOnDamage != 0},
            {"respond_to_object", trigger->filterFlags.respondToObject != 0},
            {"respond_to_player", trigger->filterFlags.respondToPC != 0},
            {"respond_to_npc", trigger->filterFlags.respondToNPC != 0},
            {"respond_to_vob_name", transcode(trigger->respondToVobName.ToChar(), 1250, CP_UTF8)},
            {"activation_limit_raw", static_cast<int>(trigger->numCanBeActivated)},
            {"activation_count_raw", static_cast<int>(trigger->countCanBeActivated)},
            {"remaining_activations_estimate", remaining},
            {"retrigger_wait_seconds", std::isfinite(trigger->retriggerWaitSec) ? json(trigger->retriggerWaitSec) : json(nullptr)},
            {"fire_delay_seconds", std::isfinite(trigger->fireDelaySec) ? json(trigger->fireDelaySec) : json(nullptr)},
            {"damage_threshold", std::isfinite(trigger->damageThreshold) ? json(trigger->damageThreshold) : json(nullptr)},
            {"next_triggerable_engine_time", std::isfinite(trigger->nextTimeTriggerable) ? json(trigger->nextTimeTriggerable) : json(nullptr)},
            {"saved_other_vob", vobReference(trigger->savedOtherVob)}
        };
    } else result["trigger"] = nullptr;
    return result;
}

json triggerSearch(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const std::string nameFilter = request.value("name_contains", std::string{});
    const std::string classFilter = request.value("class_contains", std::string{});
    if (nameFilter.size() > 128 || classFilter.size() > 128 ||
        nameFilter.find('\0') != std::string::npos || classFilter.find('\0') != std::string::npos)
        fail("invalid_request", "trigger search filters must be at most 128 characters");
    const int limit = boundedRequestInt(request, "limit", 25, 1, 100);
    const int offset = boundedRequestInt(request, "offset", 0, 0, 100000);
    const int scanLimit = boundedRequestInt(request, "scan_limit", 20000, 1, 200000);
    if (!zCTriggerBase::classDef) fail("trigger_search_unavailable", "trigger class metadata is unavailable");
    zCArray<zCVob*> candidates;
    world->SearchVobListByBaseClass(zCTriggerBase::classDef, candidates, &world->globalVobTree);
    const int total = std::max(0, candidates.numInArray);
    const int maxScan = std::min(total, scanLimit);
    std::vector<zCVob*> matches;
    int scanned = 0;
    const auto start = std::chrono::steady_clock::now();
    bool timeLimited = false;
    while (scanned < maxScan) {
        if ((scanned & 63) == 0) {
            checkRequestControl(requestState.id, requestState.deadlineMs);
            if (std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(15)) {
                timeLimited = true;
                break;
            }
        }
        zCVob* vob = candidates[scanned++];
        if (!vob) continue;
        const std::string name = vobNameUtf8(vob);
        const std::string type = className(vob);
        if ((nameFilter.empty() || name.find(nameFilter) != std::string::npos) &&
            (classFilter.empty() || type.find(classFilter) != std::string::npos)) matches.push_back(vob);
    }
    json rows = json::array();
    const size_t begin = std::min(matches.size(), static_cast<size_t>(offset));
    const size_t end = std::min(matches.size(), begin + static_cast<size_t>(limit));
    for (size_t i = begin; i < end; ++i) {
        zCVob* vob = matches[i];
        auto* trigger = static_cast<zCTriggerBase*>(vob);
        const std::string target = transcode(trigger->triggerTarget.ToChar(), 1250, CP_UTF8);
        rows.push_back({{"vob_id", vobHandle(vob)}, {"name", vobNameUtf8(vob)},
            {"class", className(vob)}, {"position", vec(vobPosition(vob))},
            {"trigger_target_name", target}, {"activation_history_available", false}});
    }
    return {{"ok", true}, {"results", std::move(rows)}, {"matches_scanned", matches.size()},
        {"nodes_scanned", scanned}, {"total_triggers", total}, {"scan_truncated", scanned < total},
        {"scan_time_limited", timeLimited}, {"offset", offset}, {"limit", limit}};
}

json triggerInspect(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const bool hasName = request.contains("name");
    const bool hasId = request.contains("vob_id");
    if (hasName == hasId) fail("invalid_request", "provide exactly one of name or vob_id");
    zCVob* vob = nullptr;
    if (hasName) {
        if (!request["name"].is_string()) fail("invalid_request", "name must be a string");
        vob = findVobByName(world, request["name"].get<std::string>());
    } else {
        if (!request["vob_id"].is_string()) fail("invalid_request", "vob_id must be a string");
        vob = resolveVobHandle(request["vob_id"].get<std::string>(), world);
    }
    if (!vob) fail("vob_not_found", "trigger VOb was not found");
    return triggerInformation(vob, world);
}

json mobInspect(const json& request, zCWorld* world, bool requireLockable) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    const bool hasName = request.contains("name");
    const bool hasId = request.contains("vob_id");
    if (hasName == hasId) fail("invalid_request", "provide exactly one of name or vob_id");
    zCVob* vob = nullptr;
    if (hasName) {
        if (!request["name"].is_string()) fail("invalid_request", "name must be a string");
        vob = findVobByName(world, request["name"].get<std::string>());
    } else {
        if (!request["vob_id"].is_string()) fail("invalid_request", "vob_id must be a string");
        vob = resolveVobHandle(request["vob_id"].get<std::string>(), world);
    }
    if (!vob) fail("vob_not_found", "interactive VOb was not found");
    if (!classIsOrDerives(vob, oCMobInter::classDef)) fail("object_not_mob", "VOb is not an interactive mob");
    auto* mob = static_cast<oCMobInter*>(vob);
    const bool lockable = classIsOrDerives(vob, oCMobLockable::classDef);
    if (requireLockable && !lockable) fail("object_not_lockable", "interactive VOb is not lockable");
    oCNpc* player = oCNpc::player;
    const zSTRING scheme = mob->GetScemeName();
    const zSTRING useWith = mob->useWithItem;
    const zSTRING condition = mob->conditionFunc;
    const zSTRING onState = mob->onStateFuncName;
    const std::string configuredTriggerTarget = transcode(mob->triggerTarget.ToChar(), 1250, CP_UTF8);
    zCVob* resolvedTriggerTarget = configuredTriggerTarget.empty() ? nullptr :
        findVobByName(world, configuredTriggerTarget);
    json result = {{"ok", true}, {"vob", vobSummary(vob)},
        {"state", mob->state}, {"state_number", mob->state_num}, {"target_state", mob->state_target},
        {"direction", static_cast<int>(mob->GetDirection())}, {"scheme", transcode(scheme.ToChar(), 1250, CP_UTF8)},
        {"use_with_item", transcode(useWith.ToChar(), 1250, CP_UTF8)},
        {"condition_function", transcode(condition.ToChar(), 1250, CP_UTF8)},
        {"on_state_function", transcode(onState.ToChar(), 1250, CP_UTF8)},
        {"configured_trigger_target", configuredTriggerTarget.empty() ? json(nullptr) : json(configuredTriggerTarget)},
        {"resolved_trigger_target", resolvedTriggerTarget ? vobReference(resolvedTriggerTarget) : json(nullptr)},
        {"trigger_target_resolution", configuredTriggerTarget.empty() ? "not_configured" :
            resolvedTriggerTarget ? "resolved_by_name" : "unresolved"},
        {"users", json::object()},
        {"occupied", mob->IsOccupied() != 0}, {"in_use_by", vobReference(mob->inUseVob)},
        {"available_for_player", player ? json(mob->IsAvailable(player) != 0) : json(nullptr)},
        {"interaction_history_available", false}};
    result["users"]["current"] = static_cast<int>(mob->npcsCurrent);
    result["users"]["required"] = static_cast<int>(mob->npcsNeeded);
    result["users"]["maximum"] = static_cast<int>(mob->npcsMax);
    if (lockable) {
        auto* locked = static_cast<oCMobLockable*>(vob);
        const zSTRING key = locked->keyInstance;
        const zSTRING pattern = locked->pickLockStr;
        result["lock"] = json::object();
        result["lock"]["locked"] = locked->locked != 0;
        result["lock"]["auto_open"] = locked->autoOpen != 0;
        result["lock"]["pick_lock_number"] = static_cast<int>(locked->pickLockNr);
        result["lock"]["required_key_instance"] = transcode(key.ToChar(), 1250, CP_UTF8);
        result["lock"]["pick_sequence_configured"] = pattern.ToChar() && pattern.ToChar()[0] != '\0';
        result["lock"]["pick_sequence_disclosed"] = false;
        result["lock"]["player_can_open_estimate"] = player ? json(locked->CanOpen(player) != 0) : json(nullptr);
    } else result["lock"] = nullptr;
    return result;
}
