$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$runner = Join-Path $root 'client/powershell/Invoke-DevBridgeTestSequence.ps1'
$suiteRunner = Join-Path $root 'client/powershell/Invoke-DevBridgeTestSuite.ps1'
foreach ($name in @('visual-audio-readonly.json','visual-audio-observe.json','visual-audio-negative.json')) {
    & $pwsh -NoProfile -File $runner -SequencePath (Join-Path $root "tests/sequences/$name") -ValidateOnly
    if ($LASTEXITCODE -ne 0) { throw "Invalid sequence: $name" }
}
foreach ($name in @('visual-audio-suite.json','visual-audio-observe-suite.json')) {
    & $pwsh -NoProfile -File $suiteRunner -SuitePath (Join-Path $root "tests/sequences/$name") -ResultDirectory (Join-Path $root 'build/example-validation') -BaselineSlot 1 -ValidateOnly
    if ($LASTEXITCODE -ne 0) { throw "Invalid suite: $name" }
}
Write-Output 'PASS: visual and audio examples validate without a game connection.'
