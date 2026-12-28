zCVob* resolveVobHandleFresh(const std::string& id, zCWorld* world);
zCVob* resolveTrackedVobHandle(const std::string& id, zCWorld* world);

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

constexpr int kWaitForAttackDodgeAiFrames = 12;
constexpr int kWaitForAttackBlockMaxAiFrames = 480;

bool heroIsSneaking(oCNpc* player);

struct PendingPlayerControl {
    bool sneakRequested = false;
    bool sneakStarted = false;   // this operation switched the walk mode and has to switch it back
    bool sneakKept = true;
    bool nativeJump = false;
    bool nativeJumpSubmitted = false;
    int nativeJumpLedgeKind = 0;
    bool includeLedgeAnimation = false;
    std::vector<std::string> ledgeAnimationsObserved;
    std::string ladderVobId;
    bool ladderInteractionObserved = false;
    bool otherMobInteractionObserved = false;
    int ladderInteractionFrames = 0;
    float ladderMinY = 0.0f;
    float ladderMaxY = 0.0f;
    std::uint64_t ladderPauseAtMs = 0;
    std::uint64_t ladderResumeAtMs = 0;
    unsigned short ladderPausedKey = 0;
    bool ladderPaused = false;
    bool ladderPauseObserved = false;
    bool ladderResumed = false;
    std::uint64_t ladderReverseAtMs = 0;
    bool ladderReversed = false;
    unsigned short secondaryInputKey = 0;
    std::string expectedBodyState;
    std::string modifierKeyName;
    int bodyStateBefore = -1;
    bool modifierEffectObserved = false;
    bool expectManaDecrease = false;
    bool manaDecreaseObserved = false;
    int manaBefore = -1;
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
    std::uint64_t inputRejectedSinceMs = 0;
    unsigned inputRejectedFrames = 0;
    bool keyboardFocusRestored = false;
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
    float settleMaxHorizontalStep = 0.0f;
    float settleMaxVerticalStep = 0.0f;
    zVEC3 startPosition;
    zVEC3 targetPosition;
    zVEC3 settleStablePosition;
    zVEC3 settleLastPosition;
    zVEC3 originalHeading = zVEC3(0.0f, 0.0f, 1.0f);
    zVEC3 movementHeading = zVEC3(0.0f, 0.0f, 1.0f);
    // lock_pick
    std::string lockVobId;
    int lockProgressBefore = 0;
    int lockLength = 0;
    int lockpicksBefore = 0;
};
PendingPlayerControl pendingPlayerControl;
void finishLockPick(const PendingPlayerControl& finished, bool inputAccepted, const std::string& reason);
oCSpell* activeTransformation(oCNpc* player);
const char* walkModeName(int mode);
// Longer than a brief focus change, shorter than the shortest default stall limit.
constexpr std::uint64_t kInputRejectedLimitMs = 1000;
constexpr unsigned kInputRejectedMinFrames = 10;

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
    bool rangedAimPending = false;
    std::uint64_t rangedAimUntilMs = 0;
    bool playerDefendingObserved = false;
    int playerCanParadeFrames = 0;
    bool blockMessageSubmitted = false;
    bool blockDefendMessageSubmitted = false;
    bool blockDefendPendingForAttackCycle = false;
    bool blockParadeMessageSubmitted = false;
    bool blockDefendSubmittedForAttackCycle = false;
    bool blockParadeSubmittedForAttackCycle = false;
    bool blockAttackCycleActive = false;
    bool blockNextAttackCyclePending = false;
    int blockAttackCyclesObserved = 0;
    bool blockInputStateSaved = false;
    bool blockGuardInputActive = false;
    int blockInputSavedState = 0;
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
    std::uint64_t lastTargetAnimationSampleAtMs = 0;
    std::string lastTargetAnimationSampleSignature;
    std::uint64_t damageEventIdBefore = 0;
    std::uint64_t damageEventIdAtInput = 0;
    int playerHealthBefore = -1;
    int playerHealthAtInput = -1;
    bool preInputDamageObserved = false;
    int targetHealthBefore = -1;
    int weaponModeBefore = -1;
    float targetAttackDistanceObserved = -1.0f;
    float targetAttackDistanceAtInput = -1.0f;
    zVEC3 playerPositionBefore = zVEC3(0, 0, 0);
    bool playerPositionBeforeValid = false;
};
PendingCombatAction pendingCombatAction;
extern std::uint64_t nextCombatDamageEventId;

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
extern bool runtimeHumanCombatTraceEnabled;

constexpr int kHumanCombatTraceAction = 1 << 0;
constexpr int kHumanCombatTraceUp = 1 << 1;
constexpr int kHumanCombatTraceDown = 1 << 2;
constexpr int kHumanCombatTraceLeft = 1 << 3;
constexpr int kHumanCombatTraceRight = 1 << 4;
constexpr int kHumanCombatTraceStrafeLeft = 1 << 5;
constexpr int kHumanCombatTraceStrafeRight = 1 << 6;
constexpr int kHumanCombatTraceParade = 1 << 7;
constexpr int kHumanCombatTraceSlow = 1 << 8;
void recordHumanCombatTrace(oCNpc* player, zCVob* playerVob, int inputMask, std::uint64_t inputCounter);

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
    // A one-target adaptive request represents a duel and must finish when its
    // selected opponent is neutralized. Group continuation is explicit through
    // combat_engage.target_vob_ids; incidental AI observations must not turn a
    // duel into an unbounded chase across the world.
    bool continueAfterTargetNeutralized = false;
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
    int lastTargetHealth = -1;
    int maxAttackAttempts = 0;
    int attackAttempts = 0;
    int blockAttempts = 0;
    int blockParryEffects = 0;
    int blockParryEffectsThisAttempt = 0;
    int lastBlockAttackAttemptCount = -1;
    int blockMessageSubmissions = 0;
    int blockMessageSubmissionsThisAttempt = 0;
    bool adaptiveParadeMessageLatched = false;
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
    int playerAiFightMoveLast = -1;
    bool adaptiveDefenseActiveForAttackCycle = false;
    bool adaptiveDodgeFallback = false;
    std::uint64_t lastLowHealthRetreatAtMs = 0;
    std::uint64_t lastGroupRetreatAtMs = 0;
    bool groupRetreatHeadingValid = false;
    zVEC3 groupRetreatHeading;
    bool targetAiSelfMatchesLast = false;
    bool targetEnemyIsPlayerLast = false;
    bool targetHostileLast = false;
    // v0.4.5 adaptive tactics. Enabled only by combat_engage "tactics":"adaptive"; the legacy
    // controller path is unchanged when adaptive is false. Behaviour in Gothic II is unverified.
    bool adaptive = false;
    // v0.9.5: every decision is taken in the player AI frame by AutonomousCombatRuntime.ipp.
    bool autonomous = false;
    devbridge::combat::TacticalOptions tacticalOptions;
    std::string attackStyle = "forward";
    std::vector<std::string> extraTargetVobIds;
    // Keep a combat-scoped hit ledger independent from the bounded live threat pool.
    // Pruning stale NPCs must not erase targets whose damage events are still pending.
    std::unordered_set<std::string> trackedCombatTargetVobIds;
    std::vector<zCWaypoint*> approachRouteWaypoints;
    // Suffix length of the geometric WayNet route, precomputed once so the render hook
    // can evaluate route progress in O(1) instead of rescanning every waypoint per frame.
    std::vector<float> approachRouteSuffixDistances;
    std::size_t approachRouteIndex = 0;
    std::string approachRouteTargetVobId;
    float approachRouteLastDistance = std::numeric_limits<float>::infinity();
    // Total route estimate includes the moving target's gap from the last waypoint;
    // player-route distance is tracked separately for genuine movement progress.
    float approachRouteBestRemainingDistance = std::numeric_limits<float>::infinity();
    float approachRouteProgressBaselineDistance = std::numeric_limits<float>::infinity();
    float approachRouteBestTargetDistance = std::numeric_limits<float>::infinity();
    std::uint64_t approachRouteLastEventAtMs = 0;
    std::uint64_t approachRouteWaypointLastProgressAtMs = 0;
    std::uint64_t approachRouteLastPlayerProgressAtMs = 0;
    std::uint64_t approachRouteTargetDivergingSinceMs = 0;
    int approachRouteStallSkips = 0;
    int approachRouteReplans = 0;
    std::uint64_t lastTargetSwitchAtMs = 0;
    std::uint64_t lastTargetEvaluationAtMs = 0;
    std::uint64_t lastEffectiveBlockAtMs = 0;
    std::uint64_t lastRecoveryCounterAtMs = 0;
    std::uint64_t lastDecisionEventAtMs = 0;
    devbridge::combat::DeadlockDetector deadlock{4000};
    int targetSwitches = 0;
    int approachRecoveryLevel = 0;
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

