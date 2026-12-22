function ConvertTo-DevBridgeCanonical($Value, [int]$Depth=0) {
    if ($Depth -gt 40) { throw 'Artifact nesting exceeds 40 levels.' }
    if ($Value -is [System.Collections.IDictionary]) {
        $result = [ordered]@{}
        foreach ($key in @($Value.psbase.Keys | Sort-Object -CaseSensitive)) {
            $result[[string]$key] = ConvertTo-DevBridgeCanonical $Value[$key] ($Depth+1)
        }
        return $result
    }
    if ($Value -is [System.Management.Automation.PSCustomObject]) {
        $result = [ordered]@{}
        foreach ($property in @($Value.PSObject.Properties | Sort-Object Name -CaseSensitive)) {
            $result[$property.Name] = ConvertTo-DevBridgeCanonical $property.Value ($Depth+1)
        }
        return $result
    }
    if ($Value -is [array] -or $Value -is [System.Collections.IList]) {
        $result = @()
        foreach ($item in $Value) { $result += ,(ConvertTo-DevBridgeCanonical $item ($Depth+1)) }
        return ,$result
    }
    return $Value
}

function Get-DevBridgeObjectHash($Value) {
    $canonical = ConvertTo-DevBridgeCanonical $Value
    $json = ConvertTo-Json -InputObject $canonical -Depth 45 -Compress
    $bytes = [Text.Encoding]::UTF8.GetBytes($json)
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
}

function Read-DevBridgeArtifact([string]$Path) {
    $file = Get-Item -LiteralPath $Path -ErrorAction Stop
    if ($file.PSIsContainer -or $file.Length -gt 33554432) { throw 'Report must be a file no larger than 32 MiB.' }
    $text = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8
    return ,(ConvertFrom-DevBridgeArtifactJson $text)
}

function ConvertFrom-DevBridgeArtifactJson([string]$text) {
    if ([Text.Encoding]::UTF8.GetByteCount($text) -gt 33554432) { throw 'Artifact exceeds 32 MiB.' }
    function Assert-UniqueArtifactProperties([System.Text.Json.JsonElement]$Element) {
        if ($Element.ValueKind -eq [System.Text.Json.JsonValueKind]::Object) {
            # PowerShell property lookup is case-insensitive in several client paths.
            $names = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
            foreach ($property in $Element.EnumerateObject()) {
                if (-not $names.Add($property.Name)) { throw 'Duplicate artifact property.' }
                Assert-UniqueArtifactProperties $property.Value
            }
        } elseif ($Element.ValueKind -eq [System.Text.Json.JsonValueKind]::Array) {
            foreach ($item in $Element.EnumerateArray()) { Assert-UniqueArtifactProperties $item }
        }
    }
    $options = [System.Text.Json.JsonDocumentOptions]::new()
    $options.MaxDepth = 50
    $document = [System.Text.Json.JsonDocument]::Parse($text, $options)
    try { Assert-UniqueArtifactProperties $document.RootElement } finally { $document.Dispose() }
    # ISO timestamps are data. Date conversion changes their spelling and breaks checkpoint hashes.
    if ((Get-Command ConvertFrom-Json).Parameters.ContainsKey('DateKind')) {
        return ConvertFrom-Json -InputObject $text -AsHashtable -Depth 50 -DateKind String -NoEnumerate
    }
    function Convert-ArtifactElement([System.Text.Json.JsonElement]$Element) {
        switch ($Element.ValueKind.ToString()) {
            'Object' {
                $map = [Collections.Specialized.OrderedDictionary]::new([StringComparer]::Ordinal)
                foreach ($property in $Element.EnumerateObject()) {
                    if ($map.Contains($property.Name)) { throw 'Duplicate artifact property.' }
                    $map.Add($property.Name, (Convert-ArtifactElement $property.Value))
                }
                return $map
            }
            'Array' {
                $items = @()
                foreach ($item in $Element.EnumerateArray()) { $items += ,(Convert-ArtifactElement $item) }
                return ,$items
            }
            'String' { return $Element.GetString() }
            'Number' { $number = 0L; if ($Element.TryGetInt64([ref]$number)) { return $number }; return $Element.GetDouble() }
            'True' { return $true }
            'False' { return $false }
            'Null' { return $null }
            default { throw 'Invalid artifact value.' }
        }
    }
    $document = [System.Text.Json.JsonDocument]::Parse($text, $options)
    try { return ,(Convert-ArtifactElement $document.RootElement) } finally { $document.Dispose() }
}

