[CmdletBinding()]
param([Parameter(Mandatory)][string]$BeforePath,[Parameter(Mandatory)][string]$AfterPath,
      [string]$ReportPath,[string]$SummaryPath,[ValidateRange(0,3600000)][int]$DurationToleranceMs=0)
& (Join-Path $PSScriptRoot '../client/powershell/Compare-DevBridgeSequenceResults.ps1') @PSBoundParameters
exit $LASTEXITCODE
