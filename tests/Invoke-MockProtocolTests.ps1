[CmdletBinding()]
param(
    [string]$ClientScript = (Join-Path $PSScriptRoot '..\client\powershell\Query-DevBridge.ps1')
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$ClientScript = [IO.Path]::GetFullPath($ClientScript)
if (-not (Test-Path -LiteralPath $ClientScript -PathType Leaf)) {
    throw "Client script not found: $ClientScript"
}
$powerShell = (Get-Command pwsh -ErrorAction Stop).Source
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-test-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($testRoot)

function Start-MockBridge([string]$ExchangePath, [string]$Mode) {
    $job = Start-Job -ArgumentList $ExchangePath, $Mode -ScriptBlock {
        param($dir, $mode)
        $ErrorActionPreference = 'Stop'
        $requestPath = Join-Path $dir 'request.json'
        $responsePath = Join-Path $dir 'response.json'
        $capturePath = Join-Path $dir 'captured-request.json'
        [IO.File]::WriteAllText((Join-Path $dir 'mock.ready'), 'ready')
        $deadline = [DateTime]::UtcNow.AddSeconds(45)
        while ([DateTime]::UtcNow -lt $deadline) {
            if (Test-Path -LiteralPath $requestPath) {
                try {
                    $request = [IO.File]::ReadAllText($requestPath, [Text.Encoding]::UTF8) | ConvertFrom-Json
                    [IO.File]::WriteAllText($capturePath, ($request | ConvertTo-Json -Compress -Depth 12), [Text.UTF8Encoding]::new($false))
                    if ($mode -eq 'ping') {
                        if ($request.protocol_version -ne 1 -or $request.expires_at_unix_ms -le [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()) {
                            throw 'Client omitted protocol version or a future expiry.'
                        }
                        $response = @{
                            id = $request.id; command = $request.command; ok = $true
                            protocol_version = 1; plugin_version = 'mock'
                            plugin = 'ZenGinDevBridge'; world_ready = $false
                        }
                        [IO.File]::WriteAllText($responsePath, ($response | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
                        Remove-Item -LiteralPath $requestPath -Force
                        return
                    }
                    $cancelPath = Join-Path $dir ("cancel." + $request.id)
                    if (Test-Path -LiteralPath $cancelPath) {
                        $response = @{
                            id = $request.id; command = $request.command; ok = $false
                            protocol_version = 1; plugin_version = 'mock'
                            error_code = 'cancelled'; error = 'request cancelled by client'
                        }
                        [IO.File]::WriteAllText($responsePath, ($response | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
                        Remove-Item -LiteralPath $requestPath -Force
                        Remove-Item -LiteralPath $cancelPath -Force -ErrorAction SilentlyContinue
                        return
                    }
                } catch [System.IO.IOException] {
                    # The client may still hold a Windows file handle during publication.
                    Start-Sleep -Milliseconds 50
                    continue
                } catch {
                    throw "Mock bridge failed: $($_.Exception.Message)"
                }
            }
            Start-Sleep -Milliseconds 50
        }
        throw 'Mock bridge timed out waiting for a request or cancellation.'
    }
    $ready = Join-Path $ExchangePath 'mock.ready'
    $deadline = [DateTime]::UtcNow.AddSeconds(30)
    while (-not (Test-Path -LiteralPath $ready) -and $job.State -in @('Running','NotStarted') -and [DateTime]::UtcNow -lt $deadline) {
        Start-Sleep -Milliseconds 50
    }
    if (-not (Test-Path -LiteralPath $ready)) {
        if ($job.State -in @('Running','NotStarted')) { Stop-Job $job }
        $detail = Receive-Job $job -ErrorAction SilentlyContinue | Out-String
        Remove-Job $job -Force
        throw "Mock bridge failed to start: $detail"
    }
    return $job
}

function ConvertTo-PsLiteral([string]$Value) {
    return "'" + $Value.Replace("'", "''") + "'"
}

function Invoke-Client([string]$ExchangePath, [int]$TimeoutSeconds, [string]$Command = 'ping', [string]$PayloadJson = '',
    [string]$Name = '', [double[]]$Start = $null, [double[]]$Direction = $null, [int]$Flags = 0, [string]$CancelFile = '') {
    $psi = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    if ($null -ne $Start -or $null -ne $Direction) {
        if ($Start.Count -ne 3 -or $Direction.Count -ne 3) { throw 'Raycast test vectors must contain three numbers.' }
        $startLiteral = '@(' + (($Start | ForEach-Object { ([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture) }) -join ',') + ')'
        $directionLiteral = '@(' + (($Direction | ForEach-Object { ([double]$_).ToString([Globalization.CultureInfo]::InvariantCulture) }) -join ',') + ')'
        $query = "& $(ConvertTo-PsLiteral $ClientScript) -ExchangeDirectory $(ConvertTo-PsLiteral $ExchangePath) -Command $(ConvertTo-PsLiteral $Command) -Start $startLiteral -Direction $directionLiteral -Flags $Flags -TimeoutSeconds $TimeoutSeconds"
        $arguments = @('-NoProfile', '-Command', $query)
    } else {
        $arguments = @('-NoProfile', '-File', $ClientScript, '-ExchangeDirectory', $ExchangePath, '-Command', $Command, '-TimeoutSeconds', "$TimeoutSeconds")
        if ($PayloadJson) { $arguments += @('-PayloadJson', $PayloadJson) }
        if ($Name) { $arguments += @('-Name', $Name) }
        if ($CancelFile) { $arguments += @('-CancelFile', $CancelFile) }
    }
    foreach ($argument in $arguments) {
        [void]$psi.ArgumentList.Add($argument)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $psi
    [void]$process.Start()
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(30000)) {
        $process.Kill($true)
        throw 'Client subprocess exceeded 30 seconds.'
    }
    [pscustomobject]@{ ExitCode = $process.ExitCode; Stdout = $stdout.Result; Stderr = $stderr.Result }
}

try {
    $pingPath = Join-Path $testRoot 'ping'
    [void][IO.Directory]::CreateDirectory($pingPath)
    $pingJob = Start-MockBridge $pingPath 'ping'
    $ping = Invoke-Client $pingPath 15
    Wait-Job $pingJob -Timeout 15 | Out-Null
    if ($pingJob.State -ne 'Completed') { throw 'Mock ping responder did not complete.' }
    $pingResponse = $ping.Stdout | ConvertFrom-Json
    if ($ping.ExitCode -ne 0 -or -not $pingResponse.ok -or $pingResponse.plugin -ne 'ZenGinDevBridge') {
        throw "Client ping roundtrip failed: $($ping.Stderr)"
    }
    $capturedPing = Get-Content -LiteralPath (Join-Path $pingPath 'captured-request.json') -Raw | ConvertFrom-Json
    if ($capturedPing.protocol_version -ne 1 -or $capturedPing.expires_at_unix_ms -le [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()) {
        throw 'Client ping request did not contain a valid protocol version and expiry.'
    }
    Remove-Job $pingJob -Force

    $legacyCommands = @(
        'vob', 'raycast', 'raycast_batch', 'surface_grid', 'scenario_start', 'scenario_status',
        'camera_get', 'camera_set', 'camera_restore', 'vob_search', 'vob_hierarchy',
        'npc_search', 'npc_inspect', 'player_state', 'player_collision', 'waypoint_search',
        'waypoint_inspect', 'waynet_nearest', 'waynet_local_graph', 'waynet_check', 'waynet_route',
        'daedalus_search', 'daedalus_read', 'mover_inspect', 'player_teleport', 'player_turn',
        'player_move', 'player_walk_to', 'screenshot', 'monitor'
    )
    $newCommands = @(
        'game_state', 'menu_state', 'menu_list', 'menu_select', 'menu_open', 'menu_back',
        'save_list', 'save_inspect', 'save_create', 'save_load', 'save_status',
        'dialogue_state', 'dialogue_choices', 'dialogue_select', 'dialogue_advance',
        'dialogue_history', 'npc_interact', 'vob_focus', 'vob_interact', 'item_pickup',
        'inventory_list', 'inventory_use', 'journal_read', 'events_start', 'events_read', 'events_stop',
        'trigger_search', 'trigger_inspect', 'mob_inspect', 'lock_state', 'trade_state',
        'trade_items', 'trade_transfer', 'trade_commit', 'trade_cancel',
        'inventory_equip', 'inventory_unequip', 'item_drop', 'combat_state', 'damage_history',
        'weapon_draw', 'weapon_sheath', 'combat_attack', 'combat_block', 'combat_dodge',
        'combat_engage', 'combat_status', 'combat_cancel', 'test_setup',
        'item_inspect', 'container_state', 'container_transfer', 'container_close', 'npc_loot',
        'document_state', 'document_close', 'transform_end', 'combat_finish', 'player_sneak',
        'lock_pick', 'game_options'
    )
    $testedCommandNames = @($legacyCommands + $newCommands + 'ping' | Sort-Object -Unique)
    $pluginSource = (Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\Plugin.ipp') -Raw) +
        (Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\PlayerInterfaces.ipp') -Raw)
    $lifecycleSource = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\Lifecycle.ipp') -Raw
    $clientSource = Get-Content -LiteralPath $ClientScript -Raw
    foreach ($command in @($legacyCommands + $newCommands)) {
        if ($clientSource -notmatch [regex]::Escape("'$command'")) {
            throw "Client ValidateSet is missing $command."
        }
        if ($pluginSource -notmatch [regex]::Escape("command == `"$command`"")) {
            throw "Plugin dispatch is missing $command."
        }
        $commandPath = Join-Path $testRoot $command
        [void][IO.Directory]::CreateDirectory($commandPath)
        $commandJob = Start-MockBridge $commandPath 'ping'
        if ($command -eq 'vob') {
            $commandResult = Invoke-Client $commandPath 15 $command '' 'PC_HERO'
        } elseif ($command -eq 'vob_search') {
            $commandResult = Invoke-Client $commandPath 15 $command '{"visual_contains":"CHEST","class_contains":"oCMobInter"}'
        } elseif ($command -in @('npc_inspect','mover_inspect','mob_inspect','lock_state','trigger_inspect')) {
            $commandResult = Invoke-Client $commandPath 15 $command '' 'TEST_TARGET'
        } elseif ($command -eq 'raycast') {
            $commandResult = Invoke-Client $commandPath 15 $command '' '' @(0, 0, 0) @(0, 1, 0)
        } else {
            $commandResult = Invoke-Client $commandPath 15 $command
        }
        Wait-Job $commandJob -Timeout 15 | Out-Null
        if ($commandJob.State -ne 'Completed') {
            $detail = Receive-Job $commandJob -Keep -ErrorAction SilentlyContinue 2>&1 | Out-String
            throw "Mock responder did not complete for $command. Job=$($commandJob.State); detail=$detail; client exit=$($commandResult.ExitCode); stderr=$($commandResult.Stderr)"
        }
        $commandResponse = $commandResult.Stdout | ConvertFrom-Json
        if ($commandResult.ExitCode -ne 0 -or -not $commandResponse.ok) {
            throw "Client rejected or failed to roundtrip command $command`: $($commandResult.Stderr)"
        }
        $captured = Get-Content -LiteralPath (Join-Path $commandPath 'captured-request.json') -Raw | ConvertFrom-Json
        if ($captured.command -ne $command) { throw "Client changed the command name for $command." }
        if ($command -in @('vob','npc_inspect','mover_inspect','mob_inspect','lock_state','trigger_inspect') -and $captured.name -ne $(if ($command -eq 'vob') { 'PC_HERO' } else { 'TEST_TARGET' })) {
            throw "Client did not pass the -Name value for $command."
        }
        if ($command -eq 'vob_search' -and ($captured.visual_contains -ne 'CHEST' -or $captured.class_contains -ne 'oCMobInter')) {
            throw 'Client did not preserve the visual and class filters for vob_search.'
        }
        Remove-Job $commandJob -Force
    }
    if ($lifecycleSource -notmatch 'loadAction' -or $lifecycleSource -notmatch 'confirm_destructive') {
        throw 'Menu activation must distinguish loading a save from destructive save operations.'
    }
    if ($lifecycleSource -notmatch 'menu_back requires an active engine menu' -or
        $lifecycleSource -match 'gameMan->HandleEvent\(KEY_ESCAPE\)') {
        throw 'menu_back must not inject Escape into gameplay without an active menu.'
    }
    if ($lifecycleSource -notmatch 'operation\["ok"\] = status == "running" \|\| status == "loading" \|\| status == "completed"') {
        throw 'Save operation responses must include a top-level ok field derived from operation status.'
    }
    if ($lifecycleSource -notmatch 'void storeSaveOperation\(json& operation\)') {
        throw 'Save operation storage must update the response object returned to the caller.'
    }
    $saveLoadBody = [regex]::Match($lifecycleSource, 'json saveLoadResponse\(const json& request\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $saveLoadBody.Success -or
        $saveLoadBody.Groups['body'].Value -notmatch 'active engine savegame-load menu' -or
        $saveLoadBody.Groups['body'].Value -notmatch 'GetMenuItemSlotNr\(item\)' -or
        $saveLoadBody.Groups['body'].Value -notmatch 'HandleEvent\(direction\)' -or
        $saveLoadBody.Groups['body'].Value -notmatch 'GetSelectedSlot\(\) != slot' -or
        $saveLoadBody.Groups['body'].Value -notmatch 'HandleEvent\(KEY_RETURN\)' -or
        $saveLoadBody.Groups['body'].Value -match 'Read_Savegame\(') {
        throw 'save_load must activate the confirmed slot through the active savegame-load menu, not bypass the menu.'
    }
    $saveStatusBody = [regex]::Match($lifecycleSource, 'json saveStatusResponse\(\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $saveStatusBody.Success -or
        $saveStatusBody.Groups['body'].Value -notmatch 'activeMenu\(\) == gameMan->menu_save_savegame' -or
        $saveStatusBody.Groups['body'].Value -notmatch 'activeMenu\(\) == gameMan->menu_load_savegame') {
        throw 'save_status must report menus as open only when the corresponding menu is active.'
    }

    foreach ($functionName in @('itemPickupResponse')) {
        $nextFunction = switch ($functionName) {
            'itemPickupResponse' { 'inventoryListResponse' }
        }
        $interactionBody = [regex]::Match($lifecycleSource,
            "json $functionName\([^\r\n]*\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n")
        $eventManagerOwner = 'playerNpc'
        if (-not $interactionBody.Success -or
            $interactionBody.Groups['body'].Value -notmatch "$eventManagerOwner->GetEM\(\)" -or
            $interactionBody.Groups['body'].Value -notmatch 'eventManager->OnMessage\(message, playerNpc\)' -or
            $interactionBody.Groups['body'].Value -match 'playerNpc->OnMessage\(') {
            throw "$functionName must submit interaction messages through the intended NPC event manager."
        }
    }
    $npcInteractionBody = [regex]::Match($lifecycleSource,
        'json npcInteractResponse\([^\r\n]*\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $npcInteractionBody.Success -or
        $npcInteractionBody.Groups['body'].Value -notmatch 'target->CanBeTalkedTo\(\)' -or
        $npcInteractionBody.Groups['body'].Value -notmatch 'target->CanTalk\(\)' -or
        $npcInteractionBody.Groups['body'].Value -notmatch 'pendingNpcInteraction = interaction' -or
        $npcInteractionBody.Groups['body'].Value -notmatch '"GAME_ACTION"') {
        throw 'npc_interact must preserve engine availability checks and submit normal player GAME_ACTION input.'
    }
    $vobInteractionBody = [regex]::Match($lifecycleSource,
        'json vobInteractResponse\([^\r\n]*\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $vobInteractionBody.Success -or
        $vobInteractionBody.Groups['body'].Value -notmatch 'CanInteractWith\(playerNpc\)' -or
        $vobInteractionBody.Groups['body'].Value -notmatch 'pendingVobInteraction = interaction' -or
        $vobInteractionBody.Groups['body'].Value -notmatch '"GAME_ACTION"' -or
        $vobInteractionBody.Groups['body'].Value -match 'EV_USEMOB|eventManager->OnMessage') {
        throw 'vob_interact must use the normal player GAME_ACTION path and must not send EV_USEMOB directly.'
    }
    $dialogueAdvanceBody = [regex]::Match($lifecycleSource,
        'json dialogueAdvanceResponse\(\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    $diagnosticsSource = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\Diagnostics.ipp') -Raw
    $playerAiHook = [regex]::Match($diagnosticsSource,
        'void processPlayerAiFrame\([^\r\n]*\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $dialogueAdvanceBody.Success -or
        $dialogueAdvanceBody.Groups['body'].Value -notmatch 'pendingDialogueAdvance = advance' -or
        $dialogueAdvanceBody.Groups['body'].Value -notmatch '"GAME_ACTION"' -or
        $dialogueAdvanceBody.Groups['body'].Value -notmatch '"status", "submitted"' -or
        $dialogueAdvanceBody.Groups['body'].Value -notmatch '"result_confirmed", false' -or
        -not $playerAiHook.Success -or
        $playerAiHook.Groups['body'].Value -notmatch 'observeDialogueSession\(manager\)' -or
        $playerAiHook.Groups['body'].Value -notmatch 'dialogueViewText\(manager\)' -or
        $playerAiHook.Groups['body'].Value -notmatch 'injectDialogueAdvance' -or
        $playerAiHook.Groups['body'].Value -notmatch 'dialogue\.advance_input_dispatched') {
        throw 'dialogue_advance must queue one session-validated GAME_ACTION frame through the player AI hook and report its dispatch separately from the result.'
    }
    $lifecycleEventsBody = [regex]::Match($lifecycleSource,
        'void sampleLifecycleEvents\(\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $lifecycleEventsBody.Success -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch 'runtimeEvents\.rbegin\(\)' -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch 'dialogue\.choice_selected' -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch 'dialogue_id.*current\.dialogueSessionId' -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch 'choice_text.*current\.dialogueText' -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch 'now - choiceTime <= 30000' -or
        $lifecycleEventsBody.Groups['body'].Value -notmatch '!selectedPlayerResponse') {
        throw 'Player response text must be filtered from utterance history by matching a recent dialogue.choice_selected event.'
    }
    $vobSearchBody = [regex]::Match((Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\Diagnostics.ipp') -Raw),
        'json vobSearch\([^\r\n]*\) \{(?<body>[\s\S]*?)\r?\n\}\r?\n')
    if (-not $vobSearchBody.Success -or
        $vobSearchBody.Groups['body'].Value -notmatch 'if \(!nameExact\.empty\(\) \|\| !nameContains\.empty\(\)\)' -or
        $vobSearchBody.Groups['body'].Value -notmatch 'visual_contains' -or
        $vobSearchBody.Groups['body'].Value -notmatch 'classIndexedSearch' -or
        $vobSearchBody.Groups['body'].Value -notmatch 'scan_scope') {
        throw 'VOb search must avoid converting every VOb name when no name filter is requested.'
    }

    $payloadPath = Join-Path $testRoot 'payload'
    [void][IO.Directory]::CreateDirectory($payloadPath)
    $payloadJob = Start-MockBridge $payloadPath 'ping'
    $payloadResult = Invoke-Client $payloadPath 15 'menu_select' '{"menu_id":"MENU_MAIN","item_id":"MENU_ITEM_LOAD","confirm":true}'
    Wait-Job $payloadJob -Timeout 15 | Out-Null
    if ($payloadJob.State -ne 'Completed') { throw 'Mock responder did not complete for a JSON payload.' }
    $payloadRequest = Get-Content -LiteralPath (Join-Path $payloadPath 'captured-request.json') -Raw | ConvertFrom-Json
    if ($payloadResult.ExitCode -ne 0 -or $payloadRequest.command -ne 'menu_select' -or
        $payloadRequest.menu_id -ne 'MENU_MAIN' -or $payloadRequest.item_id -ne 'MENU_ITEM_LOAD' -or
        $payloadRequest.confirm -ne $true) {
        throw 'Client did not preserve the structured JSON payload.'
    }
    Remove-Job $payloadJob -Force

    $loadPath = Join-Path $testRoot 'save-load-confirmation'
    [void][IO.Directory]::CreateDirectory($loadPath)
    $loadJob = Start-MockBridge $loadPath 'ping'
    $loadResult = Invoke-Client $loadPath 15 'save_load' '{"slot":1,"confirm_load_slot":1,"operation_id":"test-load-1"}'
    Wait-Job $loadJob -Timeout 15 | Out-Null
    if ($loadJob.State -ne 'Completed') { throw 'Mock responder did not complete for save_load confirmation.' }
    $loadRequest = Get-Content -LiteralPath (Join-Path $loadPath 'captured-request.json') -Raw | ConvertFrom-Json
    $lifecycleSource = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\src\Lifecycle.ipp') -Raw
    if ($loadResult.ExitCode -ne 0 -or $loadRequest.command -ne 'save_load' -or
        $loadRequest.slot -ne 1 -or $loadRequest.confirm_load_slot -ne 1 -or
        $lifecycleSource -notmatch 'load_confirmation_required') {
        throw 'save_load confirmation payload or plugin guard is missing.'
    }
    Remove-Job $loadJob -Force

    $cancelPath = Join-Path $testRoot 'cancel'
    [void][IO.Directory]::CreateDirectory($cancelPath)
    $cancelJob = Start-MockBridge $cancelPath 'cancel'
    $cancel = Invoke-Client $cancelPath 1
    Wait-Job $cancelJob -Timeout 5 | Out-Null
    if ($cancelJob.State -ne 'Completed') { throw 'Mock cancellation responder did not complete.' }
    $cancelResponse = $cancel.Stdout | ConvertFrom-Json
    if ($cancel.ExitCode -ne 2 -or $cancelResponse.error_code -ne 'cancelled') {
        throw "Client cancellation roundtrip failed: $($cancel.Stderr)"
    }
    Remove-Job $cancelJob -Force

    $externalCancelPath = Join-Path $testRoot 'external-cancel'
    [void][IO.Directory]::CreateDirectory($externalCancelPath)
    $cancelSignalPath = Join-Path $testRoot 'cancel-sequence.flag'
    $externalCancelJob = Start-MockBridge $externalCancelPath 'cancel'
    $signalJob = Start-Job -ArgumentList (Join-Path $externalCancelPath 'request.json'),$cancelSignalPath -ScriptBlock {
        param($requestPath,$signalPath)
        $deadline=[DateTime]::UtcNow.AddSeconds(10)
        while(-not (Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $deadline){Start-Sleep -Milliseconds 25}
        if(-not (Test-Path -LiteralPath $requestPath)){throw 'Client did not publish its request before cancellation.'}
        [IO.File]::WriteAllText($signalPath,'cancel',[Text.UTF8Encoding]::new($false))
    }
    $externalCancel = Invoke-Client $externalCancelPath 15 'ping' '' '' $null $null 0 $cancelSignalPath
    Wait-Job $externalCancelJob,$signalJob -Timeout 10 | Out-Null
    if ($externalCancelJob.State -ne 'Completed' -or $signalJob.State -ne 'Completed') { throw 'External cancellation harness did not complete.' }
    $externalCancelResponse = $externalCancel.Stdout | ConvertFrom-Json
    if ($externalCancel.ExitCode -ne 2 -or $externalCancelResponse.error_code -ne 'cancelled' -or
        (Test-Path -LiteralPath (Join-Path $externalCancelPath 'request.json')) -or
        (Test-Path -LiteralPath (Join-Path $externalCancelPath 'client.lock'))) {
        throw "External cancellation file did not cancel and clean the exact pending request: $($externalCancel.Stderr)"
    }
    Remove-Job $externalCancelJob,$signalJob -Force

    $noResponseCancelPath = Join-Path $testRoot 'external-cancel-no-response'
    [void][IO.Directory]::CreateDirectory($noResponseCancelPath)
    $noResponseSignalPath = Join-Path $testRoot 'cancel-no-response.flag'
    $noResponseSignalJob = Start-Job -ArgumentList (Join-Path $noResponseCancelPath 'request.json'),$noResponseSignalPath -ScriptBlock {
        param($requestPath,$signalPath)
        $deadline=[DateTime]::UtcNow.AddSeconds(10)
        while(-not (Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $deadline){Start-Sleep -Milliseconds 25}
        if(-not (Test-Path -LiteralPath $requestPath)){throw 'Client did not publish its request before no-response cancellation.'}
        [IO.File]::WriteAllText($signalPath,'cancel',[Text.UTF8Encoding]::new($false))
    }
    $noResponseCancel = Invoke-Client $noResponseCancelPath 15 'ping' '' '' $null $null 0 $noResponseSignalPath
    Wait-Job $noResponseSignalJob -Timeout 10 | Out-Null
    if ($noResponseSignalJob.State -ne 'Completed') { throw 'No-response cancellation signal was not delivered.' }
    $pendingNoResponseRequest = Get-Content -LiteralPath (Join-Path $noResponseCancelPath 'request.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $pendingNoResponseMarker = Join-Path $noResponseCancelPath ("cancel." + $pendingNoResponseRequest.id)
    if ($noResponseCancel.ExitCode -eq 0 -or $noResponseCancel.Stderr -notmatch 'Cancelled after a cancellation marker' -or
        (Test-Path -LiteralPath (Join-Path $noResponseCancelPath 'client.lock')) -or
        -not (Test-Path -LiteralPath $pendingNoResponseMarker -PathType Leaf)) {
        throw 'No-response cancellation did not report uncertainty while releasing the lock and preserving its pending request/marker.'
    }
    Remove-Job $noResponseSignalJob -Force

    'PASS: protocol version and expiry roundtrip'
    "PASS: all $($testedCommandNames.Count) command names are accepted by the client and routed by the plugin"
    'PASS: client passes target names for VOb, NPC, mover, mob, lock, and trigger inspection commands'
    'PASS: structured command payload fields and JSON value types are preserved'
    'PASS: save_load carries a matching slot confirmation and the plugin requires it'
    'PASS: save_load selects the exact slot and uses the engine load-menu activation path'
    'PASS: save_status reports only an actually active save/load menu'
    'PASS: client timeout sends cancellation and accepts the cancellation response'
    'PASS: an external cancellation file cancels the exact active request and releases the client lock'
    'PASS: an unresponsive target leaves its exact request and cancellation marker for later resolution'
} finally {
    Get-Job | Where-Object { $_.State -in @('Running','NotStarted') } | Stop-Job -ErrorAction SilentlyContinue
    Get-Job | Where-Object { $_.Name -like 'Job*' } | Remove-Job -Force -ErrorAction SilentlyContinue
    $resolvedRoot = [IO.Path]::GetFullPath($testRoot)
    $tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedRoot.StartsWith($tempRoot, [StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedRoot) -eq $tempRoot.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedRoot -Recurse -Force
    } else {
        throw 'Refusing to remove a test directory outside the system temporary directory.'
    }
}

