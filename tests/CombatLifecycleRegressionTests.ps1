[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$lifecycle = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Lifecycle.ipp') -Raw
$diagnostics = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Diagnostics.ipp') -Raw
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
if ($damageObserver -notmatch 'victim_animations_at_damage' -or
    $damageObserver -notmatch 'attacker_animations_at_damage' -or
    $lifecycle -notmatch 'combat\.block_animation_phase' -or
    $lifecycle -notmatch 'now\s*-\s*action\.lastTargetAnimationSampleAtMs\s*<\s*120') {
    throw 'Defense timing analysis must sample bounded animation phases and attach both actors animation data to resolved damage.'
}
$checks.Add('defense timing samples target/player animation phases and captures both actors at damage resolution')
if ($damageObserver -notmatch 'damage\.dwFieldsValid' -or
    $damageObserver -notmatch 'damage\.fDamageMultiplier' -or
    $damageObserver -notmatch 'damage\.fDamageReal' -or
    $damageObserver -notmatch 'damage\.aryDamage\[oEDamageIndex_Edge\]' -or
    $damageObserver -notmatch 'damage\.aryDamageEffective\[oEDamageIndex_Edge\]' -or
    $damageObserver -notmatch 'damage_by_type' -or
    $damageObserver -notmatch 'effective_damage_by_type' -or
    $damageObserver -notmatch 'victim->GetProtectionByMode\(damage\.enuModeDamage\)' -or
    $damageObserver -notmatch 'victim_protection_for_damage_mode') {
    throw 'Resolved damage records must expose descriptor values, typed raw/effective components, and victim protection.'
}
$checks.Add('resolved damage includes descriptor values, per-type damage and victim protection')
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
if ($retarget -notmatch 'combat\.blockAttemptPending\s*\|\|' -or $retarget -match 'combat\.target->Is(Dead|Unconscious)') {
    throw 'Retargeting must respect a pending block and avoid the cached raw target pointer.'
}
$checks.Add('retargeting respects pending block and avoids stale raw target')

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

[pscustomobject]@{status='PASS';passed=$checks.Count;failed=0;checks=$checks.ToArray()} |
    ConvertTo-Json -Depth 4
