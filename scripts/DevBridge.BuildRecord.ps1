# The build record ties a DLL to the sources it was compiled from. build.ps1 writes it next to the
# DLL and Package-Navigation.ps1 refuses a DLL without a matching record.

$DevBridgeNativeInputs = @('src','CMakeLists.txt','CMakePresets.json','third_party','.gitmodules')

# Git object IDs of everything that the compiler reads at one revision.
function Get-DevBridgeNativeInputs([string]$Root,[string]$Revision) {
    $inputs = [ordered]@{}
    foreach ($path in $DevBridgeNativeInputs) {
        $id = & git -C $Root rev-parse --verify --quiet "${Revision}:$path"
        if ($LASTEXITCODE -ne 0) { throw "Revision $Revision has no $path" }
        $inputs[$path] = ([string]$id).Trim()
    }
    return $inputs
}

function New-DevBridgeBuildRecord([string]$Root,[string]$Dll,[string]$Toolset,[string]$WindowsSdk) {
    $revision = & git -C $Root rev-parse HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Cannot determine the source revision.' }
    $revision = ([string]$revision).Trim()
    # Submodules report their own changes here as well.
    $changes = @(& git -C $Root status --porcelain -- $DevBridgeNativeInputs)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot determine the state of the native sources.' }
    $version = [regex]::Match((Get-Content -LiteralPath (Join-Path $Root 'CMakeLists.txt') -Raw),'(?s)project\([^)]*VERSION\s+(\d+\.\d+\.\d+)').Groups[1].Value
    return [ordered]@{
        build_record_version = 1
        plugin_version = $version
        dll_sha256 = (Get-FileHash -LiteralPath $Dll -Algorithm SHA256).Hash
        source_revision = $revision
        native_sources_committed = ($changes.Count -eq 0)
        native_inputs = Get-DevBridgeNativeInputs $Root $revision
        msvc_toolset = $Toolset
        windows_sdk = $WindowsSdk
        architecture = 'x86'
    }
}

# Returns why the record does not prove the origin of the DLL, or $null.
function Get-DevBridgeBuildRecordProblem($Record,[string]$DllSha256,[string]$Version,$NativeInputs) {
    if ($Record.build_record_version -ne 1) { return 'the build record has an unknown format' }
    if ($Record.dll_sha256 -ne $DllSha256) { return 'the build record belongs to another DLL' }
    if ($Record.plugin_version -ne $Version) { return "the DLL was built as version $($Record.plugin_version), not $Version" }
    if ($Record.native_sources_committed -ne $true) { return 'the DLL was built from uncommitted sources' }
    foreach ($path in $NativeInputs.Keys) {
        if ($Record.native_inputs.$path -cne $NativeInputs[$path]) { return "$path changed after the DLL was built" }
    }
    return $null
}