function Write-DevBridgeArtifact([string]$Path, [string]$Text) {
    $full = [IO.Path]::GetFullPath($Path)
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $full))
    $bytes = [Text.UTF8Encoding]::new($false).GetBytes($Text)
    $stream = [IO.File]::Open($full, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
    try { $stream.Write($bytes, 0, $bytes.Length) } finally { $stream.Dispose() }
}

function Get-DevBridgeDurationStats($Values) {
    $sorted = @($Values | Where-Object { $null -ne $_ } | ForEach-Object { [double]$_ } | Sort-Object)
    $n = $sorted.Count
    if (-not $n) { return [ordered]@{ samples=0; min=$null; max=$null; mean=$null; median=$null; p90=$null; p95=$null; p99=$null } }
    $median = if ($n % 2) { $sorted[[int][Math]::Floor($n / 2)] } else { ($sorted[($n / 2 - 1)] + $sorted[($n / 2)]) / 2 }
    $mean = ($sorted | Measure-Object -Average).Average
    return [ordered]@{
        samples=$n; min=$sorted[0]; max=$sorted[-1]; mean=[Math]::Round($mean,2); median=$median
        p90=if ($n -ge 10) { $sorted[[int][Math]::Ceiling($n * .90) - 1] } else { $null }
        p95=if ($n -ge 20) { $sorted[[int][Math]::Ceiling($n * .95) - 1] } else { $null }
        p99=if ($n -ge 100) { $sorted[[int][Math]::Ceiling($n * .99) - 1] } else { $null }
    }
}

function Get-DevBridgeRunStats($Runs) {
    $items = @($Runs)
    $statuses = [ordered]@{}
    $reasons = [ordered]@{}
    $failedSteps = [ordered]@{}
    foreach ($run in $items) {
        $status = [string]$run.status
        $statuses[$status] = 1 + [int]$statuses[$status]
        $hasFailureStep = $false
        foreach ($step in @($run.steps)) {
            if ($null -eq $step -or $step.status -in @('PASS','RESUMED','SKIPPED')) { continue }
            $hasFailureStep = $true
            $key = [string]$step.id
            $failedSteps[$key] = 1 + [int]$failedSteps[$key]
            if ($step.reason) { $reason = [string]$step.reason; $reasons[$reason] = 1 + [int]$reasons[$reason] }
        }
        if (-not $hasFailureStep -and $status -ne 'PASS' -and $run.reason) {
            $reason = [string]$run.reason
            $reasons[$reason] = 1 + [int]$reasons[$reason]
        }
    }
    $passed = [int]$statuses['PASS']
    return [ordered]@{
        attempts=$items.Count; passed=$passed; non_passed=($items.Count-$passed)
        pass_rate=if ($items.Count) { [Math]::Round($passed / [double]$items.Count,4) } else { $null }
        statuses=$statuses; flaky=($passed -gt 0 -and $passed -lt $items.Count)
        failure_pattern=if ($passed -eq $items.Count) { 'none' } elseif ($passed -gt 0) { 'intermittent' } elseif ($statuses.Count -eq 1) { 'consistent' } else { 'mixed' }
        failure_reasons=$reasons; failing_steps=$failedSteps
        duration_ms=Get-DevBridgeDurationStats @($items | ForEach-Object { $_.duration_ms })
    }
}

Export-ModuleMember -Function Get-DevBridgeObjectHash,Read-DevBridgeArtifact,ConvertFrom-DevBridgeArtifactJson,Write-DevBridgeArtifact,Get-DevBridgeDurationStats,Get-DevBridgeRunStats
