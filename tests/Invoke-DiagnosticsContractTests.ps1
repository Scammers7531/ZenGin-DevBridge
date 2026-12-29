$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$plugin = Get-Content -LiteralPath (Join-Path $root 'src/Plugin.ipp') -Raw
$diagnostics = Get-Content -LiteralPath (Join-Path $root 'src/Diagnostics.ipp') -Raw
$trace = Get-Content -LiteralPath (Join-Path $root 'src/ScriptDiagnostics.ipp') -Raw
$client = Get-Content -LiteralPath (Join-Path $root 'client/powershell/Query-DevBridge.ps1') -Raw
$set = [regex]::Match($client, 'ValidateSet\(([^\r\n]+)\)').Groups[1].Value
$commands = @([regex]::Matches($set, "'([a-z_]+)'") | ForEach-Object { $_.Groups[1].Value })
if ($commands.Count -ne 97 -or @($commands | Select-Object -Unique).Count -ne 97) { throw 'Expected 97 unique client commands.' }
foreach ($command in @('script_trace','visual_diagnostics','audio_diagnostics','resource_diagnostics')) {
    if ($plugin -notmatch ('command == "' + $command + '"')) { throw "Missing route: $command" }
}
if ($plugin -notmatch 'config\.value\("allow_script_tracing", false\)') { throw 'Tracing must default to disabled.' }
if ($diagnostics -notmatch 'conditions_evaluated", false') { throw 'Dialogue conditions must remain unevaluated.' }
if ($trace -notmatch 'max_duration_ms' -or $trace -notmatch 'max_calls' -or $trace -notmatch 'limit_or_world_changed') {
    throw 'Trace bounds or lifecycle guard missing.'
}
if ($diagnostics -notmatch '(?s)json codeMasterTriggeredSlaves\(.*?flags\.orderRelevant\s*\?.*?:\s*MAX_SLAVES') {
    throw 'Unordered CodeMaster slots must be inspected independently of the ordered counter.'
}
# The game scrolls long talks; the old engine constant cut them at six options.
$lifecycle = Get-Content -LiteralPath (Join-Path $root 'src/Lifecycle.ipp') -Raw
$rows = [regex]::Match($lifecycle, '(?s)json dialogueChoiceRows\(oCInformationManager\* manager\) \{.*?\n\}').Value
if (!$rows -or $rows -match 'INF_ANSWER_MAX' -or [regex]::Matches($rows, 'kMaximumDialogueChoices').Count -ne 2 -or
    $lifecycle -notmatch 'constexpr int kMaximumDialogueChoices = 64;') {
    throw 'dialogue_choices must return every option, not only the first six.'
}
# Script libraries replace bytes at the start of the interpreter and walk its stack frames. A permanent detour there crashed mods in v1.1.0.
$sources = @(Get-ChildItem -LiteralPath (Join-Path $root 'src') -Recurse -File | ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw }) -join "`n"
if ($sources -match 'SIGNATURE_OF\(&zCParser::') { throw 'The script interpreter must not have a detour at its start.' }
if ($trace -notmatch '(?s)void stopScriptTrace\(const char\* reason\) \{.*?removeParserHook\(\).*?\n\}' -or
    $trace -notmatch '(?s)action == "start".*?!settings\.allowScriptTracing.*?installParserHook\(') {
    throw 'The interpreter hook must exist only during an allowed trace.'
}
Write-Output 'PASS: 97 unique client commands, diagnostic routes, defaults and bounds (source contracts only).'
