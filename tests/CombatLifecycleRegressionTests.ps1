[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$lifecycle = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Lifecycle.ipp') -Raw
$diagnostics = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Diagnostics.ipp') -Raw
$plugin = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Plugin.ipp') -Raw
$combatTactics = Get-Content -LiteralPath (Join-Path $repoRoot 'src\combat\CombatTactics.cpp') -Raw
$combatTacticsHeader = Get-Content -LiteralPath (Join-Path $repoRoot 'src\combat\CombatTactics.hpp') -Raw
$checks = [Collections.Generic.List[string]]::new()

$controllerStart = $lifecycle.IndexOf('void processPendingCombatController()', [StringComparison]::Ordinal)
$controllerEnd = $lifecycle.IndexOf('void sampleLifecycleEvents()', $controllerStart, [StringComparison]::Ordinal)
if ($controllerStart -lt 0 -or $controllerEnd -lt 0) { throw 'Could not isolate processPendingCombatController.' }
$controller = $lifecycle.Substring($controllerStart, $controllerEnd - $controllerStart)
$retargetAt = $controller.IndexOf('adaptiveRetarget(combat, player, now)', [StringComparison]::Ordinal)
$lostAt = $controller.IndexOf('finishCombatController(false, "target_lost")', [StringComparison]::Ordinal)
if ($retargetAt -lt 0 -or $lostAt -lt 0 -or $retargetAt -ge $lostAt) { throw 'Adaptive target recovery must precede target_lost.' }
$checks.Add('adaptive target recovery precedes target_lost')
if ($controller -notmatch 'targetHandleValid\s*&&\s*combat\.adaptive\s*&&\s*!combat\.continueAfterTargetNeutralized' -or
    $controller.IndexOf('currentTarget->IsDead()', [StringComparison]::Ordinal) -gt $retargetAt -or
    $diagnostics -notmatch 'bool continueAfterTargetNeutralized\s*=\s*false' -or
    $lifecycle -notmatch 'controller\.continueAfterTargetNeutralized\s*=\s*!extraTargetIds\.empty\(\)') {
    throw 'Single-target adaptive duels must finish after target neutralization before incidental retargeting; explicit target_vob_ids preserve group continuation.'
}
$checks.Add('duels stop at neutralized focus while explicitly listed groups may retarget')
if ($controller -notmatch 'resolveVobHandle\(combat\.targetVobId, combat\.world\)' -or
    $controller -notmatch '!targetHandleValid && combat\.adaptive && adaptiveRetarget') {
    throw 'Target recovery must use a validated Vob handle.'
}
$checks.Add('target recovery starts from a resolved Vob handle')

$decisionStart = $combatTactics.IndexOf('Decision decide(const TacticalInput& in) {', [StringComparison]::Ordinal)
$decisionEnd = $combatTactics.IndexOf('float targetScore(', $decisionStart, [StringComparison]::Ordinal)
if ($decisionStart -lt 0 -or $decisionEnd -lt 0) { throw 'Could not isolate tactical decision logic.' }
$decision = $combatTactics.Substring($decisionStart, $decisionEnd - $decisionStart)
if ($decision -match 'attackAttempts|lastBlockAttackAttempt|lastEffectiveBlockAtMs' -or
    $combatTacticsHeader -match 'lastEffectiveBlockAtMs|counterWindowMs' -or
    $decision -notmatch 'if\s*\(in\.guardActive\)\s*return\s*\{Action::Wait' -or
    $decision -notmatch 'targetVulnerable\s*&&\s*!in\.guardActive\s*&&\s*opts\.allowCounterattack') {
    throw 'Tactical defense must not depend on player attack counts, and exposed-target counters must not require a successful prior block.'
}
$checks.Add('tactical defense is independent of player attack count; counters use exposure, not prior block success')

$guardStart = $lifecycle.IndexOf('bool submitCombatBlockMessage(', [StringComparison]::Ordinal)
$guardEnd = $lifecycle.IndexOf('oCMsgAttack::TAttackSubType combatGuardMessageSubtype(', $guardStart, [StringComparison]::Ordinal)
if ($guardStart -lt 0 -or $guardEnd -lt 0) { throw 'Could not isolate submitCombatBlockMessage.' }
$guardSubmission = $lifecycle.Substring($guardStart, $guardEnd - $guardStart)
$inputWindowStart = $diagnostics.IndexOf('const bool combatGuardInputWindowActive =', [StringComparison]::Ordinal)
$inputWindowEnd = $diagnostics.IndexOf('const bool injectCombatController =', $inputWindowStart, [StringComparison]::Ordinal)
if ($inputWindowStart -lt 0 -or $inputWindowEnd -lt 0) { throw 'Could not isolate combatGuardInputWindowActive.' }
$guardInputWindow = $diagnostics.Substring($inputWindowStart, $inputWindowEnd - $inputWindowStart)
if ($guardSubmission -notmatch 'holdCombatGuardInput\(combat\)' -or
    $guardSubmission -match 'if\s*\(messageSubtype\s*==\s*oCMsgAttack::EV_PARADE\)' -or
    $guardInputWindow -match 'blockAttemptMessageSource\s*!=\s*"oCMsgAttack::EV_DEFEND"') {
    throw 'Adaptive defense overlays must retain the ordinary GAME_PARADE input for their guard window.'
}
$checks.Add('EV_DEFEND guard overlay retains held GAME_PARADE input')

$actionStart = $lifecycle.IndexOf('json combatActionResponse(', [StringComparison]::Ordinal)
$actionEnd = $lifecycle.IndexOf('void processPendingCombatAction()', $actionStart, [StringComparison]::Ordinal)
if ($actionStart -lt 0 -or $actionEnd -lt 0) { throw 'Could not isolate combatActionResponse.' }
$combatAction = $lifecycle.Substring($actionStart, $actionEnd - $actionStart)
$manualBlockStart = $combatAction.IndexOf('} else if (command == "combat_block") {', [StringComparison]::Ordinal)
$manualBlockEnd = $combatAction.IndexOf('} else if (command == "combat_dodge") {', $manualBlockStart, [StringComparison]::Ordinal)
if ($manualBlockStart -lt 0 -or $manualBlockEnd -lt 0) { throw 'Could not isolate the manual combat_block path.' }
$manualBlock = $combatAction.Substring($manualBlockStart, $manualBlockEnd - $manualBlockStart)
if ($manualBlock -notmatch 'EV_PARADE' -or $manualBlock -notmatch 'key\s*=\s*GAME_PARADE' -or
    $manualBlock -match '\breturn\s*\{') {
    throw 'Manual combat_block must queue EV_PARADE and continue into the guarded input action.'
}
if ($combatAction -notmatch 'command\s*==\s*"combat_block"\s*\?\s*4\s*:\s*1' -or
    $combatAction -notmatch 'response\["input_frames"\]\s*=\s*action\.inputFramesRemaining') {
    throw 'Manual combat_block must expose and process its four-frame GAME_PARADE window.'
}
if ($combatAction -notmatch 'command\s*!=\s*"combat_dodge"\s*&&\s*command\s*!=\s*"combat_block"' -or
    $combatAction -notmatch 'waitForIncomingAttack\s*\?\s*0\s*:\s*command\s*==\s*"combat_block"') {
    throw 'Manual combat_block must support attack-window waiting without changing its immediate default.'
}
if ($lifecycle -notmatch 'action\.command\s*==\s*"combat_block"\s*\?\s*kWaitForAttackBlockMaxAiFrames' -or
    $diagnostics -notmatch 'kWaitForAttackBlockMaxAiFrames\s*=\s*480' -or
    $diagnostics -notmatch 'pendingCombatAction\.inputFramesRemaining\s*>\s*0' -or
    $diagnostics -notmatch 'animationController->CanParade\(blockTarget\)' -or
    $lifecycle -notmatch 'player_can_parade_frames') {
    throw 'Wait-for-attack blocking must use its bounded guard input window.'
}
$manualWaitBlockStart = $diagnostics.IndexOf('bool submitCombatActionParadeIfOpen(', [StringComparison]::Ordinal)
$manualWaitBlockEnd = $diagnostics.IndexOf('void restoreCombatGuardInput(', $manualWaitBlockStart, [StringComparison]::Ordinal)
if ($manualWaitBlockStart -lt 0 -or $manualWaitBlockEnd -lt 0) { throw 'Could not isolate wait-for-attack block input handling.' }
$manualWaitBlock = $diagnostics.Substring($manualWaitBlockStart, $manualWaitBlockEnd - $manualWaitBlockStart)
$defendStart = $diagnostics.IndexOf('bool submitCombatActionDefendOnce(', [StringComparison]::Ordinal)
$defendEnd = $diagnostics.IndexOf('void restoreCombatGuardInput(', $defendStart, [StringComparison]::Ordinal)
if ($defendStart -lt 0 -or $defendEnd -lt 0) { throw 'Could not isolate wait-for-attack defend submission.' }
$manualDefend = $diagnostics.Substring($defendStart, $defendEnd - $defendStart)
if ($manualDefend -notmatch 'blockDefendMessageSubmitted' -or
    $manualDefend -notmatch 'holdCombatActionBlockInput\(action\)' -or
    $manualDefend -notmatch 'EV_DEFEND' -or
    $manualDefend -notmatch 'target->enemy\s*!=\s*player' -or
    $manualDefend -notmatch 'isIncomingAttackFightMove\(target->GetCurrentFightMove\(\)\)' -or
    $manualDefend -match 'requestAccepted' -or
    $manualWaitBlock -notmatch 'CanParade\(target\)' -or
    $manualWaitBlock -notmatch 'canParade\s*<=\s*0\s*\|\|\s*!eventManager' -or
    $manualWaitBlock -notmatch 'oCMsgAttack::EV_PARADE' -or
    $manualWaitBlock -notmatch 'combat\.block_parade_message_submitted' -or
    $manualWaitBlock -notmatch 'live_can_parade_window' -or
    $manualWaitBlock -notmatch 'player_defending_before_input') {
    throw 'Wait-mode defense must submit EV_DEFEND only for a live target attack cycle, then submit EV_PARADE only inside a live CanParade window.'
}
if ($diagnostics -notmatch 'retainCombatActionBlockInput' -or
    $diagnostics -notmatch 'holdCombatActionBlockInput\(pendingCombatAction\)' -or
    $lifecycle -notmatch 'releaseCombatActionBlockInput\(pendingCombatAction\)' -or
    $lifecycle -notmatch 'void processPendingCombatAction\(\)[\s\S]{0,2600}releaseCombatActionBlockInput\(pendingCombatAction\)') {
    throw 'Wait-for-attack blocking must hold GAME_PARADE across AI frames and restore the prior input state on completion or failure.'
}
if ($lifecycle -notmatch 'action\.command\s*==\s*"combat_block"[\s\S]{0,100}\["defense_state_observed"\]') {
    throw 'Manual combat_block completion must report whether the player entered a defending state.'
}
$checks.Add('manual combat_block submits EV_PARADE and queues observable GAME_PARADE input')
$checks.Add('manual wait-mode block starts EV_DEFEND per live attack cycle and waits for a live CanParade window before EV_PARADE')
$checks.Add('wait-mode block holds GAME_PARADE across frames and restores it on exit')
$targetObserverStart = $lifecycle.IndexOf('void observeCombatTargetAiFrame(oCAIHuman* self, zCVob* vob, const char* framePhase) {', [StringComparison]::Ordinal)
$targetObserverEnd = $lifecycle.IndexOf('bool isPlayerCombatActionInProgress(int fightMove) {', $targetObserverStart, [StringComparison]::Ordinal)
if ($targetObserverStart -lt 0 -or $targetObserverEnd -lt 0) { throw 'Could not isolate target AI observer.' }
$targetObserver = $lifecycle.Substring($targetObserverStart, $targetObserverEnd - $targetObserverStart)
if ($targetObserver -notmatch 'waitingCombatTargetFrame' -or
    $targetObserver -notmatch 'std::strcmp\(framePhase, "before_engine_ai"\)' -or
    $targetObserver -notmatch 'recordPendingBlockAnimationPhase\(pendingCombatAction, actionPlayer, actionTarget, framePhase\)' -or
    $targetObserver -notmatch 'blockDefendPendingForAttackCycle\s*=\s*true' -or
    $targetObserver -notmatch 'blockGuardInputActive\s*=\s*true' -or
    $targetObserver -match 'submitCombatActionDefendOnce|submitCombatActionParadeIfOpen') {
    throw 'The target AI hook must only arm the wait-mode guard; it must not dispatch player messages re-entrantly.'
}
$checks.Add('target AI hook arms defense without re-entrant player event dispatch')
$playerAiForBlockStart = $diagnostics.IndexOf('void __fastcall BridgePlayerHumanDoAI(oCAIHuman* self, void* edx, zCVob* vob, int& result) {', [StringComparison]::Ordinal)
$playerAiForBlockEnd = $diagnostics.IndexOf('void __fastcall BridgeNpcOnDamage(', $playerAiForBlockStart, [StringComparison]::Ordinal)
if ($playerAiForBlockStart -lt 0 -or $playerAiForBlockEnd -lt 0) { throw 'Could not isolate player AI dispatch for defense.' }
$playerAiForBlock = $diagnostics.Substring($playerAiForBlockStart, $playerAiForBlockEnd - $playerAiForBlockStart)
if ($playerAiForBlock -notmatch 'submitCombatActionDefendOnce\(pendingCombatAction, player, guardTarget, "before_player_engine_ai"\)' -or
    $playerAiForBlock -notmatch 'submitCombatActionParadeIfOpen\(pendingCombatAction, player, guardTarget, "before_player_engine_ai"\)' -or
    $manualDefend -notmatch 'before_player_engine_ai') {
    throw "EV_DEFEND/EV_PARADE must be dispatched in the player's own pre-AI hook after live target validation."
}
$checks.Add('wait-mode defense messages are dispatched from the player pre-AI hook after validation')
if ($manualWaitBlock -notmatch 'blockParadeSubmittedForAttackCycle' -or
    $manualDefend -notmatch 'blockDefendSubmittedForAttackCycle' -or
    $manualDefend -notmatch 'blockDefendPendingForAttackCycle' -or
    $targetObserver -notmatch 'blockNextAttackCyclePending' -or
    $targetObserver -notmatch 'blockDefendSubmittedForAttackCycle\s*=\s*false' -or
    $targetObserver -notmatch 'blockParadeSubmittedForAttackCycle\s*=\s*false' -or
    $targetObserver -notmatch 'combat\.block_attack_cycle') {
    throw 'Wait-mode blocking must re-arm defense only after the target leaves and starts a distinct attack cycle.'
}
$checks.Add('wait-mode block re-arms one defend/parade attempt after a distinct enemy attack cycle')
$damageObserverStart = $lifecycle.IndexOf('void recordResolvedNpcDamage(', [StringComparison]::Ordinal)
$damageObserverEnd = $lifecycle.IndexOf('void recordPendingCombatActionCompletion()', $damageObserverStart, [StringComparison]::Ordinal)
if ($damageObserverStart -lt 0 -or $damageObserverEnd -lt 0) { throw 'Could not isolate resolved damage recording.' }
$damageObserver = $lifecycle.Substring($damageObserverStart, $damageObserverEnd - $damageObserverStart)
if ($lifecycle -notmatch 'combat\.block_animation_phase' -or
    $lifecycle -notmatch 'now\s*-\s*action\.lastTargetAnimationSampleAtMs\s*<\s*120') {
    throw 'Defense timing analysis must sample bounded target animation phases.'
}
$checks.Add('defense timing samples target animation phases at a bounded interval')
if ($damageObserver -notmatch 'actual_hp_loss' -or
    $damageObserver -notmatch 'engine_damage_total' -or
    $damageObserver -notmatch 'engine_damage_effective' -or
    $damageObserver -match 'humanCombatAnimations\(' -or
    $damageObserver -match 'GetProtectionByMode\(' -or
    $damageObserver -match 'aryDamageEffective\[') {
    throw 'Resolved damage recording must retain measured HP loss while avoiding animation, protection, and per-type engine queries inside the damage hook.'
}
$checks.Add('resolved damage retains confirmed HP loss and engine totals without expensive extra hook queries')
$playerAiStart = $diagnostics.IndexOf('void __fastcall BridgePlayerHumanDoAI(oCAIHuman* self, void* edx, zCVob* vob, int& result) {', [StringComparison]::Ordinal)
$playerAiEnd = $diagnostics.IndexOf('void __fastcall BridgeNpcOnDamage(', $playerAiStart, [StringComparison]::Ordinal)
if ($playerAiStart -lt 0 -or $playerAiEnd -lt 0) { throw 'Could not isolate player AI validation.' }
$playerAi = $diagnostics.Substring($playerAiStart, $playerAiEnd - $playerAiStart)
if ($playerAi -notmatch 'targetEngagedPlayer' -or
    $playerAi -notmatch 'pendingCombatAction\.command\s*==\s*"combat_block"\s*\|\|\s*targetDistance\s*<=\s*maximumDistance' -or
    $manualWaitBlock -notmatch 'action\.blockParadeMessageSubmitted') {
    throw 'The player-AI fallback must preserve active enemy-link validation and not cancel an already-submitted pre-AI parade.'
}
$checks.Add('player-AI fallback accepts the active target link and preserves pre-AI parade submission')

$waitActionStart = $lifecycle.IndexOf('void processPendingCombatAction()', [StringComparison]::Ordinal)
$waitActionEnd = $lifecycle.IndexOf('bool isIncomingAttackFightMove(int fightMove) {', $waitActionStart, [StringComparison]::Ordinal)
if ($waitActionStart -lt 0 -or $waitActionEnd -lt 0) { throw 'Could not isolate pending combat-action validation.' }
$waitAction = $lifecycle.Substring($waitActionStart, $waitActionEnd - $waitActionStart)
if ($waitAction -notmatch 'target->enemy\s*==\s*player' -or
    $waitAction -notmatch 'targetEngagedPlayer\s*&&\s*incomingAttackMove' -or
    $waitAction -match 'targetHostile\s*&&\s*incomingAttackMove' -or
    $waitAction -notmatch 'action\.command\s*==\s*"combat_block"\s*\|\|\s*distance\s*<=\s*maximumDistance' -or
    $waitAction -notmatch 'action\.targetHostileAtInput\s*=\s*targetHostile') {
    throw 'Wait-mode defense must recognize a live attack from the selected NPC when IsHostile is false and must not reject a block using the generic fight-range estimate; dodge retains its existing range limit.'
}
$checks.Add('wait-mode block accepts an active target-to-player attack link beyond the generic range estimate; dodge range is unchanged')
if ($waitAction -notmatch 'playerUnavailable\s*=\s*currentWorld\(\)\s*!=\s*pendingCombatAction\.world' -or
    $waitAction -notmatch 'if\s*\(playerUnavailable\)\s*\{[\s\S]{0,500}finishUnconfirmed\("player_unavailable"') {
    throw 'A wait-mode action with held input must release it immediately if the player dies, becomes unconscious, or leaves the test world.'
}
$checks.Add('wait-mode combat input is released immediately when the player becomes unavailable')
if ($waitAction -notmatch 'player_can_parade_frames' -or
    $waitAction -notmatch 'action\.playerCanParadeFrames') {
    throw 'Unconfirmed wait-mode blocks must expose the existing live CanParade frame count.'
}
$checks.Add('unconfirmed wait-mode blocks expose the observed live CanParade frame count')
if ($lifecycle -match 'submitCombatActionDefendOnce\([^;]*request_accepted' -or
    $lifecycle -notmatch 'input_released"\s*,\s*!pendingCombatAction\.blockInputStateSaved') {
    throw 'Wait-mode blocking must not start a guard before an enemy attack cycle and must report held input accurately.'
}
$checks.Add('wait-mode block waits for an enemy attack cycle before starting the guard')

$retargetStart = $lifecycle.IndexOf('bool adaptiveRetarget(', [StringComparison]::Ordinal)
$retargetEnd = $lifecycle.IndexOf('void submitAdaptiveAttack(', $retargetStart, [StringComparison]::Ordinal)
if ($retargetStart -lt 0 -or $retargetEnd -lt 0) { throw 'Could not isolate adaptiveRetarget.' }
$retarget = $lifecycle.Substring($retargetStart, $retargetEnd - $retargetStart)
if ($retarget -match 'if\s*\(combat\.blockAttemptPending\s*\|\|' -or
    $retarget -notmatch 'shouldKeepAdaptiveGuard\(\s*combat\.blockAttemptPending\s*,\s*focusNeedsImmediateRetarget\s*\)' -or
    $retarget -notmatch 'cancelQueuedCombatMessage\(combat,\s*player,\s*"guard_target_unavailable"\)' -or
    $retarget -notmatch 'restoreCombatGuardInput\(combat\)' -or
    $retarget -notmatch 'combat\.blockAttemptPending\s*=\s*false' -or
    $retarget -notmatch 'isAdaptiveThreatToPlayer\(candidate\.hostileToPlayer,\s*candidate\.targetsPlayer\)') {
    throw 'Retargeting must preserve a valid guard, clear stale guards safely, and accept a candidate whose enemy link targets the player.'
}
$checks.Add('retargeting preserves a live guard, releases a stale guard before target recovery, and accepts a direct enemy link')

if ($retarget.IndexOf('cancelQueuedCombatMessage(combat, player, "guard_target_unavailable")', [StringComparison]::Ordinal) -gt
        $retarget.IndexOf('if (combat.extraTargetVobIds.empty()) return false;', [StringComparison]::Ordinal) -or
    $retarget.IndexOf('cancelQueuedCombatMessage(combat, player, "guard_target_unavailable")', [StringComparison]::Ordinal) -gt
        $retarget.IndexOf('restoreCombatGuardInput(combat)', [StringComparison]::Ordinal) -or
    $retarget.IndexOf('restoreCombatGuardInput(combat)', [StringComparison]::Ordinal) -gt
        $retarget.IndexOf('combat.blockAttemptPending = false', [StringComparison]::Ordinal) -or
    $lifecycle -notmatch 'bool isAdaptiveThreatToPlayer\(oCNpc\* npc, oCNpc\* player\)\s*\{\s*return npc && player && devbridge::combat::isAdaptiveThreatToPlayer\(' -or
    $lifecycle -notmatch 'npc->IsDead\(\) \|\| npc->IsUnconscious\(\) \|\| !isAdaptiveThreatToPlayer\(npc, player\)' -or
    $retarget -notmatch 'devbridge::combat::isAdaptiveThreatToPlayer\(candidate\.hostileToPlayer, candidate\.targetsPlayer\)') {
    throw 'Stale guard cleanup must run even with an empty replacement pool, and threat criteria must agree.'
}
$checks.Add('stale guard releases before empty-pool return; threat registration and pruning share hostile-or-targets-player criteria')

$guardObserverStart = $lifecycle.IndexOf('void observeCombatTargetAiFrame(', [StringComparison]::Ordinal)
$guardObserverEnd = $lifecycle.IndexOf('bool isPlayerCombatActionInProgress(', $guardObserverStart, [StringComparison]::Ordinal)
if ($guardObserverStart -lt 0 -or $guardObserverEnd -lt 0) { throw 'Could not isolate observeCombatTargetAiFrame.' }
$guardObserver = $lifecycle.Substring($guardObserverStart, $guardObserverEnd - $guardObserverStart)
$canParadeAt = $guardObserver.IndexOf('const bool liveCanParade = animationController && animationController->CanParade(target) != 0', [StringComparison]::Ordinal)
$renewThrottleAt = $guardObserver.IndexOf('if (now < combat.nextBlockMessageAtMs && !liveCanParade) return;', [StringComparison]::Ordinal)
$promotionAt = $guardObserver.IndexOf('shouldPromoteAdaptiveDefendToParade(', [StringComparison]::Ordinal)
$overlayCancelAt = $guardObserver.IndexOf('cancelQueuedCombatMessage(combat, player, "native_parade_window_open")', [StringComparison]::Ordinal)
$nativeParadeAt = $guardObserver.IndexOf('oCMsgAttack::EV_PARADE,', $overlayCancelAt, [StringComparison]::Ordinal)
if ($canParadeAt -lt 0 -or $renewThrottleAt -le $canParadeAt -or $promotionAt -lt 0 -or
    $overlayCancelAt -le $promotionAt -or $nativeParadeAt -le $overlayCancelAt -or
    $guardObserver -notmatch 'combat\.blockQueuedMessageSubtype == oCMsgAttack::EV_DEFEND' -or
    $lifecycle -match 'blockAttemptMessageSource == "oCMsgAttack::EV_DEFEND"\s*&&') {
    throw 'A live CanParade window must bypass the renew throttle and replace a queued EV_DEFEND with one native EV_PARADE; any unconfirmed active guard may arm the dodge fallback on damage.'
}
$checks.Add('live CanParade window promotes queued adaptive EV_DEFEND to native EV_PARADE before the target AI frame')

if ($guardObserver -notmatch 'const bool adaptiveThreatToPlayer\s*=\s*playerMatches\s*&&\s*isAdaptiveThreatToPlayer\(target,\s*player\)' -or
    $guardObserver -notmatch 'combat\.adaptive\s*\?\s*adaptiveThreatToPlayer\s*:\s*\(enemyIsPlayer\s*&&\s*hostileToPlayer\)' -or
    $guardObserver -notmatch 'targetCanTriggerGuard\s*=\s*combat\.adaptive\s*\?\s*adaptiveThreatToPlayer' -or
    $guardObserver -notmatch 'attack_during_weapon_draw' -or
    $guardObserver -notmatch 'adaptiveThreatToPlayer\s*&&\s*incomingAttackMove\s*&&\s*!weaponReady' -or
    $lifecycle -notmatch 'target->IsDead\(\)\s*\|\|\s*target->IsUnconscious\(\)\s*\|\|\s*!isAdaptiveThreatToPlayer\(target,\s*player\)') {
    throw 'Adaptive guard and counter eligibility must accept either hostile status or a direct enemy link, while legacy retains its established predicate.'
}
$checks.Add('adaptive guard and counter use shared hostile-or-enemy-link eligibility; legacy guard criteria remain unchanged')

if ($guardObserver -notmatch 'shouldDodgeOutsideGuardRange\(\s*combat\.adaptive,\s*incomingAttackMove,\s*canParade,\s*inGuardRange,\s*combat\.tacticalOptions\.allowDodge\s*\)' -or
    $guardObserver -notmatch 'profile\.preferDodge\s*\|\|\s*dodgeOutsideGuardRange' -or
    $guardObserver -notmatch 'attack_outside_guard_range') {
    throw 'Adaptive combat must dodge an incoming strike outside its observed guard range when CanParade is closed, while preserving the in-range defend/parade path.'
}
$checks.Add('adaptive avoids a passive out-of-range guard when CanParade is closed')

$dodgeStart = $lifecycle.IndexOf('void startAdaptiveDodge(', [StringComparison]::Ordinal)
$dodgeEnd = $lifecycle.IndexOf("`n}", $dodgeStart, [StringComparison]::Ordinal)
if ($dodgeStart -lt 0 -or $dodgeEnd -lt 0) { throw 'Could not isolate startAdaptiveDodge.' }
$dodgeBody = $lifecycle.Substring($dodgeStart, $dodgeEnd - $dodgeStart)
if ($dodgeBody -notmatch 'inputFramesRemaining\s*=\s*kAdaptiveDodgeAiFrames' -or
    $dodgeBody -notmatch 'nextActionAtMs\s*=\s*now\s*\+\s*kAdaptivePostDodgeActionDelayMs' -or
    $lifecycle -notmatch 'constexpr\s+std::uint64_t\s+kAdaptivePostDodgeActionDelayMs\s*=\s*150') {
    throw 'A completed 12-frame dodge must return control to the tactical loop after the short post-input delay.'
}
$checks.Add('dodge re-enters tactical evaluation without a redundant 900 ms lockout')

$paradeRecorderStart = $lifecycle.IndexOf('void recordCombatParadeEffect(', [StringComparison]::Ordinal)
$paradeRecorderEnd = $lifecycle.IndexOf('void recordResolvedNpcDamage(', $paradeRecorderStart, [StringComparison]::Ordinal)
if ($paradeRecorderStart -lt 0 -or $paradeRecorderEnd -lt 0) { throw 'Could not isolate recordCombatParadeEffect.' }
$paradeRecorder = $lifecycle.Substring($paradeRecorderStart, $paradeRecorderEnd - $paradeRecorderStart)
if ($paradeRecorder -notmatch 'isPlayerParadeEffectAttributableToDefense\(' -or
    $paradeRecorder -notmatch 'if\s*\(targetMatchesController\s*&&\s*playerParadeEffectAttributedToDefense\)' -or
    $paradeRecorder -notmatch 'player_defensive_attribution_confirmed' -or
    $paradeRecorder -notmatch 'attacker_in_parade_move') {
    throw 'Parade callbacks may count toward player defense only when player defense state is observed and the tracked target is not parading.'
}
$checks.Add('parade callback is not credited as player defense when the target is parrying the player')

$pruneStart = $lifecycle.IndexOf('void pruneAdaptiveThreatPool(', [StringComparison]::Ordinal)
$pruneEnd = $lifecycle.IndexOf('float adaptiveThreatPriority(', $pruneStart, [StringComparison]::Ordinal)
$prune = $lifecycle.Substring($pruneStart, $pruneEnd - $pruneStart)
if ($prune -notmatch 'resolveVobHandle\(id, combat\.world\)' -or
    $prune -notmatch 'npc->IsDead\(\).*npc->IsUnconscious\(\)' -or
    $prune -notmatch 'extraTargetVobIds\.swap\(live\)') {
    throw 'Threat pruning must resolve handles and remove stale/dead entries from the active pool.'
}
$checks.Add('threat pruning validates handles and removes dead entries')
if ($lifecycle -notmatch 'trackedCombatTargetVobIds\.insert\(extraTargetIds\.begin\(\), extraTargetIds\.end\(\)\)' -or
    $controller -notmatch 'trackedCombatTargetVobIds\.begin\(\)' -or
    $controller -notmatch 'trackedTargets\.count\(record\.victimVobId\)') {
    throw 'Historical hit IDs must survive pruning of the bounded live threat pool.'
}
$checks.Add('hit history is independent of the bounded live threat pool')

$routeStart = $lifecycle.IndexOf('void planAdaptiveApproachRoute(', [StringComparison]::Ordinal)
$routeEnd = $lifecycle.IndexOf('json combatEngageResponse(', $routeStart, [StringComparison]::Ordinal)
if ($routeStart -lt 0 -or $routeEnd -lt 0) { throw 'Could not isolate adaptive route planner.' }
$route = $lifecycle.Substring($routeStart, $routeEnd - $routeStart)
$swapAt = $route.IndexOf('combat.approachRouteWaypoints.swap(replacementWaypoints)', [StringComparison]::Ordinal)
$validAt = $route.IndexOf('if (replacementUsable)', [StringComparison]::Ordinal)
if ($validAt -lt 0 -or $swapAt -le $validAt -or $route -notmatch 'oldRouteMatchesTarget') {
    throw 'Route replacement must be validated before swap and only preserve the same target route.'
}
$checks.Add('WayNet route is swapped only after validation; stale-target route is rejected')

if ($diagnostics -notmatch 'kLiveVobSnapshotMaxAgeMs\s*=\s*50' -or
    $diagnostics -notmatch 'snapshot\.generation\s*==\s*vobHandleRegistry\.worldGeneration' -or
    $diagnostics -notmatch 'BridgeWorldRemoveVob' -or
    $diagnostics -notmatch 'invalidateLiveVobSnapshot\(\)' -or
    $plugin -notmatch 'VobHandleResolve' -or $plugin -notmatch 'VobHandleWorldScan') {
    throw 'VOB resolution snapshot must be short-lived, world/time scoped, and separately measured.'
}
$checks.Add('VOB handle snapshot is bounded and world/time scoped with resolver and scan metrics')

$observerStart = $lifecycle.IndexOf('void observeCombatTargetAiFrame(oCAIHuman* self, zCVob* vob, const char* framePhase) {', [StringComparison]::Ordinal)
$timingAt = $lifecycle.IndexOf('RuntimePerfScope timing(RuntimePerfMetric::TargetAiObserver', $observerStart, [StringComparison]::Ordinal)
$registerAt = $lifecycle.IndexOf('registerAdaptiveThreatTarget(', $observerStart, [StringComparison]::Ordinal)
if ($observerStart -lt 0 -or $timingAt -lt 0 -or $registerAt -lt 0 -or $timingAt -gt $registerAt) {
    throw 'Target AI timing must include threat registration and pruning.'
}
$checks.Add('Target AI performance timing includes threat registration')

foreach ($functionName in @('void processPendingNpcInteraction()', 'void processPendingVobInteraction()')) {
    $start = $lifecycle.IndexOf($functionName, [StringComparison]::Ordinal)
    $end = $lifecycle.IndexOf("`n}", $start, [StringComparison]::Ordinal)
    if ($start -lt 0 -or $end -lt 0) { throw "Could not isolate $functionName." }
    $body = $lifecycle.Substring($start, $end - $start)
    $targetComparison = if ($functionName -like '*NpcInteraction*') {
        'resolved\s*!=\s*pendingNpcInteraction\.target'
    } else {
        'resolved\s*!=\s*static_cast<zCVob\*>\(pendingVobInteraction\.target\)'
    }
    if ($body -notmatch 'resolveVobHandleFresh\(' -or $body -notmatch $targetComparison)
        { throw "$functionName must refresh and compare its stored target handle before dereference." }
}
$checks.Add('Pending NPC and MOB interactions refresh target handles before dereference')

# The rules themselves are tested in tests/ipc/PublicationTests.cpp. Here: the plugin uses them,
# and the game thread neither reads a new request nor deletes files before the state is idle.
$dispatch = $plugin.Substring($plugin.IndexOf('void processRequest()', [StringComparison]::Ordinal))
$dispatch = $dispatch.Substring(0, $dispatch.IndexOf('void pumpBridgeRuntime()', [StringComparison]::Ordinal))
if ($dispatch -notmatch '(?s)^void processRequest\(\) \{\s*if \(!publication\.idle\(\)\) \{\s*processPendingBridgeResponseWrite\(\);\s*return;' -or
    $dispatch -match 'std::filesystem::remove' -or $plugin -notmatch 'publication\.responseReady\(id\)' -or
    $plugin -notmatch 'json::error_handler_t::replace') {
    throw 'An answered request must block new reads until its file is gone, without file work in the game thread.'
}
$checks.Add('IPC response publication prevents replay when request-file removal is delayed')

$pumpStart = $plugin.IndexOf('void pumpBridgeRuntime()', [StringComparison]::Ordinal)
$pumpEnd = $plugin.IndexOf('void __fastcall BridgeRenderBlit(', $pumpStart, [StringComparison]::Ordinal)
$pump = $plugin.Substring($pumpStart, $pumpEnd - $pumpStart)
if ($pump -notmatch 'const auto runStage' -or $pump -notmatch 'runStage\("request_processing_error"' -or
    $pump -match 'try\s*\{\s*observeWorldChange\(\)') {
    throw 'Runtime pump processors must be independently guarded so one failure cannot starve IPC/cancel handling.'
}
$checks.Add('Runtime pump isolates stage failures and keeps request processing reachable')

if ($lifecycle -notmatch 'upper_bound\(combatDamageIndex\.begin\(\),\s*combatDamageIndex\.end\(' -or
    $lifecycle -notmatch 'combatDamageIndex\.push_back' -or
    $lifecycle -notmatch 'combatDamageIndex\.size\(\)\s*>\s*128') {
    throw 'Combat controller should convert only new indexed damage records instead of copying JSON history each frame.'
}
$checks.Add('Combat controller converts damage records incrementally from the bounded typed index')

$finishStart = $lifecycle.IndexOf('void finishCombatController(', [StringComparison]::Ordinal)
$finishSnapshot = $lifecycle.IndexOf('const PendingCombatController finished =', $finishStart, [StringComparison]::Ordinal)
if ($finishStart -lt 0 -or $finishSnapshot -lt 0) { throw 'Could not isolate final combat accounting.' }
$finishAccounting = $lifecycle.Substring($finishStart, $finishSnapshot - $finishStart)
if ($finishAccounting -notmatch 'upper_bound\(combatDamageIndex\.begin\(\),\s*combatDamageIndex\.end\(' -or
    $finishAccounting -notmatch 'lastDamageEventId' -or $finishAccounting -notmatch 'actualHpLoss\s*<=\s*0' -or
    $finishAccounting -notmatch '\+\+combat\.targetHits') {
    throw 'Final combat accounting must include unprocessed, attributed hits before taking the result snapshot.'
}
$checks.Add('Final combat accounting includes unprocessed hits before the result snapshot')

if ($diagnostics -notmatch 'npcWeaponModeIsMelee\(int mode\)' -or
    $diagnostics -notmatch 'mode\s*==\s*NPC_WEAPON_2HS' -or
    $controller -notmatch 'npcWeaponModeIsMelee\(playerWeaponMode\)') {
    throw 'Melee readiness must use NPC weapon modes, including two-handed weapons.'
}
$checks.Add('Melee readiness uses NPC weapon modes, including two-handed weapons')

$eventModeStart = $lifecycle.IndexOf('std::string runtimeEventCaptureMode(const std::string& type) {', [StringComparison]::Ordinal)
$eventModeEnd = $lifecycle.IndexOf("`n}", $eventModeStart, [StringComparison]::Ordinal)
$eventAppendStart = $lifecycle.IndexOf('void appendRuntimeEvent(const std::string& type, json details = json::object()) {', [StringComparison]::Ordinal)
$eventAppendEnd = $lifecycle.IndexOf("`n}", $eventAppendStart, [StringComparison]::Ordinal)
if ($eventModeStart -lt 0 -or $eventModeEnd -lt 0 -or $eventAppendStart -lt 0 -or $eventAppendEnd -lt 0) {
    throw 'Could not isolate runtime event priority and buffer logic.'
}
$eventMode = $lifecycle.Substring($eventModeStart, $eventModeEnd - $eventModeStart)
$eventAppend = $lifecycle.Substring($eventAppendStart, $eventAppendEnd - $eventAppendStart)
if ($eventMode -notmatch 'combat\.damage_resolved' -or $eventMode -notmatch 'combat\.parry_effect' -or
    $eventAppend -notmatch 'std::find_if\(runtimeEvents\.begin\(\),\s*runtimeEvents\.end\(\),\s*isLowPriority\)' -or
    $eventAppend -notmatch 'incomingImportant' -or $eventAppend -notmatch 'runtimeEventsDropped') {
    throw 'Important combat observations must be prioritized over replaceable low-priority events in a full buffer.'
}
$checks.Add('Full event buffer prioritizes resolved damage/parry observations over low-priority traffic')

$rangedAim = $diagnostics.IndexOf('if (pendingCombatAction.active && pendingCombatAction.rangedAimPending', [StringComparison]::Ordinal)
if ($rangedAim -lt 0 -or
    $diagnostics -notmatch 'rangedAimUntilMs\s*=\s*now\s*\+\s*600' -or
    $diagnostics -notmatch 'secondaryInputKey\s*=\s*GAME_UP;\s*pendingCombatAction.inputFramesRemaining\s*=\s*3' -or
    $diagnostics -notmatch 'self\s*==\s*player->human_ai' -or
    $diagnostics -notmatch 'target->IsDead\(\)\s*\|\|\s*target->IsUnconscious\(\)' -or
    $lifecycle -notmatch 'NPC_WEAPON_BOW\s*\|\|\s*player->GetWeaponMode\(\)\s*==\s*NPC_WEAPON_CBOW' -or
    $lifecycle -notmatch 'action\.rangedAimPending\s*=\s*true') {
    throw 'Ranged attacks must aim on the player AI, release on invalid targets, and then supply the shot input.'
}
$checks.Add('Ranged attacks hold aim before the shot and stop on invalid targets')

foreach ($hook in @('BridgePlayerHumanDoAI','BridgeNpcOnDamage','BridgeStartParadeEffects')) {
    if ($diagnostics -notmatch "(?s)void __fastcall $hook\([^)]*\)\s*\{\s*const auto engine = [^\n]+\n\s*devbridge::gameplay::runGuardedHook\(") {
        throw "$hook must run its observations under the engine hook guard."
    }
}
if ($lifecycle -match '\.substr\(0,\s*512\)|\.resize\(2048\)' -or $diagnostics -match 'text\.resize\(') {
    throw 'Text limits must not cut a UTF-8 character.'
}
$checks.Add('Combat hooks keep the engine call when an observation fails; text limits keep whole characters')

[pscustomobject]@{status='PASS';passed=$checks.Count;failed=0;checks=$checks.ToArray()} |
    ConvertTo-Json -Depth 4
