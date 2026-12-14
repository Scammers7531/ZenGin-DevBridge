[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$lifecycle = Get-Content -LiteralPath (Join-Path $repoRoot 'src\Lifecycle.ipp') -Raw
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
