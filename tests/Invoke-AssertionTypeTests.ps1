[CmdletBinding()]
param([string]$Runner = (Join-Path $PSScriptRoot '../client/powershell/Invoke-DevBridgeTestSequence.ps1'))
$ErrorActionPreference = 'Stop'
$tokens=$null; $errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile([IO.Path]::GetFullPath($Runner),[ref]$tokens,[ref]$errors)
if ($errors.Count) { throw 'Runner has syntax errors.' }
$names=@('Get-JsonPathValue','Test-JsonNumber','Test-JsonEqual','Get-JsonTruth','Test-Assertion',
    'Test-AssertionDefinition','Test-ResponseReference','Test-PayloadReferences','Test-RunIfDefinition','Test-RunCondition')
foreach($name in $names) {
    $definition=$ast.Find({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq $name},$true)
    if(-not $definition){throw "Missing function $name"}
    . ([scriptblock]::Create($definition.Extent.Text))
}
$response='{"zero":0,"false":false,"empty":"","nil":null,"text":"0","list":["0",0,false],"none":[],"nested":{"number":1.5}}' | ConvertFrom-Json -AsHashtable
$previous=@{ before=('{"value":0}' | ConvertFrom-Json -AsHashtable) }
$cases=@(
    @('zero','equals',0,$true), @('zero','equals',$false,$false), @('false','equals',0,$false),
    @('empty','equals',$null,$false), @('nil','equals',$null,$true), @('missing','equals',$null,$false),
    @('missing','not_equals',1,$false), @('missing','truthy',$false,$false), @('missing','exists',$false,$true),
    @('nil','exists',$true,$true), @('false','greater_than',-1,$false), @('text','approximately',@{value=0;tolerance=0},$false),
    @('nested.number','approximately',@{value=1;tolerance=0.5},$true),
    @('nested.number','approximately',@{value=1;tolerance=0.49},$false),
    @('zero','less_than',1,$true), @('text','contains','0',$true),
    @('list','contains',0,$true), @('list','contains',$false,$true), @('list','contains','false',$false),
    @('none','truthy',$false,$true), @('false','truthy',$false,$true),
    @('nested.number','changed_from','before.value',$true), @('zero','changed_from','before.value',$false)
)
foreach($case in $cases) {
    $assertion=@{path=$case[0]; ($case[1])=$case[2]}
    $actual=Test-Assertion $response $assertion 'test' $previous
    if($actual -ne $case[3]){throw "Unexpected result for $($case[0])/$($case[1])"}
}
foreach($assertion in @(@{path='zero';greater_than=$false},@{path='zero';approximately=@{value='0';tolerance=0}},
    @{path='zero';approximately=@{value=0;tolerance=-1}},@{path='zero';equals=0;truthy=$false},
    @{path='missing[bad]';exists=$false},@{path='zero';changed_from='future.value'})) {
    $rejected=$false
    try { Test-AssertionDefinition $assertion @('before') 'test' } catch { $rejected=$true }
    if(-not $rejected){throw 'Invalid assertion definition was accepted.'}
}
$condition=@{all=@(@{step='before';path='value';equals=0},@{any=@(@{step='before';path='value';equals=$false},@{step='before';path='value';equals=0})})}
Test-RunIfDefinition $condition @('before') 'test' 0
if(-not (Test-RunCondition $condition $previous)){throw 'Compound condition failed.'}
Write-Output "PASS: $($cases.Count) assertion cases, invalid definitions and compound conditions."