void alignPlayerForTargetNpc(oCNpc* player, oCNpc* target) {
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

void alignPlayerForCombatGuard(PendingCombatController& combat) {
    alignPlayerForTargetNpc(combat.player, combat.target);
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
bool runAutonomousCombatFrame(oCAIHuman* self, zCVob* vob, const std::function<void()>& engineAi);
void autonomousOnDamage(oCNpc* victim, oCNpc* attacker, int loss);
void autonomousOnParry(oCNpc* attacker, oCNpc* defender);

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

void holdCombatActionBlockInput(PendingCombatAction& action) {
    if (!zinput) return;
    if (!action.blockInputStateSaved) {
        action.blockInputSavedState = zinput->GetState(GAME_PARADE) > 0.0f ? 1 : 0;
        action.blockInputStateSaved = true;
    }
    zinput->SetState(GAME_PARADE, 1);
    action.blockGuardInputActive = true;
}

void releaseCombatActionBlockInput(PendingCombatAction& action) {
    if (!action.blockInputStateSaved) {
        action.blockGuardInputActive = false;
        return;
    }
    if (zinput) zinput->SetState(GAME_PARADE, action.blockInputSavedState);
    action.blockInputStateSaved = false;
    action.blockInputSavedState = 0;
    action.blockGuardInputActive = false;
}

bool submitCombatActionParadeIfOpen(PendingCombatAction& action, oCNpc* player,
                                    oCNpc* target, const char* framePhase) {
    if (!action.active || action.command != "combat_block" || !action.waitForIncomingAttack ||
        action.inputFramesRemaining <= 0 || action.targetAttackMoveObserved < 0 ||
        action.blockParadeSubmittedForAttackCycle || !player || !target || !zinput ||
        currentWorld() != action.world || player != action.player || target != action.target ||
        target->enemy != player || target->IsDead() || target->IsUnconscious() ||
        !isIncomingAttackFightMove(target->GetCurrentFightMove()) ||
        resolveVobHandle(action.targetVobId, action.world) != target) return false;

    holdCombatActionBlockInput(action);
    oCAniCtrl_Human* animationController = player->GetAnictrl();
    zCEventManager* eventManager = player->GetEM();
    const int canParade = animationController ? animationController->CanParade(target) : 0;
    if (canParade <= 0 || !eventManager ||
        currentWorld() != action.world || resolveVobHandle(action.targetVobId, action.world) != target)
        return false;

    const int playerFightMoveBeforeMessage = player->GetCurrentFightMove();
    const bool playerDefendingBeforeMessage = player->isDefending != 0;
    const float distanceBeforeMessage = player->GetDistanceToVob(*target);
    auto* message = zNEW(oCMsgAttack(oCMsgAttack::EV_PARADE, target, 0.0f));
    eventManager->OnMessage(message, player);
    action.blockMessageSubmitted = true;
    action.blockParadeMessageSubmitted = true;
    action.blockParadeSubmittedForAttackCycle = true;
    appendRuntimeEvent("combat.block_parade_message_submitted", {
        {"id", action.id}, {"command", "combat_block"},
        {"target_vob_id", action.targetVobId}, {"source", "oCMsgAttack::EV_PARADE"},
        {"message_submitted", true}, {"trigger_phase", "live_can_parade_window"},
        {"frame_phase", framePhase ? framePhase : "unknown"},
        {"target_fight_move_id", target->GetCurrentFightMove()},
        {"player_fight_move_id_before_input", playerFightMoveBeforeMessage},
        {"player_defending_before_input", playerDefendingBeforeMessage},
        {"player_can_parade_attacker_before_message", canParade},
        {"player_target_distance_before_input", std::isfinite(distanceBeforeMessage) ?
            json(distanceBeforeMessage) : json(nullptr)}});
    return true;
}

bool submitCombatActionDefendOnce(PendingCombatAction& action, oCNpc* player,
                                  oCNpc* target, const char* framePhase) {
    if (!action.active || action.command != "combat_block" || !action.waitForIncomingAttack ||
        action.inputFramesRemaining <= 0 || !action.blockDefendPendingForAttackCycle ||
        action.blockDefendSubmittedForAttackCycle || !framePhase ||
        std::strcmp(framePhase, "before_player_engine_ai") != 0 ||
        !player || !target || currentWorld() != action.world || player != action.player ||
        target != action.target || target->IsDead() || target->IsUnconscious() ||
        target->enemy != player || !isIncomingAttackFightMove(target->GetCurrentFightMove()) ||
        resolveVobHandle(action.targetVobId, action.world) != target) return false;

    zCEventManager* eventManager = player->GetEM();
    if (!eventManager) return false;
    holdCombatActionBlockInput(action);
    const int playerFightMoveBeforeMessage = player->GetCurrentFightMove();
    const float distanceBeforeMessage = player->GetDistanceToVob(*target);
    auto* message = zNEW(oCMsgAttack(oCMsgAttack::EV_DEFEND, target, 0.0f));
    eventManager->OnMessage(message, player);
    action.blockMessageSubmitted = true;
    action.blockDefendMessageSubmitted = true;
    action.blockDefendPendingForAttackCycle = false;
    action.blockDefendSubmittedForAttackCycle = true;
    appendRuntimeEvent("combat.block_defend_message_submitted", {
        {"id", action.id}, {"command", "combat_block"},
        {"target_vob_id", action.targetVobId}, {"source", "oCMsgAttack::EV_DEFEND"},
        {"message_submitted", true}, {"trigger_phase", "incoming_attack_observed"},
        {"frame_phase", framePhase},
        {"target_fight_move_id", target->GetCurrentFightMove()},
        {"player_fight_move_before_input", playerFightMoveBeforeMessage},
        {"player_defending_before_input", player->isDefending != 0},
        {"player_target_distance_before_input", std::isfinite(distanceBeforeMessage) ?
            json(distanceBeforeMessage) : json(nullptr)}});
    return true;
}

void restoreCombatGuardInput(PendingCombatController& combat) {
    if (!combat.blockInputStateSaved) return;
    if (zinput) zinput->SetState(GAME_PARADE, combat.blockInputSavedState);
    combat.blockInputStateSaved = false;
    combat.blockInputSavedState = 0;
}

void sampleLedgeAnimations(oCNpc* player, std::vector<std::string>& observed);
void samplePlayerControlFrame(oCNpc* player);
void finishPlayerControl(bool success, const std::string& reason);
void processNavigationControl();
bool confirmNavigationInteraction(zCWorld* world, oCNpc* player);
bool retryInteractionApproach(std::uint64_t now);
bool retryNavigationArrival(std::uint64_t now);
void reportNavigationGoal();
void appendNavigationResult(json& result);
void clearNavigationState();

// Set when our own code failed inside an engine hook. The next pump then ends the active control,
// because a controller that cannot finish its frame must not keep the hero.
bool hookFaultPending = false;
void reportHookFault(const char* code) noexcept {
    hookFaultPending = true;
    writeDiagnostic(code);
}

void processPlayerAiFrame(oCAIHuman* self, zCVob* vob, const std::function<void()>& engineAi);

void __fastcall BridgePlayerHumanDoAI(oCAIHuman* self, void* edx, zCVob* vob, int& result) {
    const auto engine = [&] { PlayerHumanDoAIHook(self, edx, vob, result); };
    devbridge::gameplay::runGuardedHook(
        [&](devbridge::gameplay::EngineCall& call) {
            processPlayerAiFrame(self, vob, [&] { call.run(engine); });
        },
        engine, [] { reportHookFault("player_ai_hook_error"); });
}

void processPlayerAiFrame(oCAIHuman* self, zCVob* vob, const std::function<void()>& engineAi) {
    const bool combatFrame = runtimePerfCombatActive;
    RuntimePerfScope totalTiming(RuntimePerfMetric::PlayerAiHookTotal, combatFrame, combatFrame);
    if (runAutonomousCombatFrame(self, vob, engineAi)) return;
    // Sample the selected enemy's AI before its current frame can resolve a hit.
    observeCombatTargetAiFrame(self, vob, "before_engine_ai");
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    // Navigation submits a door interaction while it owns the player. Withhold
    // movement for those frames so the engine receives only the action key.
    bool injectMovement = pendingPlayerControl.active && !pendingPlayerControl.settling &&
        !pendingVobInteraction.active &&
        !pendingDialogueAdvance.active && self && vob && player &&
        vob == player && player == pendingPlayerControl.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingPlayerControl.world && zinput;
    bool injectInteraction = pendingNpcInteraction.active && !pendingNpcInteraction.inputInjected &&
        !pendingDialogueAdvance.active &&
        !injectMovement && self && vob && player && vob == player && player == pendingNpcInteraction.player &&
        self == player->human_ai && !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingNpcInteraction.world && zinput;
    bool injectVobInteraction = pendingVobInteraction.active && !pendingVobInteraction.inputInjected &&
        !pendingDialogueAdvance.active &&
        !injectMovement && !injectInteraction && self && vob && player && vob == player &&
        player == pendingVobInteraction.player && self == player->human_ai &&
        !player->IsDead() && !player->IsUnconscious() &&
        currentWorld() == pendingVobInteraction.world && zinput;
    bool waitingBlockGuardInputActive = pendingCombatAction.waitForIncomingAttack &&
        pendingCombatAction.command == "combat_block" && pendingCombatAction.attackWindowValidatedForInput &&
        pendingCombatAction.blockGuardInputActive;
    bool waitingBlockGuardInputInactive = pendingCombatAction.waitForIncomingAttack &&
        pendingCombatAction.command == "combat_block" && pendingCombatAction.attackWindowValidatedForInput &&
        !pendingCombatAction.blockGuardInputActive;
    if (pendingCombatAction.active && pendingCombatAction.rangedAimPending &&
        pendingCombatAction.inputFramesRemaining > 0 && self && player && vob == player &&
        self == player->human_ai) {
        zCVob* live = currentWorld() == pendingCombatAction.world ?
            resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world) : nullptr;
        oCNpc* target = live && classIsOrDerives(live, oCNpc::classDef) ? static_cast<oCNpc*>(live) : nullptr;
        const int weaponMode = player->GetWeaponMode();
        if (currentWorld() != pendingCombatAction.world || player != pendingCombatAction.player ||
            player->IsDead() || player->IsUnconscious() ||
            (weaponMode != NPC_WEAPON_BOW && weaponMode != NPC_WEAPON_CBOW) ||
            !target || target->IsDead() || target->IsUnconscious()) {
            pendingCombatAction.inputFramesRemaining = 0;
            recordPendingCombatActionCompletion();
        } else {
            const std::uint64_t now = unixTimeMs();
            if (!pendingCombatAction.rangedAimUntilMs) pendingCombatAction.rangedAimUntilMs = now + 600;
            if (now >= pendingCombatAction.rangedAimUntilMs) {
                pendingCombatAction.rangedAimPending = false;
                pendingCombatAction.secondaryInputKey = GAME_UP;
                pendingCombatAction.inputFramesRemaining = 3;
            }
        }
    }
    bool injectCombatAction = pendingCombatAction.active && pendingCombatAction.inputFramesRemaining > 0 &&
        !waitingBlockGuardInputInactive &&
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
        const bool targetHostile = target && target->IsHostile(player) != 0;
        const bool targetEngagedPlayer = target && target->enemy == player;
        const float maximumDistance = static_cast<float>(std::max(player->GetFightRange(), 100) + 50);
        const bool playerDamaged = player->GetAttribute(NPC_ATR_HITPOINTS) < pendingCombatAction.playerHealthBefore ||
            combatActionPlayerDamagedSinceSubmission(player, pendingCombatAction.damageEventIdBefore);
        const bool attackPhaseActive = target && !target->IsDead() && !target->IsUnconscious() &&
            isIncomingAttackFightMove(targetMove);
        const bool attackInActionRange = pendingCombatAction.command == "combat_block" ||
            targetDistance <= maximumDistance;
        const bool attackStillIncoming = target && !target->IsDead() && !target->IsUnconscious() &&
            targetEngagedPlayer && isIncomingAttackFightMove(targetMove) && std::isfinite(targetDistance) &&
            attackInActionRange;
        const bool playerDamagedByTarget = target && combatActionPlayerDamagedByTargetSinceSubmission(
            player, pendingCombatAction.targetVobId, pendingCombatAction.damageEventIdBefore);
        if (!attackPhaseActive) pendingCombatAction.lastAttackMoveRejected = -1;
        if (playerDamaged && attackStillIncoming)
            pendingCombatAction.preInputDamageObserved = true;
        if (playerDamagedByTarget && attackPhaseActive &&
            !(pendingCombatAction.command == "combat_block" && pendingCombatAction.blockParadeMessageSubmitted)) {
            pendingCombatAction.preInputDamageObserved = true;
            if (pendingCombatAction.lastAttackMoveRejected < 0) {
                pendingCombatAction.lastAttackMoveRejected = targetMove;
                ++pendingCombatAction.attackWindowsMissed;
                appendRuntimeEvent(pendingCombatAction.command == "combat_block" ?
                    "combat.block_attack_window_rejected" : "combat.dodge_attack_window_rejected", {
                    {"id", pendingCombatAction.id}, {"command", pendingCombatAction.command},
                    {"target_vob_id", pendingCombatAction.targetVobId}, {"attack_move_id", targetMove},
                    {"attack_distance", targetDistance}, {"reason", "target_damage_resolved_before_input"},
                    {"player_damage_before_input", true}, {"input_released", true}});
            }
            pendingCombatAction.playerHealthBefore = player->GetAttribute(NPC_ATR_HITPOINTS);
            pendingCombatAction.damageEventIdBefore = nextCombatDamageEventId - 1;
            pendingCombatAction.inputFramesRemaining = 0;
            injectCombatAction = false;
        } else if (!target || !attackStillIncoming) {
            if (playerDamaged) {
                pendingCombatAction.preInputDamageObserved = true;
                pendingCombatAction.playerHealthBefore = player->GetAttribute(NPC_ATR_HITPOINTS);
                pendingCombatAction.damageEventIdBefore = nextCombatDamageEventId - 1;
            } else if (target) {
                pendingCombatAction.lastAttackMoveRejected = targetMove;
                ++pendingCombatAction.attackWindowsMissed;
            }
            pendingCombatAction.inputFramesRemaining = 0;
            injectCombatAction = false;
        } else if (pendingCombatAction.lastAttackMoveRejected >= 0) {
            pendingCombatAction.inputFramesRemaining = 0;
            injectCombatAction = false;
        } else {
            pendingCombatAction.targetAttackMoveAtInput = targetMove;
            pendingCombatAction.targetAttackDistanceAtInput = targetDistance;
            pendingCombatAction.targetHostileAtInput = targetHostile;
            pendingCombatAction.inputProcessedAtMs = unixTimeMs();
            pendingCombatAction.playerHealthAtInput = player->GetAttribute(NPC_ATR_HITPOINTS);
            pendingCombatAction.damageEventIdAtInput = nextCombatDamageEventId - 1;
            pendingCombatAction.playerPositionBefore = vobPosition(player);
            pendingCombatAction.playerPositionBeforeValid = true;
            pendingCombatAction.attackWindowValidatedForInput = true;
            waitingBlockGuardInputActive = pendingCombatAction.command == "combat_block" &&
                pendingCombatAction.blockGuardInputActive;
            waitingBlockGuardInputInactive = pendingCombatAction.command == "combat_block" &&
                !pendingCombatAction.blockGuardInputActive;
        }
    } else if (injectCombatAction && pendingCombatAction.waitForIncomingAttack &&
        pendingCombatAction.command == "combat_dodge" &&
        pendingCombatAction.attackWindowValidatedForInput &&
        (player->GetAttribute(NPC_ATR_HITPOINTS) < pendingCombatAction.playerHealthAtInput ||
         combatActionPlayerDamagedSinceSubmission(player, pendingCombatAction.damageEventIdAtInput))) {
        if (pendingCombatAction.command == "combat_dodge") {
            pendingCombatAction.inputFramesRemaining = 0;
            injectCombatAction = false;
        }
    }
    if (injectCombatAction && pendingCombatAction.command == "combat_block" &&
        pendingCombatAction.waitForIncomingAttack && pendingCombatAction.attackWindowValidatedForInput) {
        zCVob* liveGuardVob = resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world);
        oCNpc* guardTarget = liveGuardVob && classIsOrDerives(liveGuardVob, oCNpc::classDef) ?
            static_cast<oCNpc*>(liveGuardVob) : nullptr;
        if (guardTarget && pendingCombatAction.blockDefendPendingForAttackCycle) {
            alignPlayerForTargetNpc(player, guardTarget);
            submitCombatActionDefendOnce(pendingCombatAction, player, guardTarget, "before_player_engine_ai");
        }
        if (guardTarget)
            submitCombatActionParadeIfOpen(pendingCombatAction, player, guardTarget, "before_player_engine_ai");
        waitingBlockGuardInputActive = pendingCombatAction.blockGuardInputActive;
        waitingBlockGuardInputInactive = !pendingCombatAction.blockGuardInputActive;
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
    int humanCombatTraceInputMask = -1;
    std::uint64_t humanCombatTraceInputCounter = 0;
    if (runtimeEventRecording && runtimeHumanCombatTraceEnabled && self && vob && player &&
        player == oCNpc::player && vob == player && self == player->human_ai &&
        currentWorld() && !player->IsDead() && !player->IsUnconscious() && zinput &&
        !pendingPlayerControl.active && !pendingDialogueAdvance.active && !pendingNpcInteraction.active &&
        !pendingVobInteraction.active && !pendingCombatAction.active && !pendingCombatController.active) {
        const auto pressed = [](unsigned short key) { return zinput->GetState(key) > 0.0f; };
        humanCombatTraceInputMask =
            (pressed(GAME_ACTION) ? kHumanCombatTraceAction : 0) |
            (pressed(GAME_UP) ? kHumanCombatTraceUp : 0) |
            (pressed(GAME_DOWN) ? kHumanCombatTraceDown : 0) |
            (pressed(GAME_LEFT) ? kHumanCombatTraceLeft : 0) |
            (pressed(GAME_RIGHT) ? kHumanCombatTraceRight : 0) |
            (pressed(GAME_STRAFELEFT) ? kHumanCombatTraceStrafeLeft : 0) |
            (pressed(GAME_STRAFERIGHT) ? kHumanCombatTraceStrafeRight : 0) |
            (pressed(GAME_PARADE) ? kHumanCombatTraceParade : 0) |
            (pressed(GAME_SLOW) ? kHumanCombatTraceSlow : 0);
        humanCombatTraceInputCounter = runtimePerfCounter();
    }
    // The engine can change focus between request dispatch and the next player AI frame.
    // Re-resolve the requested object before setting focus for this input frame.
    zCVob* interactionFocus = nullptr;
    if (injectMovement && !pendingPlayerControl.ladderVobId.empty()) {
        zCVob* live = resolveTrackedVobHandle(pendingPlayerControl.ladderVobId, pendingPlayerControl.world);
        const auto* interacting = player->GetInteractMob();
        if (!live || !classIsOrDerives(live, oCMobLadder::classDef)) {
            injectMovement = false;
            finishPlayerControl(false, "stale_vob");
        } else if (interacting && static_cast<const zCVob*>(interacting) != live) {
            pendingPlayerControl.otherMobInteractionObserved = true;
            injectMovement = false;
            finishPlayerControl(false, "ladder_target_mismatch");
        } else {
            interactionFocus = live;
        }
    }
    if (injectInteraction) {
        zCVob* live = resolveVobHandleFresh(pendingNpcInteraction.targetVobId, pendingNpcInteraction.world);
        if (live == static_cast<zCVob*>(pendingNpcInteraction.target) &&
            classIsOrDerives(live, oCNpc::classDef)) {
            oCNpc* npc = static_cast<oCNpc*>(live);
            const float distance = player->GetDistanceToVob(*npc);
            if (std::isfinite(distance) && distance <= 300.0f && npc->CanBeTalkedTo() &&
                npc->CanTalk() && player->FreeLineOfSight(npc))
                interactionFocus = live;
        }
        if (!interactionFocus) {
            injectInteraction = false;
            pendingNpcInteraction.resultDeadlineMs = unixTimeMs();
        }
    }
    if (injectVobInteraction) {
        zCVob* live = resolveVobHandleFresh(pendingVobInteraction.targetVobId, pendingVobInteraction.world);
        if (live == static_cast<zCVob*>(pendingVobInteraction.target) &&
            classIsOrDerives(live, oCMobInter::classDef)) {
            oCMobInter* mob = static_cast<oCMobInter*>(live);
            const float distance = player->GetDistanceToVob(*mob);
            if (std::isfinite(distance) && distance <= 300.0f && mob->CanInteractWith(player))
                interactionFocus = live;
        }
        if (!interactionFocus) {
            injectVobInteraction = false;
            pendingVobInteraction.resultDeadlineMs = unixTimeMs();
        }
    }
    if (!injectMovement && !injectInteraction && !injectVobInteraction &&
        !injectCombatAction && !injectCombatController && !injectDialogueAdvance) {
        {
            RuntimePerfScope engineTiming(RuntimePerfMetric::PlayerAiEngine, combatFrame, combatFrame);
            engineAi();
        }
        observeCombatTargetAiFrame(self, vob, "after_engine_ai");
        if (humanCombatTraceInputMask >= 0)
            recordHumanCombatTrace(player, vob, humanCombatTraceInputMask, humanCombatTraceInputCounter);
        return;
    }

    const unsigned short inputKey =
        (injectCombatController && combatGuardInputWindowActive ? GAME_PARADE :
        (injectDialogueAdvance ? pendingDialogueAdvance.inputKey : injectInteraction ? pendingNpcInteraction.inputKey :
        (injectVobInteraction ? pendingVobInteraction.inputKey : injectCombatAction ? pendingCombatAction.inputKey :
        injectCombatController ? pendingCombatController.inputKey : pendingPlayerControl.inputKey)));
    const unsigned short secondaryInputKey =
        (injectMovement ? pendingPlayerControl.secondaryInputKey :
        (injectCombatAction ? pendingCombatAction.secondaryInputKey :
        (injectCombatController ? pendingCombatController.secondaryInputKey : 0)));
    const int savedState = inputKey && zinput->GetState(inputKey) > 0.0f ? 1 : 0;
    const int savedSecondaryState = secondaryInputKey && zinput->GetState(secondaryInputKey) > 0.0f ? 1 : 0;
    const bool retainCombatGuardInput = injectCombatController && combatGuardInputWindowActive;
    if (retainCombatGuardInput) holdCombatGuardInput(pendingCombatController);
    const bool retainCombatActionBlockInput = injectCombatAction && waitingBlockGuardInputActive &&
        pendingCombatAction.command == "combat_block" && pendingCombatAction.waitForIncomingAttack &&
        pendingCombatAction.attackWindowValidatedForInput;
    if (retainCombatActionBlockInput) holdCombatActionBlockInput(pendingCombatAction);
    if (injectCombatAction) {
        if (!pendingCombatAction.playerPositionBeforeValid) {
            pendingCombatAction.playerPositionBefore = vobPosition(player);
            pendingCombatAction.playerPositionBeforeValid = true;
        }
    }
    const bool deferNativeJumpInput = injectMovement && pendingPlayerControl.nativeJump &&
        !pendingPlayerControl.nativeJumpSubmitted;
    if (inputKey && !deferNativeJumpInput) zinput->SetState(inputKey, 1);
    if (secondaryInputKey) zinput->SetState(secondaryInputKey, 1);
    if (injectMovement && pendingPlayerControl.walkTo) {
        const zVEC3 currentPosition = vobPosition(player);
        zVEC3 targetHeading;
        if (unitHorizontalDirection(
                zVEC3(pendingPlayerControl.targetPosition.n[0] - currentPosition.n[0], 0.0f,
                      pendingPlayerControl.targetPosition.n[2] - currentPosition.n[2]), targetHeading)) {
            player->SetHeadingAtWorld(targetHeading);
        }
    }
    if (injectCombatController && pendingCombatController.actionState == "adaptive_waynet_approach" &&
        pendingCombatController.approachRouteTargetVobId == pendingCombatController.targetVobId &&
        pendingCombatController.approachRouteIndex < pendingCombatController.approachRouteWaypoints.size()) {
        zCWaypoint* waypoint = pendingCombatController.approachRouteWaypoints[
            pendingCombatController.approachRouteIndex];
        if (waypoint) {
            const zVEC3 currentPosition = vobPosition(player);
            const zVEC3 waypointPosition = waypoint->GetPositionWorld();
            zVEC3 targetHeading;
            if (unitHorizontalDirection(
                    zVEC3(waypointPosition.n[0] - currentPosition.n[0], 0.0f,
                          waypointPosition.n[2] - currentPosition.n[2]), targetHeading))
                player->SetHeadingAtWorld(targetHeading);
        }
    }
    if (injectCombatController && pendingCombatController.groupRetreatHeadingValid &&
        (pendingCombatController.actionState == "adaptive_draw_retreat" ||
         pendingCombatController.actionState == "adaptive_group_retreat")) {
        player->SetHeadingAtWorld(pendingCombatController.groupRetreatHeading);
    }
    if (injectMovement) {
        ++pendingPlayerControl.controlAiFrames;
        if (inputKey && zinput->GetState(inputKey) > 0.0f) {
            ++pendingPlayerControl.inputStateFrames;
            pendingPlayerControl.inputRejectedSinceMs = 0;
            pendingPlayerControl.inputRejectedFrames = 0;
        } else if (!inputKey || deferNativeJumpInput) {
            pendingPlayerControl.inputRejectedSinceMs = 0;
            pendingPlayerControl.inputRejectedFrames = 0;
        } else {
            // The engine drops submitted input while its window is not in the foreground.
            if (!pendingPlayerControl.inputRejectedSinceMs) pendingPlayerControl.inputRejectedSinceMs = unixTimeMs();
            ++pendingPlayerControl.inputRejectedFrames;
        }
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
        inputKey != 0 && !retainCombatGuardInput && !retainCombatActionBlockInput};
    if (interactionFocus) player->SetFocusVob(interactionFocus);
    if (injectMovement && pendingPlayerControl.nativeJump && !pendingPlayerControl.nativeJumpSubmitted) {
        if (oCAniCtrl_Human* controller = player->GetAnictrl()) {
            pendingPlayerControl.nativeJumpLedgeKind = controller->CanJumpLedge();
            pendingPlayerControl.nativeJumpSubmitted = true;
            controller->PC_JumpForward();
            sampleLedgeAnimations(player, pendingPlayerControl.ledgeAnimationsObserved);
            if (inputKey) zinput->SetState(inputKey, 1);
        }
    }
    // A cast can change state inside the engine AI call. Observe both sides
    // when the caller explicitly requests the casting state.
    if (injectMovement && pendingPlayerControl.active && pendingPlayerControl.expectedBodyState == "casting")
        samplePlayerControlFrame(player);
    {
        RuntimePerfScope engineTiming(RuntimePerfMetric::PlayerAiEngine, combatFrame, combatFrame);
        engineAi();
    }
    if (injectMovement && pendingPlayerControl.active) samplePlayerControlFrame(player);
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
    if (humanCombatTraceInputMask >= 0)
        recordHumanCombatTrace(player, vob, humanCombatTraceInputMask, humanCombatTraceInputCounter);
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
        if (pendingCombatAction.command == "combat_dodge" &&
            !pendingCombatAction.waitForIncomingAttack) {
            pendingCombatAction.playerHealthAtInput = player->GetAttribute(NPC_ATR_HITPOINTS);
            pendingCombatAction.damageEventIdAtInput = nextCombatDamageEventId - 1;
        }
        if (pendingCombatAction.command == "combat_block" && player->isDefending != 0)
            pendingCombatAction.playerDefendingObserved = true;
        if (pendingCombatAction.command == "combat_block" && pendingCombatAction.waitForIncomingAttack) {
            zCVob* liveBlockTarget = resolveVobHandle(pendingCombatAction.targetVobId, pendingCombatAction.world);
            oCNpc* blockTarget = liveBlockTarget && classIsOrDerives(liveBlockTarget, oCNpc::classDef) ?
                static_cast<oCNpc*>(liveBlockTarget) : nullptr;
            oCAniCtrl_Human* animationController = player->GetAnictrl();
            if (blockTarget && animationController && animationController->CanParade(blockTarget) != 0)
                ++pendingCombatAction.playerCanParadeFrames;
        }
        if (!pendingCombatAction.rangedAimPending) --pendingCombatAction.inputFramesRemaining;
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

void processNpcDamage(oCNpc* self, oCNpc::oSDamageDescriptor& damage, const std::function<void()>& engineDamage);

void __fastcall BridgeNpcOnDamage(oCNpc* self, void* edx, oCNpc::oSDamageDescriptor& damage) {
    const auto engine = [&] { NpcOnDamageHook(self, edx, damage); };
    devbridge::gameplay::runGuardedHook(
        [&](devbridge::gameplay::EngineCall& call) {
            processNpcDamage(self, damage, [&] { call.run(engine); });
        },
        engine, [] { reportHookFault("npc_damage_hook_error"); });
}

void processNpcDamage(oCNpc* self, oCNpc::oSDamageDescriptor& damage, const std::function<void()>& engineDamage) {
    const bool combatFrame = runtimePerfCombatActive;
    RuntimePerfScope totalTiming(RuntimePerfMetric::NpcDamageHookTotal, combatFrame, combatFrame);
    const int healthBefore = self ? self->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    const bool victimDefendingBeforeDamage = self && self->isDefending != 0;
    const int victimFightMoveBeforeDamage = self ? self->GetCurrentFightMove() : -1;
    int victimCanParadeAttackerBeforeDamage = -1;
    if (self && damage.pNpcAttacker) {
        oCAniCtrl_Human* animationController = self->GetAnictrl();
        if (animationController)
            victimCanParadeAttackerBeforeDamage = animationController->CanParade(damage.pNpcAttacker);
    }
    {
        RuntimePerfScope engineTiming(RuntimePerfMetric::NpcDamageEngine, combatFrame, combatFrame);
        engineDamage();
    }
    if (self) recordResolvedNpcDamage(self, healthBefore, victimDefendingBeforeDamage,
        victimFightMoveBeforeDamage, victimCanParadeAttackerBeforeDamage, damage);
    if (self && healthBefore >= 0) autonomousOnDamage(self, damage.pNpcAttacker,
        std::max(0, healthBefore - self->GetAttribute(NPC_ATR_HITPOINTS)));
}

void processParadeEffects(oCAniCtrl_Human* self, oCNpc* attacker, const std::function<void()>& engineParade);

void __fastcall BridgeStartParadeEffects(oCAniCtrl_Human* self, void* edx, oCNpc* attacker) {
    const auto engine = [&] { StartParadeEffectsHook(self, edx, attacker); };
    devbridge::gameplay::runGuardedHook(
        [&](devbridge::gameplay::EngineCall& call) {
            processParadeEffects(self, attacker, [&] { call.run(engine); });
        },
        engine, [] { reportHookFault("parade_hook_error"); });
}

void processParadeEffects(oCAniCtrl_Human* self, oCNpc* attacker, const std::function<void()>& engineParade) {
    const bool combatFrame = runtimePerfCombatActive;
    RuntimePerfScope totalTiming(RuntimePerfMetric::ParadeHookTotal, combatFrame, combatFrame);
    oCNpc* player = oCNpc::player;
    const bool playerController = player && player->GetAnictrl() == self;
    const int playerHealthBefore = playerController ? player->GetAttribute(NPC_ATR_HITPOINTS) : -1;
    const bool playerDefendingBefore = playerController && player->isDefending != 0;
    const int playerFightMoveBefore = playerController ? player->GetCurrentFightMove() : -1;
    {
        RuntimePerfScope engineTiming(RuntimePerfMetric::ParadeEngine, combatFrame, combatFrame);
        engineParade();
    }
    if (playerController) recordCombatParadeEffect(self, attacker,
        playerHealthBefore, playerDefendingBefore, playerFightMoveBefore);
    // HitCombo calls this on the controller of the attacker. The argument is the NPC that parried.
    if (self) autonomousOnParry(self->npc, attacker);
}

struct PendingScreenshot {
    bool active = false;      // until the response is queued
    bool captured = false;    // the picture was handed to the writer
    std::string id;
    std::string filename;
};
PendingScreenshot pendingScreenshot;

struct PendingMonitor {
    std::string visualHandle;
    json resourceSelectors = json::array();
    std::uint64_t worldGeneration = 0;
    json audiovisualPrevious = nullptr;
    json daedalusSelectors = json::array();
    json daedalusPrevious = nullptr;
    zCParser* daedalusParser = nullptr;
    bool stopOnChange = false;
    zCVob* initialTarget = nullptr;
    bool includeAiChanges = false;
    json previousAi = nullptr;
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
};
PendingMonitor pendingMonitor;

std::string vobNameUtf8(zCVob* vob) {
    return vob ? transcode(vob->GetObjectName().ToChar(), 1250, CP_UTF8) : std::string{};
}

struct VobHandleRegistry {
    // The first value differs in every game process, so a handle that a client kept from an
    // earlier process is unknown here and never names another object.
    std::uint64_t worldGeneration = unixTimeMs();
    std::uint64_t nextHandle = 1;
    std::unordered_map<std::string, zCVob*> byId;
    std::unordered_map<zCVob*, std::string> byPointer;
    std::deque<std::string> insertionOrder;
};
VobHandleRegistry vobHandleRegistry;
void invalidateLiveVobSnapshot();
void detachOperationsFromWorld();

std::uint64_t currentWorldGeneration() { return vobHandleRegistry.worldGeneration; }

void advanceVobHandleGeneration() {
    ++vobHandleRegistry.worldGeneration;
    detachOperationsFromWorld();
    vobHandleRegistry.nextHandle = 1;
    vobHandleRegistry.byId.clear();
    vobHandleRegistry.byPointer.clear();
    vobHandleRegistry.insertionOrder.clear();
}

std::string vobHandle(zCVob* vob) {
    if (!vob) return {};
    const auto existing = vobHandleRegistry.byPointer.find(vob);
    if (existing != vobHandleRegistry.byPointer.end()) return existing->second;
    invalidateLiveVobSnapshot();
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

struct LiveVobSnapshot {
    zCWorld* world = nullptr;
    DWORD tick = 0;
    std::uint64_t generation = 0;
    bool valid = false;
    std::unordered_set<zCVob*> pointers;
};
LiveVobSnapshot liveVobSnapshot;
constexpr DWORD kLiveVobSnapshotMaxAgeMs = 50;

void invalidateLiveVobSnapshot() {
    liveVobSnapshot.valid = false;
}

const std::unordered_set<zCVob*>& liveVobPointers(zCWorld* world) {
    const DWORD tick = GetTickCount();
    LiveVobSnapshot& snapshot = liveVobSnapshot;
    if (snapshot.valid && snapshot.world == world &&
        snapshot.generation == vobHandleRegistry.worldGeneration &&
        static_cast<DWORD>(tick - snapshot.tick) <= kLiveVobSnapshotMaxAgeMs)
        return snapshot.pointers;

    RuntimePerfScope timing(RuntimePerfMetric::VobHandleWorldScan);
    snapshot.pointers.clear();
    snapshot.valid = false;
    zCArray<zCVob*> liveVobs;
    if (zCVob::classDef) {
        world->SearchVobListByBaseClass(zCVob::classDef, liveVobs, &world->globalVobTree);
        snapshot.pointers.reserve(static_cast<size_t>(std::max(0, liveVobs.numInArray)));
        for (int i = 0; i < std::max(0, liveVobs.numInArray); ++i)
            snapshot.pointers.insert(liveVobs[i]);
    }
    snapshot.world = world;
    snapshot.generation = vobHandleRegistry.worldGeneration;
    snapshot.tick = tick;
    snapshot.valid = true;
    return snapshot.pointers;
}

zCVob* resolveVobHandle(const std::string& id, zCWorld* world) {
    RuntimePerfScope timing(RuntimePerfMetric::VobHandleResolve);
    if (!world || world != currentWorld() || id.size() > 64) return nullptr;
    const auto found = vobHandleRegistry.byId.find(id);
    if (found == vobHandleRegistry.byId.end()) return nullptr;
    zCVob* candidate = found->second;
    if (!zCVob::classDef) return nullptr;
    if (liveVobPointers(world).count(candidate) != 0) return candidate;
    vobHandleRegistry.byId.erase(found);
    vobHandleRegistry.byPointer.erase(candidate);
    return nullptr;
}

zCVob* resolveVobHandleFresh(const std::string& id, zCWorld* world) {
    // Pending operations retain pointers across frames. Force a new world enumeration
    // before dereferencing those pointers; the short combat snapshot is not enough here.
    liveVobSnapshot.valid = false;
    return resolveVobHandle(id, world);
}

zCVob* resolveTrackedVobHandle(const std::string& id, zCWorld* world) {
    // The operation validates the handle freshly at entry. World removal and
    // world changes invalidate this registry before the next input frame.
    if (!world || world != currentWorld() || id.size() > 64) return nullptr;
    const auto found = vobHandleRegistry.byId.find(id);
    return found == vobHandleRegistry.byId.end() ? nullptr : found->second;
}

void __fastcall BridgeWorldRemoveVob(oCWorld* self, void* edx, zCVob* vob);
auto WorldRemoveVobHook = Union::CreateHook(
    SIGNATURE_OF(&oCWorld::RemoveVob), &BridgeWorldRemoveVob, Union::HookType::Hook_Detours);

void forgetVobHandle(zCVob* vob) {
    invalidateLiveVobSnapshot();
    // The object may be destroyed before the controller resolves its handle again.
    if (static_cast<zCVob*>(pendingCombatController.target) == vob) pendingCombatController.target = nullptr;
    const auto byPointer = vobHandleRegistry.byPointer.find(vob);
    if (byPointer == vobHandleRegistry.byPointer.end()) return;
    vobHandleRegistry.byId.erase(byPointer->second);
    vobHandleRegistry.byPointer.erase(byPointer);
}

void __fastcall BridgeWorldRemoveVob(oCWorld* self, void* edx, zCVob* vob) {
    if (vob) forgetVobHandle(vob);
    WorldRemoveVobHook(self, edx, vob);
}

// The engine reports here every object that leaves a world, including the children of a removed
// object and objects removed without oCWorld::RemoveVob.
void __fastcall BridgeVobRemovedFromWorld(zCWorld* self, void* edx, zCVob* vob);
auto VobRemovedFromWorldHook = Union::CreateHook(
    SIGNATURE_OF(&zCWorld::VobRemovedFromWorld), &BridgeVobRemovedFromWorld, Union::HookType::Hook_Detours);

void __fastcall BridgeVobRemovedFromWorld(zCWorld* self, void* edx, zCVob* vob) {
    if (vob) forgetVobHandle(vob);
    VobRemovedFromWorldHook(self, edx, vob);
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
    // In unordered mode ZenGin tracks each configured slave in its own slot;
    // numSlavesTriggered is only advanced by the ordered activation path.
    const int count = self->flags.orderRelevant
        ? std::max(0, std::min(MAX_SLAVES, self->numSlavesTriggered)) : MAX_SLAVES;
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

bool npcWeaponModeIsMelee(int mode) {
    return mode == NPC_WEAPON_DAG || mode == NPC_WEAPON_1HS || mode == NPC_WEAPON_2HS;
}

bool npcWeaponModeIsDrawn(int mode) {
    return mode >= NPC_WEAPON_DAG && mode <= NPC_WEAPON_MAG;
}

oCItem* npcHeldWeapon(oCNpc* npc) {
    if (!npc) return nullptr;
    constexpr int weaponFlags[] = {ITM_FLAG_DAG, ITM_FLAG_SWD, ITM_FLAG_AXE,
        ITM_FLAG_2HD_SWD, ITM_FLAG_2HD_AXE, ITM_FLAG_BOW, ITM_FLAG_CROSSBOW};
    for (zCVob* hand : {npc->GetRightHand(), npc->GetLeftHand()}) {
        if (!hand || !classIsOrDerives(hand, oCItem::classDef)) continue;
        auto* item = static_cast<oCItem*>(hand);
        if ((item->mainflag & (ITM_CAT_NF | ITM_CAT_FF)) == 0) continue;
        for (const int flag : weaponFlags) if (item->HasFlag(flag)) return item;
    }
    return nullptr;
}

oCItem* npcReportedWeapon(oCNpc* npc) {
    if (!npc) return nullptr;
    const int mode = npc->GetWeaponMode();
    if (mode == NPC_WEAPON_BOW || mode == NPC_WEAPON_CBOW) {
        const int flag = mode == NPC_WEAPON_BOW ? ITM_FLAG_BOW : ITM_FLAG_CROSSBOW;
        for (zCVob* hand : {npc->GetRightHand(), npc->GetLeftHand()}) {
            if (!hand || !classIsOrDerives(hand, oCItem::classDef)) continue;
            auto* item = static_cast<oCItem*>(hand);
            if ((item->mainflag & ITM_CAT_FF) && item->HasFlag(flag)) return item;
        }
    }
    oCItem* weapon = npc->GetEquippedMeleeWeapon();
    if (weapon && (weapon->mainflag & ITM_CAT_NF)) return weapon;
    weapon = npc->GetEquippedRangedWeapon();
    if (weapon && (weapon->mainflag & ITM_CAT_FF)) return weapon;
    return npcWeaponModeIsDrawn(mode) ? npcHeldWeapon(npc) : nullptr;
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

json npcDetailsJson(oCNpc* npc, oCNpc* player);
json npcFullInventoryJson(oCNpc* npc, int limit);
json npcRoutineJson(oCNpc* npc);
json playerInterfaceState(oCNpc* player);
json damageTable(const int* values);
void evaluateDialogueConditions(oCNpc* npc, oCNpc* player, json& infos);
void requireScriptConditions();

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
        {"life", json{{"dead", npc->IsDead() != 0}, {"unconscious", npc->IsUnconscious() != 0},
                      {"immortal", (npc->variousFlags & NPC_FLAG_IMMORTAL) != 0}, {"flags", npc->variousFlags}}},
        {"combat_profile", json{{"strength", npc->GetAttribute(NPC_ATR_STRENGTH)},
                                {"dexterity", npc->GetAttribute(NPC_ATR_DEXTERITY)},
                                {"fight_tactic_id", npc->fighttactic},
                                {"hit_chance", json{{"one_handed", npc->GetHitChance(NPC_HITCHANCE_1H)},
                                    {"two_handed", npc->GetHitChance(NPC_HITCHANCE_2H)},
                                    {"bow", npc->GetHitChance(NPC_HITCHANCE_BOW)},
                                    {"crossbow", npc->GetHitChance(NPC_HITCHANCE_CROSSBOW)}}}}},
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
    oCItem* weapon = npcReportedWeapon(npc);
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

json dialogueInfosJson(oCNpc* npc, int limit) {
    oCInfoManager* manager = ogame ? ogame->GetInfoManager() : nullptr;
    if (!manager || !parser) return {{"available", false}, {"conditions_evaluated", false}};
    const int instance = npc->GetInstance();
    const auto symbolName = [](int index) -> json {
        if (!parser || index < 0 || index >= parser->symtab.GetNumInList()) return nullptr;
        zCPar_Symbol* symbol = parser->GetSymbol(index);
        return symbol ? json(transcode(symbol->name.ToChar(), 1250, CP_UTF8)) : json(nullptr);
    };
    json rows = json::array();
    int total = 0, told = 0, scanned = 0;
    for (zCListSort<oCInfo>* item = manager->infoList.next; item && scanned < 20000; item = item->next, ++scanned) {
        oCInfo* info = item->data;
        if (!info || info->pd.npc != instance) continue;
        ++total;
        if (info->told) ++told;
        if (static_cast<int>(rows.size()) >= limit) continue;
        rows.push_back({{"name", transcode(info->name.ToChar(), 1250, CP_UTF8)}, {"nr", info->pd.nr}, {"instance_id", info->instance},
            {"important", info->pd.important != 0}, {"permanent", info->pd.permanent != 0},
            {"trade", info->pd.trade != 0}, {"told", info->told != 0},
            {"description", transcode(info->pd.description.ToChar(), 1250, CP_UTF8)},
            {"condition_function_id", info->pd.conditions}, {"information_function_id", info->pd.information},
            {"condition_function", symbolName(info->pd.conditions)}, {"information_function", symbolName(info->pd.information)}});
    }
    return {{"available", true}, {"npc_instance", instance}, {"total", total}, {"told", told},
        {"truncated", total > limit || scanned >= 20000}, {"conditions_evaluated", false}, {"infos", rows}};
}

json npcInspect(const json& request, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    // Preserve the v0.4.5 name selector when clients also send an extra field.
    const bool byHandle = !request.contains("name") && request.contains("vob_id");
    const char* key = byHandle ? "vob_id" : "name";
    if (!request.contains(key)) fail("invalid_request", "npc_inspect requires name or vob_id");
    if (!request[key].is_string()) fail("invalid_request", "NPC selector must be a string");
    const std::string selector = request[key].get<std::string>();
    zCVob* vob = byHandle ? resolveVobHandle(selector, world) : findVobByName(world, selector);
    if (!vob) fail("vob_not_found", "VOb was not found");
    if (className(vob).find("oCNpc") == std::string::npos)
        fail("object_not_npc", "the named VOb is not an NPC");
    const int inventoryLimit = boundedRequestInt(request, "inventory_limit", 8, 0, 16);
    if (request.contains("include_dialogue_infos") && !request["include_dialogue_infos"].is_boolean())
        fail("invalid_request", "include_dialogue_infos must be a boolean");
    json result = inspectNpc(static_cast<oCNpc*>(vob), world, inventoryLimit);
    if (request.value("include_dialogue_infos", false))
        result["dialogue_infos"] = dialogueInfosJson(static_cast<oCNpc*>(vob),
            boundedRequestInt(request, "dialogue_info_limit", 64, 1, 256));
    const auto flag = [&request](const char* key) {
        if (!request.contains(key)) return false;
        if (!request[key].is_boolean()) fail("invalid_request", std::string(key) + " must be a boolean");
        return request[key].get<bool>();
    };
    auto* npc = static_cast<oCNpc*>(vob);
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : nullptr;
    if (flag("evaluate_conditions")) {
        requireScriptConditions();
        if (!result.contains("dialogue_infos")) fail("invalid_request", "evaluate_conditions requires include_dialogue_infos:true");
        evaluateDialogueConditions(npc, player, result["dialogue_infos"]);
    }
    if (flag("include_details")) result["details"] = npcDetailsJson(npc, player);
    if (flag("include_routine")) result["daily_routine"] = npcRoutineJson(npc);
    if (flag("include_full_inventory"))
        result["full_inventory"] = npcFullInventoryJson(npc, boundedRequestInt(request, "full_inventory_limit", 128, 1, 512));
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

// Night of the Raven uses the places the SDK calls A and B (NPC_TALENT_FOREIGNLANGUAGE, NPC_TALENT_WISPDETECTOR).
// Number 6 is the unused talent of Gothic I. The scripts of Gothic II teach and check number 12.
constexpr int kTalentPickpocket = 12;
constexpr int kTalentForeignLanguage = oCNpcTalent::NPC_TAL_A;
constexpr int kTalentWispDetector = oCNpcTalent::NPC_TAL_B;

// ZenGin keeps percentage hit chances separately from the talent skill/value fields.
int talentHitChanceIndex(int talent) {
    switch (talent) {
    case oCNpcTalent::NPC_TAL_1H: return NPC_HITCHANCE_1H;
    case oCNpcTalent::NPC_TAL_2H: return NPC_HITCHANCE_2H;
    case oCNpcTalent::NPC_TAL_BOW: return NPC_HITCHANCE_BOW;
    case oCNpcTalent::NPC_TAL_CROSSBOW: return NPC_HITCHANCE_CROSSBOW;
    default: return -1;
    }
}

// Read-only progression, magic and ranged-combat diagnostics for the player (v0.5.0).
json talentsJson(oCNpc* player) {
    struct TalentName { int id; const char* name; };
    static const TalentName talentNames[] = {
        {oCNpcTalent::NPC_TAL_1H, "one_handed"}, {oCNpcTalent::NPC_TAL_2H, "two_handed"},
        {oCNpcTalent::NPC_TAL_BOW, "bow"}, {oCNpcTalent::NPC_TAL_CROSSBOW, "crossbow"},
        {oCNpcTalent::NPC_TAL_PICKLOCK, "picklock"}, {kTalentPickpocket, "pickpocket"},
        {oCNpcTalent::NPC_TAL_MAGE, "mage"}, {oCNpcTalent::NPC_TAL_SNEAK, "sneak"},
        {oCNpcTalent::NPC_TAL_REGENERATE, "regenerate"}, {oCNpcTalent::NPC_TAL_FIREMASTER, "firemaster"},
        {oCNpcTalent::NPC_TAL_ACROBAT, "acrobat"}, {oCNpcTalent::NPC_TAL_SMITH, "smith"},
        {oCNpcTalent::NPC_TAL_RUNES, "runes"}, {oCNpcTalent::NPC_TAL_ALCHEMY, "alchemy"},
        {oCNpcTalent::NPC_TAL_TAKEANIMALTROPHY, "take_animal_trophy"},
        {kTalentForeignLanguage, "foreign_language"}, {kTalentWispDetector, "wisp_detector"},
    };
    json talents = json::array();
    for (const TalentName& talent : talentNames) {
        json row = {{"id", talent.id}, {"name", talent.name},
            {"skill", player->GetTalentSkill(talent.id)}, {"value", player->GetTalentValue(talent.id)}};
        const int index = talentHitChanceIndex(talent.id);
        if (index >= 0) row["hit_chance"] = player->GetHitChance(index);
        talents.push_back(std::move(row));
    }
    return talents;
}

json playerProgressionJson(oCNpc* player) {
    json talents = talentsJson(player);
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
    if (ranged && !(ranged->mainflag & ITM_CAT_FF)) ranged = nullptr;
    if (!ranged && (player->GetWeaponMode() == NPC_WEAPON_BOW || player->GetWeaponMode() == NPC_WEAPON_CBOW)) {
        oCItem* held = npcReportedWeapon(player);
        if (held && (held->HasFlag(ITM_FLAG_BOW) || held->HasFlag(ITM_FLAG_CROSSBOW))) ranged = held;
    }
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

void sampleLedgeAnimations(oCNpc* player, std::vector<std::string>& observed) {
    if (!player) return;
    oCAniCtrl_Human* controller = player->GetAnictrl();
    zCModel* model = controller ? controller->GetModel() : nullptr;
    if (!model) return;
    const std::pair<const char*, int> animations[] = {
        {"stand_to_jumpuplow", controller->t_stand_2_jumpuplow}, {"jumpuplow", controller->s_jumpuplow},
        {"stand_to_jumpupmid", controller->t_stand_2_jumpupmid}, {"jumpupmid", controller->s_jumpupmid},
        {"stand_to_jumpup", controller->_t_stand_2_jumpup}, {"jumpup", controller->_s_jumpup},
        {"jumpup_to_falldn", controller->_t_jumpup_2_falldn}
    };
    for (const auto& entry : animations) {
        if (entry.second < 0 || std::find(observed.begin(), observed.end(), entry.first) != observed.end()) continue;
        zCModelAni* ani = model->GetAniFromAniID(entry.second);
        if (ani && model->IsAniActive(ani)) observed.emplace_back(entry.first);
    }
}

void samplePlayerControlFrame(oCNpc* player) {
    if (!player || !pendingPlayerControl.active || pendingPlayerControl.settling) return;
    if (pendingPlayerControl.includeLedgeAnimation)
        sampleLedgeAnimations(player, pendingPlayerControl.ledgeAnimationsObserved);
    if (!pendingPlayerControl.expectedBodyState.empty()) {
        const int state = player->GetBodyState();
        auto& observed = pendingPlayerControl.observedBodyStates;
        if (observed.size() < 16 && std::find(observed.begin(), observed.end(), state) == observed.end())
            observed.push_back(state);
        if (devbridge::gameplay::bodyStateMatchesExpectation(state, pendingPlayerControl.expectedBodyState))
            pendingPlayerControl.modifierEffectObserved = true;
    }
    if (!pendingPlayerControl.ladderVobId.empty()) {
        const auto* interacting = player->GetInteractMob();
        const zCVob* selected = resolveTrackedVobHandle(pendingPlayerControl.ladderVobId, pendingPlayerControl.world);
        if (interacting && static_cast<const zCVob*>(interacting) == selected) {
            const float y = vobPosition(player).n[1];
            if (!pendingPlayerControl.ladderInteractionFrames) {
                pendingPlayerControl.ladderMinY = y;
                pendingPlayerControl.ladderMaxY = y;
            } else {
                pendingPlayerControl.ladderMinY = std::min(pendingPlayerControl.ladderMinY, y);
                pendingPlayerControl.ladderMaxY = std::max(pendingPlayerControl.ladderMaxY, y);
            }
            ++pendingPlayerControl.ladderInteractionFrames;
            pendingPlayerControl.ladderInteractionObserved = true;
        }
    }
}
json playerState(const json& request, zCWorld* world) {
    oCNpc* player = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
    if (!player) fail("player_unavailable", "player NPC is unavailable");
    json result = inspectNpc(player, world);
    result["player"] = true;
    result["body_state"] = bodyStateJson(player->GetBodyState());
    result["progression"] = playerProgressionJson(player);
    result["protection"] = damageTable(player->protection);
    result["interface"] = playerInterfaceState(player);
    if (request.contains("include_ledge_probe")) {
        if (!request["include_ledge_probe"].is_boolean())
            fail("invalid_request", "include_ledge_probe must be a boolean");
        if (request["include_ledge_probe"].get<bool>()) {
            oCAniCtrl_Human* controller = player->GetAnictrl();
            json probe = {{"available", controller != nullptr}, {"can_jump_ledge", nullptr},
                {"climb_range", nullptr}, {"jump_range", nullptr}};
            if (controller) {
                const int kind = controller->CanJumpLedge();
                probe["can_jump_ledge"] = kind != 0;
                probe["jump_ledge_kind"] = kind;
                probe["found_ledge"] = controller->GetFoundLedge() != 0;
                probe["ledge"] = nullptr;
                if (controller->GetFoundLedge()) {
                    if (const auto* ledge = controller->GetLedgeInfo())
                        probe["ledge"] = json{{"point", vec(ledge->point)}, {"normal", vec(ledge->normal)},
                            {"contact", vec(ledge->cont)}, {"max_move_forward", ledge->maxMoveForward}};
                }
                probe["jump_low_height"] = controller->config.zMV_YMAX_JUMPLOW;
                probe["jump_mid_height"] = controller->config.zMV_YMAX_JUMPMID;
                probe["climb_range"] = player->GetClimbRange();
                probe["jump_range"] = player->GetJumpRange();
            }
            result["ledge_probe"] = std::move(probe);
        }
    }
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
    if (pendingPlayerControl.inputStateSaved && zinput) {
        zinput->SetState(pendingPlayerControl.inputKey, pendingPlayerControl.savedInputState);
        if (pendingPlayerControl.secondaryInputKey)
            zinput->SetState(pendingPlayerControl.secondaryInputKey, pendingPlayerControl.savedSecondaryInputState);
        else if (pendingPlayerControl.ladderPausedKey)
            zinput->SetState(pendingPlayerControl.ladderPausedKey, pendingPlayerControl.savedSecondaryInputState);
    }
    pendingPlayerControl.inputStateSaved = false;
}

bool gameWindowActive();
bool gameHasKeyboardFocus();
bool restoreKeyboardFocus();

// The engine drops simulated input while its window lacks the keyboard focus.
json inputDiagnostics(unsigned short key) {
    int boundControls = 0;
    int pressedControls = 0;
    if (zinput) {
        zCArray<unsigned short> controls;
        zinput->GetBinding(key, controls);
        boundControls = controls.GetNum();
        for (int i = 0; i < boundControls; ++i)
            if (zinput->KeyPressed(controls[i])) ++pressedControls;
    }
    return {{"window_active", gameWindowActive()},
            {"keyboard_focus", gameHasKeyboardFocus()},
            {"bound_controls", boundControls}, {"pressed_controls", pressedControls}};
}

// A transformation spell replaces the player object while the movement that cast it still runs.
bool heroWasTransformed(oCNpc* current) {
    return pendingPlayerControl.expectManaDecrease && current && current != pendingPlayerControl.player &&
        !current->IsDead() && activeTransformation(current);
}

void completePlayerControl(bool success, const std::string& reason, bool positionSettled,
                           std::uint64_t settlementMs) {
    // A spell may take effect after input is restored, during position settlement.
    // Sample the current player before copying the final observation.
    if (pendingPlayerControl.expectManaDecrease && currentWorld() == pendingPlayerControl.world) {
        oCNpc* currentPlayer = ogame ? ogame->GetSelfPlayerVob() : oCNpc::player;
        if (currentPlayer && currentPlayer == pendingPlayerControl.player &&
            currentPlayer->GetAttribute(NPC_ATR_MANA) < pendingPlayerControl.manaBefore)
            pendingPlayerControl.manaDecreaseObserved = true;
    }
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
    if (finished.sneakStarted && world == finished.world && player && player == finished.player &&
        !player->IsDead() && heroIsSneaking(player)) player->human_ai->PC_Sneak(1);
    pendingPlayerControl = PendingPlayerControl{};
    if (finished.command == "lock_pick") {
        finishLockPick(finished, success, reason);
        return;
    }
    const bool transformed = reason == "player_transformed";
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
    if (success && !transformed && !finished.expectedBodyState.empty() && !finished.modifierEffectObserved) {
        success = false;
        finalReason = "expected_body_state_not_observed";
    }
    if (success && !transformed && finished.expectManaDecrease && !finished.manaDecreaseObserved) {
        success = false;
        finalReason = "mana_decrease_not_observed";
    }
    json response = {{"ok", success}, {"reason", finalReason}, {"start_position", vec(finished.startPosition)},
        {"end_position", vec(finalPosition)}, {"distance_moved", moved}, {"position_changed", moved >= 1.0f},
        {"elapsed_ms", unixTimeMs() - finished.startMs}, {"input_released", true},
        {"position_settled", positionSettled}, {"settlement_ms", settlementMs},
        {"control_ai_frames", finished.controlAiFrames}, {"input_state_frames", finished.inputStateFrames},
        {"direction", finished.direction},
        {"movement_method", finished.walkTo ? "forward_to_target" :
            finished.headingBasedStrafe ? "lateral_heading_forward" : "engine_direction_input"},
        {"movement_modifier", finished.walkTo && finished.secondaryInputKey == GAME_SLOW ? json("GAME_SLOW") : json(nullptr)},
        {"orientation_restored", orientationRestored},
        {"world_matched", world == finished.world}, {"player_available", player != nullptr},
        {"movement_blocked", player && player->IsMovLock() != 0}, {"player_transformed", transformed}};
    if (finished.sneakRequested) {
        response["sneak_kept"] = finished.sneakKept;
        response["sneaking_after"] = heroIsSneaking(player);
    }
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
    if (finished.includeLedgeAnimation) response["ledge_animations_observed"] = finished.ledgeAnimationsObserved;
    if (finished.nativeJump && finished.command != "player_navigate") {
        response["native_jump_submitted"] = finished.nativeJumpSubmitted;
        response["native_jump_ledge_kind"] = finished.nativeJumpLedgeKind;
    }
    if (!finished.ladderVobId.empty()) {
        response["ladder_vob_id"] = finished.ladderVobId;
        response["ladder_reversed"] = finished.ladderReversed;
        response["ladder_interaction_observed"] = finished.ladderInteractionObserved;
        response["other_mob_interaction_observed"] = finished.otherMobInteractionObserved;
        response["ladder_interaction_frames"] = finished.ladderInteractionFrames;
        response["ladder_min_y"] = finished.ladderInteractionFrames ? json(finished.ladderMinY) : json(nullptr);
        response["ladder_max_y"] = finished.ladderInteractionFrames ? json(finished.ladderMaxY) : json(nullptr);
        response["ladder_pause_observed"] = finished.ladderPauseObserved;
        response["ladder_resumed"] = finished.ladderResumed;
    }
    if (finished.expectManaDecrease) {
        response["experimental"] = true;
        response["mana_before"] = finished.manaBefore;
        response["mana_after"] = player && player == finished.player && world == finished.world
            ? json(player->GetAttribute(NPC_ATR_MANA)) : json(nullptr);
        response["mana_decrease_observed"] = finished.manaDecreaseObserved;
    }
    if (finished.walkTo) {
        response["target_position"] = vec(finished.targetPosition);
        response["target_distance"] = player ? json(targetDistance) : json(nullptr);
        response["target_reached"] = targetReached;
        response["player_health_start"] = finished.initialPlayerHealth;
        response["player_health_end"] = player ? json(player->GetAttribute(NPC_ATR_HITPOINTS)) : json(nullptr);
        response["combat_interrupted"] = finalReason == "combat_started" || finalReason == "player_damaged";
    }
    if (finished.keyboardFocusRestored) response["keyboard_focus_restored"] = true;
    if (finalReason == "input_unavailable") response["input_diagnostics"] = inputDiagnostics(finished.inputKey);
    if (finished.command == "player_navigate") {
        response["settlement_max_horizontal_step"] = finished.settleMaxHorizontalStep;
        response["settlement_max_vertical_step"] = finished.settleMaxVerticalStep;
        appendNavigationResult(response);
        clearNavigationState();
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
            finalReason == "door_locked" ? "a locked door blocks the route and the player has no matching key" :
            finalReason == "input_unavailable" ? "the engine did not accept movement input; the game window must be in the foreground" :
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
    if (heroWasTransformed(player)) {
        completePlayerControl(true, "player_transformed", false, 0);
        return;
    }
    if (!player || player != pendingPlayerControl.player || player->IsDead() || player->IsUnconscious()) {
        completePlayerControl(false, "player_unavailable", false, 0);
        return;
    }

    if (pendingPlayerControl.command == "player_navigate") reportNavigationGoal();
    // Without accepted input a stall says nothing about the route.
    const bool inputRejected = pendingPlayerControl.inputRejectedFrames >= kInputRejectedMinFrames &&
        (reason == "movement_stalled" || reason == "navigation_blocked");
    restorePlayerInput();
    const std::uint64_t now = unixTimeMs();
    pendingPlayerControl.settling = true;
    pendingPlayerControl.settlementSuccess = success;
    pendingPlayerControl.settlementReason = inputRejected ? "input_unavailable" : reason;
    pendingPlayerControl.settleStartedMs = now;
    pendingPlayerControl.settleStableSinceMs = now;
    pendingPlayerControl.settleLastSampleMs = now;
    pendingPlayerControl.settleStablePosition = vobPosition(player);
    pendingPlayerControl.settleLastPosition = pendingPlayerControl.settleStablePosition;
    pendingPlayerControl.settleMaxHorizontalStep = pendingPlayerControl.settleMaxVerticalStep = 0.0f;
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
    if (heroWasTransformed(player)) {
        completePlayerControl(true, "player_transformed", false, unixTimeMs() - pendingPlayerControl.settleStartedMs);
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
    // Keep the final facing direction while the released character settles.
    if (pendingPlayerControl.settlementReason == "interaction_ready" &&
        now - pendingPlayerControl.settleLastSampleMs >= sampleIntervalMs)
        confirmNavigationInteraction(world, player);
    if (!pendingPlayerControl.settlePositionValid) {
        pendingPlayerControl.settleStablePosition = vobPosition(player);
        pendingPlayerControl.settlePositionValid = true;
        pendingPlayerControl.settleStableSinceMs = now;
        pendingPlayerControl.settleLastSampleMs = now;
    } else if (now - pendingPlayerControl.settleLastSampleMs >= sampleIntervalMs) {
        const zVEC3 position = vobPosition(player);
        const zVEC3 delta = subVec(position, pendingPlayerControl.settleLastPosition);
        pendingPlayerControl.settleMaxHorizontalStep = std::max(pendingPlayerControl.settleMaxHorizontalStep,
            std::sqrt(delta.n[0] * delta.n[0] + delta.n[2] * delta.n[2]));
        pendingPlayerControl.settleMaxVerticalStep = std::max(pendingPlayerControl.settleMaxVerticalStep, std::abs(delta.n[1]));
        pendingPlayerControl.settleLastPosition = position;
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
            if (pendingPlayerControl.command == "player_navigate" && retryNavigationArrival(now)) {
                pendingPlayerControl.settling = false;
                pendingPlayerControl.settlementReason.clear();
                return;
            }
            success = false;
            finalReason = "target_overshot";
        }
    }
    if (reason == "interaction_ready" && (!positionSettled || !confirmNavigationInteraction(world, player))) {
        if (retryInteractionApproach(now)) {
            pendingPlayerControl.settling = false;
            pendingPlayerControl.settlementReason.clear();
            return;
        }
        success = false;
        finalReason = positionSettled ? "interaction_unavailable" : "movement_unsettled";
    }
    completePlayerControl(success, finalReason, positionSettled, now - pendingPlayerControl.settleStartedMs);
}

bool heroIsSneaking(oCNpc* player) {
    return player && player->human_ai && player->human_ai->walkmode == ANI_WALKMODE_SNEAK;
}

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
    if (player->IsMovLock())
        fail("player_movement_locked", "an open window, document or dialogue holds the hero; close it first (see container_state and document_state)");
    if (walkTo && npcHasHostileCombatTarget(player))
        fail("combat_started", "player walk-to is unavailable while a hostile target is active");
    if (!zinput) fail("input_unavailable", "game input system is unavailable");

    PendingPlayerControl operation;
    operation.active = true;
    operation.walkTo = walkTo;
    if (request.contains("sneak")) {
        if (!request["sneak"].is_boolean()) fail("invalid_request", "sneak must be a boolean");
        operation.sneakRequested = request["sneak"].get<bool>();
    }
    if (request.contains("include_ledge_animation")) {
        if (!request["include_ledge_animation"].is_boolean())
            fail("invalid_request", "include_ledge_animation must be a boolean");
        operation.includeLedgeAnimation = request["include_ledge_animation"].get<bool>();
    }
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
        if (request.contains("target") && request.contains("waypoint"))
            fail("invalid_request", "provide target or waypoint, not both");
        if (request.contains("target")) operation.targetPosition = readVec(request.at("target"));
        else if (request.contains("waypoint") && request["waypoint"].is_string() && world->wayNet) {
            const std::string waypointName = request["waypoint"].get<std::string>();
            if (waypointName.empty() || waypointName.size() > 128 || waypointName.find('\0') != std::string::npos)
                fail("invalid_request", "waypoint name must contain 1..128 characters");
            const std::string encoded = transcode(waypointName, CP_UTF8, 1250);
            zCWaypoint* waypoint = world->wayNet->GetWaypoint(zSTRING(encoded.c_str()));
            if (!waypoint) fail("waypoint_not_found", "walk target waypoint was not found");
            operation.targetPosition = waypoint->GetPositionWorld();
        } else fail("invalid_request", "player_walk_to requires target coordinates or waypoint");
        operation.tolerance = boundedRequestFloat(request, "tolerance", 100.0f, 20.0f, 1000.0f);
        operation.stallLimitMs = static_cast<std::uint64_t>(boundedRequestInt(request, "stagnation_ms", 2500, 500, 10000));
        operation.lastDistance = distanceBetween(operation.startPosition, operation.targetPosition);
        checkRequestControl(id, requestState.deadlineMs);
        zVEC3 unitHeading;
        if (unitHorizontalDirection(
                zVEC3(operation.targetPosition.n[0] - operation.startPosition.n[0], 0.0f,
                      operation.targetPosition.n[2] - operation.startPosition.n[2]), unitHeading)) {
            player->SetHeadingAtWorld(unitHeading);
        }
        operation.inputKey = GAME_UP;
        // The slow key would end a lasting sneak mode.
        operation.secondaryInputKey = operation.sneakRequested || heroIsSneaking(player) ? 0 : GAME_SLOW;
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
                if (request.contains("native_jump")) {
                    if (!request["native_jump"].is_string())
                        fail("invalid_request", "native_jump must be standing or forward");
                    const std::string mode = request["native_jump"].get<std::string>();
                    if (mode != "standing" && mode != "forward")
                        fail("invalid_request", "native_jump must be standing or forward");
                    operation.nativeJump = true;
                    operation.includeLedgeAnimation = true;
                    operation.inputKey = mode == "forward" ? GAME_UP : 0;
                    operation.secondaryInputKey = 0;
                    operation.modifierKeyName = "native_jump";
                }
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
                {"GAME_SLOW", GAME_SLOW}, {"GAME_ACTION", GAME_ACTION}};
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
            if (request.contains("ladder_reverse_after_ms") && !request.contains("ladder_vob_id"))
                fail("invalid_request", "ladder reversal requires a ladder handle");
            if (request.contains("ladder_vob_id")) {
                if (!settings.allowWorldInteractions)
                    fail("capability_disabled", "ladder input requires world interactions to be enabled");
                if (!request["ladder_vob_id"].is_string() || request["ladder_vob_id"].get<std::string>().empty() ||
                    request["ladder_vob_id"].get<std::string>().size() > 64 ||
                    !((resolved[0] == GAME_ACTION && (resolved[1] == GAME_UP || resolved[1] == GAME_DOWN)) ||
                      (resolved[1] == GAME_ACTION && (resolved[0] == GAME_UP || resolved[0] == GAME_DOWN))) ||
                    duration > 15000 || request.value("expect_body_state", std::string{}) != "climb")
                    fail("invalid_request", "ladder input requires ACTION with UP or DOWN, climb expectation and at most 15000 ms");
                int reverseAfter = 0;
                if (request.contains("ladder_reverse_after_ms")) {
                    if (duration < 200) fail("invalid_request", "ladder reversal requires at least 200 ms");
                    reverseAfter = boundedRequestInt(request, "ladder_reverse_after_ms", 0, 100, duration - 100);
                }
                const bool pauseAfter = request.contains("ladder_pause_after_ms");
                const bool pauseDuration = request.contains("ladder_pause_ms");
                if (pauseAfter != pauseDuration || (pauseAfter && reverseAfter))
                    fail("invalid_request", "ladder pause requires both timing fields and cannot be combined with reversal");
                if (pauseAfter) {
                    if (duration < 400) fail("invalid_request", "ladder pause requires at least 400 ms");
                    const int after = boundedRequestInt(request, "ladder_pause_after_ms", 0, 100, duration - 200);
                    const int pause = boundedRequestInt(request, "ladder_pause_ms", 0, 100, duration - after - 100);
                    operation.ladderPauseAtMs = operation.startMs + static_cast<std::uint64_t>(after);
                    operation.ladderResumeAtMs = operation.ladderPauseAtMs + static_cast<std::uint64_t>(pause);
                }
                operation.ladderVobId = request["ladder_vob_id"].get<std::string>();
                zCVob* ladder = resolveVobHandleFresh(operation.ladderVobId, world);
                if (!ladder || !classIsOrDerives(ladder, oCMobLadder::classDef))
                    fail("stale_vob", "ladder handle is unavailable or does not identify a ladder");
                auto* mob = static_cast<oCMobLadder*>(ladder);
                const float distance = player->GetDistanceToVob(*mob);
                const zVEC3 position = vobPosition(player);
                float boundsDistanceSquared = 0.0f;
                for (int axis = 0; axis < 3; ++axis) {
                    const float delta = std::max({mob->bbox3D.mins.n[axis] - position.n[axis],
                        position.n[axis] - mob->bbox3D.maxs.n[axis], 0.0f});
                    boundsDistanceSquared += delta * delta;
                }
                const bool nearBounds = std::isfinite(boundsDistanceSquared) && boundsDistanceSquared <= 160.0f * 160.0f;
                if (player->GetInteractMob() != mob && !nearBounds &&
                    (!std::isfinite(distance) || distance > 300.0f || !mob->CanInteractWith(player)))
                    fail("interaction_unavailable", "player cannot interact with this ladder");
                if (request.value("expect_mana_decrease", false))
                    fail("invalid_request", "ladder input cannot expect a mana decrease");
                // Keep ACTION held while changing direction. Releasing it between requests
                // can detach the player from the ladder before the next request arrives.
                operation.inputKey = GAME_ACTION;
                operation.secondaryInputKey = resolved[0] == GAME_ACTION ? resolved[1] : resolved[0];
                if (reverseAfter) {
                    operation.ladderReverseAtMs = operation.startMs + static_cast<std::uint64_t>(reverseAfter);
                }
            } else if (resolved[0] == GAME_ACTION || resolved[1] == GAME_ACTION) {
                if (!settings.allowWorldInteractions)
                    fail("capability_disabled", "spell input requires world interactions to be enabled");
                if (duration > 3000) fail("invalid_request", "spell input duration must not exceed 3000 ms");
                if (player->GetWeaponMode() != 7 || player->GetActiveSpellNr() < 0)
                    fail("spell_not_ready", "GAME_ACTION requires a readied spell");
                operation.expectManaDecrease = request.value("expect_mana_decrease", false);
                if (operation.expectManaDecrease) operation.manaBefore = player->GetAttribute(NPC_ATR_MANA);
            }
            operation.modifierKeyName = joined;
            if (!request.contains("expect_body_state") && !operation.expectManaDecrease)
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
    if (request.contains("native_jump") && !operation.nativeJump)
        fail("invalid_request", "native_jump requires jump_forward");
    if ((request.contains("ladder_pause_after_ms") || request.contains("ladder_pause_ms")) &&
        operation.ladderVobId.empty())
        fail("invalid_request", "ladder pause requires a ladder handle");
    if (operation.sneakRequested && !heroIsSneaking(player)) {
        if (!player->human_ai || !player->human_ai->CanToggleWalkModeTo(ANI_WALKMODE_SNEAK))
            fail("sneak_unavailable", "the engine does not let the hero sneak now; the skill, water, the ground or an animation still in progress may prevent it");
        player->human_ai->PC_Sneak(1);
        if (!heroIsSneaking(player)) fail("sneak_unavailable", "the engine did not start sneaking");
        operation.sneakStarted = true;
    }
    operation.savedInputState = operation.inputKey && zinput->GetState(operation.inputKey) > 0.0f ? 1 : 0;
    operation.savedSecondaryInputState = operation.secondaryInputKey &&
        zinput->GetState(operation.secondaryInputKey) > 0.0f ? 1 : 0;
    operation.inputStateSaved = operation.inputKey != 0;
    pendingPlayerControl = operation;
    if (operation.headingBasedStrafe) player->SetHeadingAtWorld(operation.movementHeading);
    if (operation.inputKey && !operation.nativeJump) zinput->SetState(operation.inputKey, 1);
    if (!operation.ladderVobId.empty() && operation.secondaryInputKey)
        zinput->SetState(operation.secondaryInputKey, 1);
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
            finishPlayerControl(false, "player_unavailable");   // or player_transformed
            return;
        }
        if (pendingPlayerControl.sneakRequested && !heroIsSneaking(player)) pendingPlayerControl.sneakKept = false;
        if (!pendingPlayerControl.ladderVobId.empty() &&
            vobHandleRegistry.byId.find(pendingPlayerControl.ladderVobId) == vobHandleRegistry.byId.end()) {
            finishPlayerControl(false, "stale_vob");
            return;
        }
        if (!pendingPlayerControl.ladderVobId.empty()) {
            const auto selected = vobHandleRegistry.byId.find(pendingPlayerControl.ladderVobId);
            const auto* interacting = player->GetInteractMob();
            if (interacting && selected != vobHandleRegistry.byId.end()) {
                if (static_cast<const zCVob*>(interacting) == selected->second)
                    pendingPlayerControl.ladderInteractionObserved = true;
                else
                    pendingPlayerControl.otherMobInteractionObserved = true;
            }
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
        if (pendingPlayerControl.inputRejectedFrames && restoreKeyboardFocus()) {
            pendingPlayerControl.keyboardFocusRestored = true;
            pendingPlayerControl.inputRejectedFrames = 0;
        }
        if (pendingPlayerControl.inputRejectedFrames >= kInputRejectedMinFrames &&
            unixTimeMs() - pendingPlayerControl.inputRejectedSinceMs >= kInputRejectedLimitMs) {
            finishPlayerControl(false, "input_unavailable");
            return;
        }
        if (pendingPlayerControl.command == "player_navigate") {
            processNavigationControl();
            return;
        }
        const std::uint64_t now = unixTimeMs();
        if (pendingPlayerControl.ladderPauseAtMs && !pendingPlayerControl.ladderPauseObserved &&
            now >= pendingPlayerControl.ladderPauseAtMs && now < pendingPlayerControl.ladderResumeAtMs && zinput) {
            pendingPlayerControl.ladderPausedKey = pendingPlayerControl.secondaryInputKey;
            zinput->SetState(pendingPlayerControl.ladderPausedKey, pendingPlayerControl.savedSecondaryInputState);
            pendingPlayerControl.secondaryInputKey = 0;
            pendingPlayerControl.ladderPaused = true;
            pendingPlayerControl.ladderPauseObserved = true;
        }
        if (pendingPlayerControl.ladderPaused && now >= pendingPlayerControl.ladderResumeAtMs && zinput) {
            pendingPlayerControl.secondaryInputKey = pendingPlayerControl.ladderPausedKey;
            pendingPlayerControl.ladderPausedKey = 0;
            pendingPlayerControl.ladderPaused = false;
            pendingPlayerControl.ladderResumed = true;
        }
        if (pendingPlayerControl.ladderReverseAtMs && !pendingPlayerControl.ladderReversed &&
            now >= pendingPlayerControl.ladderReverseAtMs && now < pendingPlayerControl.endMs && zinput) {
            zinput->SetState(pendingPlayerControl.secondaryInputKey, pendingPlayerControl.savedSecondaryInputState);
            pendingPlayerControl.secondaryInputKey = pendingPlayerControl.secondaryInputKey == GAME_UP ? GAME_DOWN : GAME_UP;
            pendingPlayerControl.savedSecondaryInputState =
                zinput->GetState(pendingPlayerControl.secondaryInputKey) > 0.0f ? 1 : 0;
            pendingPlayerControl.ladderReversed = true;
        }
        // Ladder interaction is processed outside the player's AI hook. Keep both
        // keys visible to the engine until completion, reversal or cancellation.
        if (!pendingPlayerControl.ladderVobId.empty() && zinput) {
            zinput->SetState(pendingPlayerControl.inputKey, 1);
            if (pendingPlayerControl.secondaryInputKey) zinput->SetState(pendingPlayerControl.secondaryInputKey, 1);
        }
        if (pendingPlayerControl.includeLedgeAnimation)
            sampleLedgeAnimations(player, pendingPlayerControl.ledgeAnimationsObserved);
        if (pendingPlayerControl.expectManaDecrease && player->GetAttribute(NPC_ATR_MANA) < pendingPlayerControl.manaBefore)
            pendingPlayerControl.manaDecreaseObserved = true;
        if (!pendingPlayerControl.expectedBodyState.empty()) {
            const int bodyState = player->GetBodyState();
            std::vector<int>& observed = pendingPlayerControl.observedBodyStates;
            if (observed.size() < 16 && std::find(observed.begin(), observed.end(), bodyState) == observed.end())
                observed.push_back(bodyState);
            if (devbridge::gameplay::bodyStateMatchesExpectation(bodyState, pendingPlayerControl.expectedBodyState))
                pendingPlayerControl.modifierEffectObserved = true;
        }
        if (pendingPlayerControl.walkTo) {
            const float distance = distanceBetween(vobPosition(player), pendingPlayerControl.targetPosition);
            if (distance <= pendingPlayerControl.tolerance) {
                finishPlayerControl(true, "target_reached");
                return;
            }
            if (pendingPlayerControl.lastDistance - distance >= 10.0f) {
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
    // Checked before the hero moves: an invalid request must not change anything.
    const bool hasLookAt = request.contains("look_at");
    const zVEC3 lookAt = hasLookAt ? readVec(request.at("look_at")) : zVEC3(0, 0, 0);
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
        if (hasLookAt) {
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
    if (hasLookAt) {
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
    pendingScreenshot = PendingScreenshot{};
    pendingScreenshot.active = true;
    pendingScreenshot.id = id;
    pendingScreenshot.filename = "devbridge-" + id + ".tga";
}

// The picture is copied from the renderer in the game thread and written by a worker. One
// uncompressed frame has several megabytes, which a slow disk would turn into a visible stall.
struct ScreenshotWriteJob {
    std::filesystem::path directory;
    std::filesystem::path path;
    unsigned char header[18]{};
    std::vector<unsigned char> pixels;
    const char* errorCode = nullptr;
    const char* error = "";
    std::uintmax_t bytes = 0;
};
ScreenshotWriteJob* pendingScreenshotWrite = nullptr;
std::atomic<bool> screenshotWriteFinished{false};

DWORD WINAPI bridgeScreenshotWriteWorker(void* parameter) {
    RuntimeWorkerHealth health;
    auto* job = static_cast<ScreenshotWriteJob*>(parameter);
    if (!job) return 0;
    const auto failed = [job](const char* code, const char* text) { job->errorCode = code; job->error = text; };
    try {
        std::error_code ec;
        std::filesystem::create_directories(job->directory, ec);
        if (ec) failed("screenshot_directory_unavailable", "cannot create screenshot output directory");
        else {
            // CREATE_NEW never replaces an existing file, not even one that appeared just now.
            const HANDLE file = CreateFileW(job->path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                            CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) {
                if (GetLastError() == ERROR_FILE_EXISTS) failed("screenshot_exists", "screenshot path already exists");
                else failed("screenshot_save_failed", "screenshot output file could not be opened");
            } else {
                DWORD written = 0;
                bool ok = WriteFile(file, job->header, sizeof(job->header), &written, nullptr) && written == sizeof(job->header);
                for (std::size_t done = 0; ok && done < job->pixels.size(); done += written)
                    ok = WriteFile(file, job->pixels.data() + done,
                        static_cast<DWORD>(std::min<std::size_t>(job->pixels.size() - done, 1u << 20)), &written, nullptr) && written > 0;
                CloseHandle(file);
                if (ok) job->bytes = sizeof(job->header) + job->pixels.size();
                else {
                    std::filesystem::remove(job->path, ec);
                    failed("screenshot_save_failed", "screenshot image data could not be written");
                }
            }
        }
    } catch (...) {
        failed("screenshot_failed", "unexpected screenshot error");
    }
    screenshotWriteFinished.store(true, std::memory_order_release);
    return 0;
}

void processPendingScreenshotWrite() {
    if (!pendingScreenshotWrite || !screenshotWriteFinished.load(std::memory_order_acquire)) return;
    screenshotWriteFinished.store(false, std::memory_order_relaxed);
    const std::unique_ptr<ScreenshotWriteJob> job(pendingScreenshotWrite);
    pendingScreenshotWrite = nullptr;
    const PendingScreenshot finished = pendingScreenshot;
    pendingScreenshot = PendingScreenshot{};
    if (job->errorCode) { queueError(finished.id, "screenshot", job->errorCode, job->error); return; }
    queueResponse({{"ok", true}, {"filename", finished.filename}, {"path", job->path.string()},
        {"format", "TGA"}, {"bytes", job->bytes}, {"capture_stage", "after_render_blit"}}, finished.id, "screenshot");
}

void capturePendingScreenshot() {
    if (!pendingScreenshot.active || pendingScreenshot.captured) return;
    const std::string id = pendingScreenshot.id;
    const auto refuse = [&id](const char* code, const std::string& text) {
        pendingScreenshot = PendingScreenshot{};
        queueError(id, "screenshot", code, text);
    };
    try {
        checkRequestControl(id, requestState.deadlineMs);
        if (!zrenderer) fail("renderer_unavailable", "renderer is unavailable");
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
        // 64-bit arithmetic: 65535 x 65535 x 4 does not fit into the 32-bit size type.
        const std::uint64_t pixelBytes = static_cast<std::uint64_t>(textureInfo.sizeX) *
            static_cast<std::uint64_t>(textureInfo.sizeY) * 4;
        if (pixelBytes > 256u * 1024u * 1024u)
            fail("screenshot_capture_failed", "screenshot buffer exceeds the supported size");

        std::unique_ptr<ScreenshotWriteJob> job(new ScreenshotWriteJob());
        job->directory = exchangeDirectory();
        job->path = job->directory / std::filesystem::path(pendingScreenshot.filename);
        job->pixels.resize(static_cast<std::size_t>(pixelBytes));
        if (!image->CopyTextureDataTo(0, job->pixels.data(), textureInfo.sizeX * 4))
            fail("screenshot_capture_failed", "renderer could not copy screenshot pixels");
        job->header[2] = 2; // Uncompressed true-color TGA.
        job->header[12] = static_cast<unsigned char>(textureInfo.sizeX & 0xff);
        job->header[13] = static_cast<unsigned char>((textureInfo.sizeX >> 8) & 0xff);
        job->header[14] = static_cast<unsigned char>(textureInfo.sizeY & 0xff);
        job->header[15] = static_cast<unsigned char>((textureInfo.sizeY >> 8) & 0xff);
        job->header[16] = 32;
        job->header[17] = 0x28; // Eight alpha bits, top-left image origin.
        screenshotWriteFinished.store(false, std::memory_order_relaxed);
        pendingScreenshotWrite = job.get();
        if (!QueueUserWorkItem(&bridgeScreenshotWriteWorker, job.get(), WT_EXECUTELONGFUNCTION)) {
            pendingScreenshotWrite = nullptr;
            fail("screenshot_save_failed", "screenshot writer could not be started");
        }
        job.release();
        pendingScreenshot.captured = true;
    } catch (const BridgeError& error) {
        refuse(error.code.c_str(), error.what());
    } catch (const std::exception& error) {
        refuse("screenshot_failed", safeErrorText(error.what()));
    } catch (...) {
        refuse("screenshot_failed", "unexpected screenshot error");
    }
}

void finishMonitor(bool success, const std::string& reason = {}) {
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
    queueResponse(std::move(response), finished.id, "monitor");
}

json daedalusRead(const json& request);
json inspectNpc(oCNpc* npc, zCWorld* world, int inventoryLimit);
json audioDiagnosticSnapshot(int limit);
json visualMonitorSignature(zCVob* vob, zCWorld* world);
json resourceDiagnostics(const json& request);

json readMonitorSymbols(const json& selectors) {
    json values = json::array();
    for (const auto& selector : selectors) {
        const std::string name = selector.at("symbol").get<std::string>();
        const int index = selector.at("index").get<int>();
        const json read = daedalusRead({{"symbol", name}, {"start_index", index}, {"count", 1}});
        if (!read.value("value_available", false) || !read.contains("values") || read["values"].empty())
            fail("symbol_value_unavailable", "monitor requires a readable global scalar or array element");
        values.push_back({{"symbol", name}, {"index", index}, {"value", read["values"][0]}});
    }
    return values;
}

void beginMonitor(const json& request, const std::string& id, zCWorld* world) {
    if (!world) fail("world_not_ready", "no world is currently loaded");
    if (pendingMonitor.active) fail("operation_busy", "a monitor request is already active");
    const std::string targetType = request.value("target_type", std::string{});
    if (targetType != "player" && targetType != "npc" && targetType != "mover" &&
        targetType != "daedalus" && targetType != "visual" && targetType != "audio" && targetType != "resource")
        fail("invalid_request", "unsupported monitor target_type");
    PendingMonitor monitor;
    monitor.active = true;
    monitor.id = id;
    monitor.targetType = targetType;
    monitor.world = world;
    monitor.worldGeneration = vobHandleRegistry.worldGeneration;
    monitor.startMs = unixTimeMs();
    monitor.endMs = monitor.startMs + static_cast<std::uint64_t>(boundedRequestInt(request, "duration_ms", 5000, 100, 30000));
    monitor.intervalMs = boundedRequestInt(request, "interval_ms", 250, 50, 5000);
    monitor.maxSamples = boundedRequestInt(request, "max_samples", 100, 1, 256);
    monitor.stallLimitMs = static_cast<std::uint64_t>(boundedRequestInt(request, "stagnation_ms", 0, 0, 10000));
    monitor.requestDeadlineMs = requestState.deadlineMs;
    monitor.nextSampleMs = monitor.startMs;
    if (targetType == "daedalus") {
        if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
        if (!request.contains("symbols") || !request["symbols"].is_array() ||
            request["symbols"].empty() || request["symbols"].size() > 32)
            fail("invalid_request", "symbols must contain 1..32 names or {symbol,index} objects");
        if (request.contains("stop_on_change") && !request["stop_on_change"].is_boolean())
            fail("invalid_request", "stop_on_change must be a boolean");
        monitor.stopOnChange = request.value("stop_on_change", false);
        monitor.daedalusParser = parser;
        monitor.intervalMs = std::max(monitor.intervalMs, 100);
        std::set<std::pair<std::string, int>> seen;
        for (const auto& item : request["symbols"]) {
            std::string symbol;
            int index = 0;
            if (item.is_string()) symbol = item.get<std::string>();
            else if (item.is_object() && item.contains("symbol") && item["symbol"].is_string()) {
                symbol = item["symbol"].get<std::string>();
                index = boundedRequestInt(item, "index", 0, 0, 4095);
            } else fail("invalid_request", "each symbol must be a name or {symbol,index}");
            if (!validSymbolName(symbol) || !seen.emplace(symbol, index).second)
                fail("invalid_request", "invalid or duplicate symbol selector");
            monitor.daedalusSelectors.push_back({{"symbol", symbol}, {"index", index}});
        }
        monitor.daedalusPrevious = readMonitorSymbols(monitor.daedalusSelectors);
    } else if (targetType == "visual" || targetType == "audio" || targetType == "resource") {
        monitor.intervalMs = std::max(monitor.intervalMs, 200);
        monitor.maxSamples = std::min(monitor.maxSamples, 64);
        if (request.contains("stop_on_change") && !request["stop_on_change"].is_boolean())
            fail("invalid_request", "stop_on_change must be a boolean");
        monitor.stopOnChange = request.value("stop_on_change", false);
        if (targetType == "visual") {
            if (!request.contains("target") || !request["target"].is_string())
                fail("invalid_request", "visual monitoring requires a target name");
            monitor.targetName = request["target"].get<std::string>();
            if (monitor.targetName.empty() || monitor.targetName.size() > 128)
                fail("invalid_request", "target name must contain 1..128 characters");
            zCVob* target = findVobByName(world, monitor.targetName);
            if (!target) fail("target_not_found", "visual target was not found");
            monitor.visualHandle = vobHandle(target);
            monitor.audiovisualPrevious = visualMonitorSignature(target, world);
        } else if (targetType == "audio") monitor.audiovisualPrevious = audioDiagnosticSnapshot(32);
        else {
            if (!request.contains("names")) fail("invalid_request", "resource monitoring requires names");
            monitor.resourceSelectors = request["names"];
            monitor.audiovisualPrevious = resourceDiagnostics({{"names", monitor.resourceSelectors}});
            monitor.intervalMs = std::max(monitor.intervalMs, 1000);
            monitor.maxSamples = std::min(monitor.maxSamples, 32);
        }
    } else if (targetType == "npc" || targetType == "mover") {
        if (!request.contains("target") || !request["target"].is_string())
            fail("invalid_request", "npc and mover monitoring require target name");
        monitor.targetName = request["target"].get<std::string>();
        if (monitor.targetName.empty() || monitor.targetName.size() > 128)
            fail("invalid_request", "monitor target name must contain 1..128 characters");
        zCVob* target = findVobByName(world, monitor.targetName);
        if (!target) fail("target_not_found", "monitored VOb was not found");
        monitor.initialTarget = target;
        const std::string type = className(target);
        if (targetType == "npc" && type.find("oCNpc") == std::string::npos)
            fail("object_not_npc", "monitor target is not an NPC");
        if (targetType == "mover" && type.find("zCMover") == std::string::npos)
            fail("object_not_mover", "monitor target is not a mover");
        if (request.contains("include_ai_changes") && !request["include_ai_changes"].is_boolean())
            fail("invalid_request", "include_ai_changes must be a boolean");
        monitor.includeAiChanges = targetType == "npc" && request.value("include_ai_changes", false);
        if (monitor.includeAiChanges) monitor.intervalMs = std::max(monitor.intervalMs, 200);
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

void processPendingMonitor() {
    if (!pendingMonitor.active) return;
    const std::string id = pendingMonitor.id;
    try {
        checkRequestControl(id, pendingMonitor.requestDeadlineMs);
        zCWorld* world = currentWorld();
        if (!world || world != pendingMonitor.world ||
            pendingMonitor.worldGeneration != vobHandleRegistry.worldGeneration) {
            finishMonitor(false, "world_changed");
            return;
        }
        const std::uint64_t now = unixTimeMs();
        if (now < pendingMonitor.nextSampleMs) return;

        if (pendingMonitor.targetType == "visual" || pendingMonitor.targetType == "audio" || pendingMonitor.targetType == "resource") {
            json value;
            if (pendingMonitor.targetType == "visual") {
                zCVob* target = resolveTrackedVobHandle(pendingMonitor.visualHandle, world);
                if (!target) { finishMonitor(false, "target_not_found"); return; }
                value = visualMonitorSignature(target, world);
            } else if (pendingMonitor.targetType == "audio") value = audioDiagnosticSnapshot(32);
            else value = resourceDiagnostics({{"names", pendingMonitor.resourceSelectors}});
            // Positions and volume can vary every frame; compare only lifecycle fields.
            json signature = value;
            if (pendingMonitor.targetType == "audio" && signature.contains("sounds"))
                for (auto& sound : signature["sounds"]) {
                    sound.erase("position"); sound.erase("volume_raw"); sound.erase("radius");
                }
            if (pendingMonitor.targetType == "audio" && pendingMonitor.audiovisualPrevious.is_object() &&
                pendingMonitor.audiovisualPrevious.contains("sounds"))
                for (auto& sound : pendingMonitor.audiovisualPrevious["sounds"]) {
                    sound.erase("position"); sound.erase("volume_raw"); sound.erase("radius");
                }
            const bool changed = !pendingMonitor.audiovisualPrevious.is_null() &&
                signature != pendingMonitor.audiovisualPrevious;
            if (changed) {
                json change = {{"before", pendingMonitor.audiovisualPrevious}, {"after", signature},
                    {"observation_method", "bounded_sampling"}, {"target", pendingMonitor.targetName}};
                if (pendingMonitor.targetType == "visual") {
                    if (pendingMonitor.audiovisualPrevious["visual_name"] != signature["visual_name"])
                        appendRuntimeEvent("visual.model_changed", change);
                    if (pendingMonitor.audiovisualPrevious["animations"] != signature["animations"])
                        appendRuntimeEvent("visual.animation_changed", change);
                    if (pendingMonitor.audiovisualPrevious["effect"] != signature["effect"])
                        appendRuntimeEvent("visual.effect_changed", change);
                    if (pendingMonitor.audiovisualPrevious["center_in_viewport"] != signature["center_in_viewport"])
                        appendRuntimeEvent("visual.camera_projection_changed", change);
                } else if (pendingMonitor.targetType == "resource") {
                    appendRuntimeEvent("resource.availability_changed", change);
                } else {
                    if (pendingMonitor.audiovisualPrevious["music"] != signature["music"])
                        appendRuntimeEvent("audio.music_changed", change);
                    std::set<int> beforeHandles, afterHandles;
                    for (const auto& sound : pendingMonitor.audiovisualPrevious["sounds"])
                        beforeHandles.insert(sound["handle"].get<int>());
                    for (const auto& sound : signature["sounds"]) afterHandles.insert(sound["handle"].get<int>());
                    for (int handle : afterHandles) if (!beforeHandles.contains(handle))
                        appendRuntimeEvent("audio.sound_observed_started", {{"handle", handle}, {"method", "sampling"}});
                    for (int handle : beforeHandles) if (!afterHandles.contains(handle))
                        appendRuntimeEvent("audio.sound_observed_ended", {{"handle", handle}, {"method", "sampling"}});
                }
            }
            pendingMonitor.samples.push_back({{"index", pendingMonitor.samples.size()},
                {"elapsed_ms", now - pendingMonitor.startMs}, {"value", value}, {"changed", changed}});
            pendingMonitor.audiovisualPrevious = std::move(signature);
            pendingMonitor.nextSampleMs = now + static_cast<std::uint64_t>(pendingMonitor.intervalMs);
            if ((changed && pendingMonitor.stopOnChange) || now >= pendingMonitor.endMs ||
                pendingMonitor.samples.size() >= static_cast<std::size_t>(pendingMonitor.maxSamples))
                finishMonitor(true, changed && pendingMonitor.stopOnChange ? "changed" :
                    now >= pendingMonitor.endMs ? "completed" : "sample_limit");
            return;
        }

        if (pendingMonitor.targetType == "daedalus") {
            if (!parser || parser != pendingMonitor.daedalusParser || !gameMan || !gameMan->IsGameRunning()) {
                finishMonitor(false, "parser_changed"); return;
            }
            json values = readMonitorSymbols(pendingMonitor.daedalusSelectors);
            json changes = json::array();
            for (std::size_t i = 0; i < values.size(); ++i) {
                const json& before = pendingMonitor.daedalusPrevious[i];
                if (before["value"] == values[i]["value"]) continue;
                json change = {{"symbol", values[i]["symbol"]}, {"index", values[i]["index"]},
                    {"before", before["value"]}, {"after", values[i]["value"]},
                    {"time_unix_ms", now}, {"world_generation", vobHandleRegistry.worldGeneration},
                    {"world_name", transcode(world->m_strlevelName.ToChar(), 1250, CP_UTF8)},
                    {"context", "sampled_change"}};
                changes.push_back(change);
                appendRuntimeEvent("script.variable_changed", change);
            }
            pendingMonitor.samples.push_back({{"index", pendingMonitor.samples.size()},
                {"elapsed_ms", now - pendingMonitor.startMs}, {"values", values}, {"changes", changes}});
            pendingMonitor.daedalusPrevious = std::move(values);
            pendingMonitor.nextSampleMs = now + static_cast<std::uint64_t>(pendingMonitor.intervalMs);
            if ((pendingMonitor.stopOnChange && !changes.empty()) || now >= pendingMonitor.endMs ||
                pendingMonitor.samples.size() >= static_cast<std::size_t>(pendingMonitor.maxSamples))
                finishMonitor(true, pendingMonitor.stopOnChange && !changes.empty() ? "changed" :
                    now >= pendingMonitor.endMs ? "completed" : "sample_limit");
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
            if (targetVob != pendingMonitor.initialTarget) {
                finishMonitor(false, "target_not_found"); return;
            }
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
            if (pendingMonitor.includeAiChanges) {
                const json inspection = inspectNpc(npc, world, 0);
                const json ai = inspection.value("ai", json::object());
                const json combat = inspection.value("combat", json::object());
                const json perception = inspection.value("perception", json::object());
                const json signature = {{"state_id", ai.value("state_id", -1)},
                    {"state", ai.value("state", std::string{})}, {"routine", ai.value("routine", std::string{})},
                    {"routine_active", ai.value("routine_active", false)},
                    {"current_action", ai.value("current_action", std::string{})},
                    {"next_action", ai.value("next_action", std::string{})},
                    {"action_phase", ai.value("action_phase", -1)},
                    {"target_position", ai.value("target_position", json(nullptr))},
                    {"enemy", combat.value("enemy", json(nullptr))},
                    {"perception_active_raw", perception.value("active_raw", -1)}};
                sample["ai_observation"] = signature;
                if (!pendingMonitor.previousAi.is_null() && pendingMonitor.previousAi != signature) {
                    const json change = {{"vob_id", inspection.value("vob_id", std::string{})},
                        {"name", inspection.value("name", std::string{})}, {"before", pendingMonitor.previousAi},
                        {"after", signature}, {"observation_method", "monitor_sampling"}};
                    sample["ai_change"] = change;
                    appendRuntimeEvent("world.npc_state_transition", change);
                }
                pendingMonitor.previousAi = signature;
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

// A bounded background watch lets a client issue normal requests between samples.
// The watch only reads engine state on the game thread.
struct DiagnosticWatch {
    bool active = false;
    std::string kind, target, reason, visualHandle;
    zCWorld* world = nullptr;
    zCParser* parserAtStart = nullptr;
    zCVob* npcAtStart = nullptr;
    std::uint64_t worldGeneration = 0;
    std::uint64_t deadline = 0, nextSample = 0;
    int intervalMs = 500, limit = 64;
    std::uint64_t samples = 0, dropped = 0;
    json selectors = json::array(), previous = nullptr, changes = json::array();
};
DiagnosticWatch diagnosticWatch;

void stopDiagnosticWatch(const char* reason) {
    diagnosticWatch.active = false;
    diagnosticWatch.reason = reason;
    diagnosticWatch.world = nullptr;
    diagnosticWatch.parserAtStart = nullptr;
    diagnosticWatch.npcAtStart = nullptr;
}

json npcWatchSignature(oCNpc* npc, zCWorld* world) {
    const json inspected = inspectNpc(npc, world, 0);
    const json ai = inspected.value("ai", json::object());
    const json combat = inspected.value("combat", json::object());
    const json perception = inspected.value("perception", json::object());
    std::string state = ai.value("state", std::string{});
    // GetStateInfo appends a transient reference count, unrelated to AI state.
    const auto ref = state.find(" Ref:");
    if (ref != std::string::npos) state.erase(ref);
    json enemy = combat.value("enemy", json(nullptr));
    if (enemy.is_object()) enemy.erase("position");
    return {{"state_id", ai.value("state_id", -1)}, {"state", state},
        {"routine", ai.value("routine", std::string{})}, {"routine_active", ai.value("routine_active", false)},
        {"action", ai.value("current_action", std::string{})}, {"next_action", ai.value("next_action", std::string{})},
        {"action_phase", ai.value("action_phase", -1)}, {"target_position", ai.value("target_position", json(nullptr))},
        {"enemy", std::move(enemy)}, {"perception_active_raw", perception.value("active_raw", -1)}};
}

// Read a bounded journal signature on the game thread. No script is executed.
json journalWatchSignature() {
    constexpr int maxTopics = 64, maxEntriesPerTopic = 32, maxEntriesTotal = 256;
    auto& manager = oCLogManager::GetLogManager();
    auto* node = &manager.m_lstTopics;
    json topics = json::array();
    bool truncated = false;
    int totalEntries = 0;
    for (int count = 0; node && count < maxTopics; ++count, node = node->next) {
        const auto* topic = node->data;
        if (!topic) continue;
        std::uint64_t hash = 14695981039346656037ull;
        int entries = 0;
        auto* entry = &topic->m_lstEntries;
        for (; entry && entries < maxEntriesPerTopic && totalEntries < maxEntriesTotal;
             entry = entry->next, ++entries, ++totalEntries) {
            if (!entry->data) continue;
            const char* text = entry->data->m_strDescription.ToChar();
            int i = 0;
            for (; text && text[i] && i < 1024; ++i) {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ull;
            }
            if (text && text[i]) truncated = true;
            hash ^= 0xff;
            hash *= 1099511628211ull;
        }
        if (entry) truncated = true;
        topics.push_back({{"title", transcode(topic->m_strDescription.ToChar(), 1250, CP_UTF8)},
            {"section", static_cast<int>(topic->m_enuSection)},
            {"status", static_cast<int>(topic->m_enuStatus)}, {"entry_count_sampled", entries},
            {"entries_fingerprint", std::to_string(hash)}});
    }
    if (node) truncated = true;
    return {{"topics", std::move(topics)}, {"truncated", truncated}};
}

json audioWatchSignature() {
    json value = audioDiagnosticSnapshot(32);
    if (value.contains("sounds"))
        for (auto& sound : value["sounds"]) {
            sound.erase("position"); sound.erase("volume_raw"); sound.erase("radius");
        }
    return value;
}

void pumpDiagnosticWatch() {
    auto& w = diagnosticWatch;
    if (!w.active) return;
    const auto now = GetTickCount64();
    zCWorld* world = currentWorld();
    if (!world || world != w.world || w.worldGeneration != vobHandleRegistry.worldGeneration ||
        !gameMan || !gameMan->IsGameRunning() ||
        (w.kind == "daedalus" && parser != w.parserAtStart)) {
        stopDiagnosticWatch("world_changed"); return;
    }
    if (now >= w.deadline) { stopDiagnosticWatch("duration_limit"); return; }
    if (now < w.nextSample) return;
    RuntimePerfScope timing(RuntimePerfMetric::DiagnosticWatch);
    try {
        json value;
        if (w.kind == "daedalus") value = readMonitorSymbols(w.selectors);
        else if (w.kind == "journal") value = journalWatchSignature();
        else if (w.kind == "audio") value = audioWatchSignature();
        else if (w.kind == "resource") value = resourceDiagnostics({{"names", w.selectors}});
        else if (w.kind == "visual") {
            zCVob* target = resolveTrackedVobHandle(w.visualHandle, world);
            if (!target) {
                if (w.previous.is_object() && !w.previous.value("effect", json(nullptr)).is_null())
                    appendRuntimeEvent("visual.effect_observed_ended", {{"target_vob_id", w.visualHandle},
                        {"last_observation", w.previous["effect"]}, {"reason", "target_no_longer_observed"}});
                stopDiagnosticWatch("target_not_found"); return;
            }
            value = visualMonitorSignature(target, world);
        }
        else {
            zCVob* target = findVobByName(world, w.target);
            if (!target || target != w.npcAtStart || className(target).find("oCNpc") == std::string::npos) {
                stopDiagnosticWatch("target_not_found"); return;
            }
            value = npcWatchSignature(static_cast<oCNpc*>(target), world);
        }
        ++w.samples;
        if (w.previous != value) {
            const json change = {{"before", w.previous}, {"after", value}, {"time_unix_ms", unixTimeMs()},
                {"world_generation", vobHandleRegistry.worldGeneration},
                {"world_name", transcode(world->m_strlevelName.ToChar(), 1250, CP_UTF8)},
                {"observation_method", "bounded_watch_sampling"}};
            if (w.changes.size() < static_cast<std::size_t>(w.limit)) w.changes.push_back(change);
            else ++w.dropped;
            if (w.kind == "visual") {
                if (w.previous["visual_name"] != value["visual_name"]) appendRuntimeEvent("visual.model_changed", change);
                if (w.previous["animations"] != value["animations"]) appendRuntimeEvent("visual.animation_changed", change);
                if (w.previous["effect"] != value["effect"]) {
                    appendRuntimeEvent("visual.effect_changed", change);
                    if (w.previous["effect"].is_null() && !value["effect"].is_null())
                        appendRuntimeEvent("visual.effect_observed_started", change);
                    if (!w.previous["effect"].is_null() && value["effect"].is_null())
                        appendRuntimeEvent("visual.effect_observed_ended", change);
                }
                if (w.previous["center_in_viewport"] != value["center_in_viewport"]) appendRuntimeEvent("visual.camera_projection_changed", change);
            } else if (w.kind == "audio") {
                if (w.previous["music"] != value["music"]) appendRuntimeEvent("audio.music_changed", change);
                std::set<int> beforeHandles, afterHandles;
                for (const auto& sound : w.previous["sounds"]) beforeHandles.insert(sound["handle"].get<int>());
                for (const auto& sound : value["sounds"]) afterHandles.insert(sound["handle"].get<int>());
                for (int handle : afterHandles) if (!beforeHandles.contains(handle))
                    appendRuntimeEvent("audio.sound_observed_started", {{"handle", handle}, {"method", "sampling"}});
                for (int handle : beforeHandles) if (!afterHandles.contains(handle))
                    appendRuntimeEvent("audio.sound_observed_ended", {{"handle", handle}, {"method", "sampling"}});
            } else {
                appendRuntimeEvent(w.kind == "daedalus" ? "script.variable_changed" :
                    w.kind == "journal" ? "world.journal_state_transition" :
                    w.kind == "resource" ? "resource.availability_changed" : "world.npc_state_transition", change);
            }
            w.previous = std::move(value);
        }
        w.nextSample = now + static_cast<std::uint64_t>(w.intervalMs);
    } catch (...) { stopDiagnosticWatch("sampling_error"); }
}

json diagnosticWatchResponse(const json& request) {
    auto& w = diagnosticWatch;
    const std::string action = request.value("action", std::string("status"));
    if (action == "start") {
        if (w.active) fail("operation_busy", "a diagnostic watch is already active");
        zCWorld* world = currentWorld();
        if (!world || !gameMan || !gameMan->IsGameRunning()) fail("world_not_ready", "active game world required");
        DiagnosticWatch next;
        next.kind = request.value("target_type", std::string{});
        next.world = world;
        next.worldGeneration = vobHandleRegistry.worldGeneration;
        next.intervalMs = boundedRequestInt(request, "interval_ms", 500, 250, 5000);
        next.limit = boundedRequestInt(request, "max_changes", 64, 1, 128);
        const int duration = boundedRequestInt(request, "duration_ms", 30000, 1000, 300000);
        if (next.kind == "daedalus") {
            if (!parser) fail("parser_unavailable", "Daedalus parser is unavailable");
            if (!request.contains("symbols") || !request["symbols"].is_array() ||
                request["symbols"].empty() || request["symbols"].size() > 16)
                fail("invalid_request", "symbols must contain 1..16 {symbol,index} selectors");
            std::set<std::pair<std::string, int>> seen;
            for (const auto& item : request["symbols"]) {
                std::string symbol;
                int index = 0;
                if (item.is_string()) symbol = item.get<std::string>();
                else if (item.is_object() && item.contains("symbol") && item["symbol"].is_string()) {
                    symbol = item["symbol"].get<std::string>();
                    index = boundedRequestInt(item, "index", 0, 0, 4095);
                } else fail("invalid_request", "invalid symbol selector");
                if (!validSymbolName(symbol) || !seen.emplace(symbol, index).second)
                    fail("invalid_request", "invalid or duplicate symbol selector");
                next.selectors.push_back({{"symbol", symbol}, {"index", index}});
            }
            next.parserAtStart = parser;
            next.previous = readMonitorSymbols(next.selectors);
        } else if (next.kind == "npc") {
            if (!request.contains("target") || !request["target"].is_string())
                fail("invalid_request", "npc watch requires target");
            next.target = request["target"].get<std::string>();
            if (next.target.empty() || next.target.size() > 128) fail("invalid_request", "invalid target");
            next.npcAtStart = findVobByName(world, next.target);
            if (!next.npcAtStart || className(next.npcAtStart).find("oCNpc") == std::string::npos)
                fail("target_not_found", "NPC target was not found");
            next.previous = npcWatchSignature(static_cast<oCNpc*>(next.npcAtStart), world);
        } else if (next.kind == "visual" || next.kind == "audio" || next.kind == "resource") {
            next.intervalMs = std::max(next.intervalMs, next.kind == "resource" ? 1000 : 250);
            if (duration > 30000) fail("invalid_request", "audiovisual watch duration must be at most 30000 ms");
            next.limit = std::min(next.limit, 64);
            if (next.kind == "visual") {
                zCVob* target = nullptr;
                if (request.contains("target_vob_id")) {
                    if (request.contains("target") || !request["target_vob_id"].is_string())
                        fail("invalid_request", "provide target or target_vob_id");
                    next.visualHandle = request["target_vob_id"].get<std::string>();
                    target = resolveVobHandleFresh(next.visualHandle, world);
                } else {
                    if (!request.contains("target") || !request["target"].is_string()) fail("invalid_request", "visual watch requires target");
                    next.target = request["target"].get<std::string>();
                    if (next.target.empty() || next.target.size() > 128) fail("invalid_request", "invalid target");
                    target = findVobByName(world, next.target);
                }
                if (!target) fail("target_not_found", "visual target was not found");
                if (next.visualHandle.empty()) next.visualHandle = vobHandle(target);
                next.previous = visualMonitorSignature(target, world);
            } else if (next.kind == "audio") next.previous = audioWatchSignature();
            else {
                if (!request.contains("names")) fail("invalid_request", "resource watch requires names");
                next.selectors = request["names"];
                next.previous = resourceDiagnostics({{"names", next.selectors}});
            }
        } else if (next.kind == "journal") {
            if (next.intervalMs < 1000) next.intervalMs = 1000;
            if (next.limit > 16) next.limit = 16;
            next.previous = journalWatchSignature();
        } else fail("invalid_request", "target_type must be daedalus, npc, journal, visual, audio or resource");
        const auto now = GetTickCount64();
        next.active = true; next.deadline = now + duration; next.nextSample = now + next.intervalMs;
        w = std::move(next);
    } else if (action == "stop") stopDiagnosticWatch("client_stop");
    else if (action != "status" && action != "read") fail("invalid_request", "unknown watch action");
    json result = {{"ok", true}, {"active", w.active}, {"target_type", w.kind}, {"reason", w.reason},
        {"sample_count", w.samples}, {"change_count", w.changes.size()}, {"dropped_changes", w.dropped},
        {"observation_method", "bounded_watch_sampling"}};
    if (action == "read" || action == "stop") {
        result["baseline_or_latest"] = w.previous;
        result["changes"] = w.changes;
    }
    return result;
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

struct WaynetPathSearchResult {
    std::vector<zCWaypoint*> waypoints;
    int expanded = 0;
    int expansionLimit = 0;
    bool expansionLimitReached = false;
    std::uint64_t elapsedUs = 0;
};

WaynetPathSearchResult waynetPathBetween(zCWorld* world, const zVEC3& startPosition,
                                         const zVEC3& targetPosition, const zCVob* mover,
                                         int expansionLimit = 5000) {
    WaynetPathSearchResult result;
    const auto searchStart = std::chrono::steady_clock::now();
    if (!world || !world->wayNet) return result;
    zCWayNet* net = world->wayNet;
    zCWaypoint* start = net->GetNearestWaypoint(startPosition);
    zCWaypoint* target = net->GetNearestWaypoint(targetPosition);
    if (!start || !target) return result;

    struct Entry {
        double estimatedTotalCost;
        double pathCost;
        zCWaypoint* waypoint;
        bool operator>(const Entry& rhs) const {
            if (estimatedTotalCost != rhs.estimatedTotalCost)
                return estimatedTotalCost > rhs.estimatedTotalCost;
            return pathCost > rhs.pathCost;
        }
    };
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    std::unordered_map<zCWaypoint*, double> costs;
    std::unordered_map<zCWaypoint*, zCWaypoint*> parents;
    costs.emplace(start, 0.0);
    parents.emplace(start, nullptr);
    const auto heuristic = [target](zCWaypoint* waypoint) {
        // Use a conservative geometric estimate. WayNet edge costs include
        // traversal penalties, while straight-line distance guides the search
        // toward the target without scanning the entire world graph first.
        const double distance = static_cast<double>(distanceBetween(
            waypoint->GetPositionWorld(), target->GetPositionWorld()));
        return std::isfinite(distance) && distance > 0.0 ? distance * 0.5 : 0.0;
    };
    open.push({heuristic(start), 0.0, start});
    const int limit = std::clamp(expansionLimit, 1, 100000);
    result.expansionLimit = limit;
    bool found = false;
    while (!open.empty() && result.expanded < limit) {
        const Entry current = open.top();
        open.pop();
        const auto known = costs.find(current.waypoint);
        if (known == costs.end() || current.pathCost != known->second) continue;
        ++result.expanded;
        if (current.waypoint == target) {
            found = true;
            break;
        }
        for (zCList<zCWay>* item = current.waypoint->wayList.next; item; item = item->next) {
            zCWay* way = item->data;
            if (!way) continue;
            if (mover && !way->CanBeUsed(mover)) continue;
            zCWaypoint* next = way->GetGoalWaypoint(current.waypoint);
            if (!next) continue;
            const double weight = way->cost > 0 ? static_cast<double>(way->cost) :
                static_cast<double>(distanceBetween(current.waypoint->GetPositionWorld(), next->GetPositionWorld()));
            if (!std::isfinite(weight) || weight < 0.0) continue;
            const double candidate = current.pathCost + weight;
            const auto prior = costs.find(next);
            if (prior == costs.end() || candidate < prior->second) {
                costs[next] = candidate;
                parents[next] = current.waypoint;
                open.push({candidate + heuristic(next), candidate, next});
            }
        }
    }
    result.expansionLimitReached = !found && !open.empty() && result.expanded >= limit;
    if (found) {
        for (zCWaypoint* waypoint = target; waypoint; waypoint = parents[waypoint]) {
            result.waypoints.push_back(waypoint);
            if (waypoint == start) break;
        }
        if (result.waypoints.empty() || result.waypoints.back() != start)
            result.waypoints.clear();
        else
            std::reverse(result.waypoints.begin(), result.waypoints.end());
    }
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - searchStart).count();
    result.elapsedUs = elapsed > 0 ? static_cast<std::uint64_t>(elapsed) : 0;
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
    const int startIndex = boundedRequestInt(request, "start_index", 0, 0, 1000000);
    json rows = json::array();
    int scanned = 0, matches = 0, firstOmitted = -1;
    const auto scanStart = std::chrono::steady_clock::now();
    bool timeLimited = false;
    // Loaded script symbols are indexed in the table but are not all linked from firstsym.
    const int total = std::max(0, parser->symtab.GetNumInList());
    if (startIndex > total) fail("invalid_request", "start_index exceeds the symbol table size");
    int index = startIndex;
    for (; index < total && scanned < scanLimit; ) {
        if ((scanned & 63) == 0) {
            checkRequestControl(requestState.id, requestState.deadlineMs);
            if (std::chrono::steady_clock::now() - scanStart >= std::chrono::milliseconds(15)) {
                timeLimited = true;
                break;
            }
        }
        const int symbolIndex = index++;
        ++scanned;
        zCPar_Symbol* symbol = parser->GetSymbol(symbolIndex);
        if (!symbol) continue;
        const zSTRING name = symbol->name;
        const std::string text = transcode(name.ToChar(), 1250, CP_UTF8);
        if (contains.empty() || text.find(contains) != std::string::npos) {
            if (matches >= offset) {
                if (rows.size() < static_cast<size_t>(limit))
                    rows.push_back(daedalusSymbolInfo(symbol, symbolIndex));
                else if (firstOmitted < 0) firstOmitted = symbolIndex;
            }
            ++matches;
        }
    }
    return json{{"ok", true}, {"results", std::move(rows)}, {"matches_found", matches},
        {"symbols_scanned", scanned}, {"scan_limit", scanLimit}, {"offset", offset}, {"limit", limit},
        {"start_index", startIndex}, {"total_symbols", total},
        {"next_index", firstOmitted >= 0 ? json(firstOmitted) : (index < total ? json(index) : json(nullptr))},
        {"scan_truncated", firstOmitted >= 0 || index < total}, {"scan_time_limited", timeLimited}};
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
            if (valueTruncated) text = devbridge::ipc::truncateUtf8(text, 4096);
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
    if (request.contains("include_interaction_position") && !request["include_interaction_position"].is_boolean())
        fail("invalid_request", "include_interaction_position must be a boolean");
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
    if (request.value("include_interaction_position", false)) {
        zVEC3 position;
        const bool found = player && mob->GetFreePosition(player, position) != 0;
        const bool canInteract = player && mob->CanInteractWith(player) != 0;
        result["interaction_position"] = found ? vec(position) : json(nullptr);
        result["can_interact_now"] = canInteract;
    }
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
