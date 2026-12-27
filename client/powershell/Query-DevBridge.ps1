[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateSet('ping','vob','raycast','raycast_batch','surface_grid','scenario_start','scenario_status','camera_get','camera_set','camera_restore','vob_search','vob_hierarchy','npc_search','npc_inspect','player_state','player_collision','waypoint_search','waypoint_inspect','waynet_nearest','waynet_local_graph','waynet_check','waynet_route','daedalus_search','daedalus_read','mover_inspect','trigger_search','trigger_inspect','mob_inspect','lock_state','trade_state','trade_items','trade_transfer','trade_commit','trade_cancel','player_teleport','player_turn','player_move','player_walk_to','player_navigate','screenshot','monitor','game_state','menu_state','menu_list','menu_select','menu_open','menu_back','save_list','save_inspect','save_create','save_load','save_status','dialogue_state','dialogue_choices','dialogue_select','dialogue_advance','dialogue_history','npc_interact','vob_focus','vob_interact','item_pickup','inventory_list','inventory_use','inventory_equip','inventory_unequip','item_drop','journal_read','events_start','events_read','events_stop','combat_state','damage_history','weapon_draw','weapon_sheath','combat_attack','combat_block','combat_dodge','combat_engage','combat_status','combat_cancel','test_setup','script_trace','visual_diagnostics','audio_diagnostics','resource_diagnostics','item_inspect','container_state','container_transfer','container_close','npc_loot','document_state','document_close','transform_end','combat_finish','player_sneak','lock_pick','game_options')][string]$Command,
    [string]$Name,
    [double[]]$Start,
    [double[]]$Direction,
    [int]$Flags=0,
    [string]$PayloadJson,
    [string]$SaveJsonPath,
    [string]$ExportCsvPath,
    [ValidateRange(1,120)][int]$TimeoutSeconds=15,
    [string]$ExchangeDirectory,
    [string]$GameRoot,
    [string]$CancelFile,
    # Confirms that the caller checked or restored the game state after these requests.
    [string[]]$AcknowledgeUnconfirmed,
    # With -AcknowledgeUnconfirmed: records that a verified baseline restore settled them.
    [switch]$BaselineRestored,
    # Allows one step of loading a save while exactly these requests are unconfirmed.
    # Their records stay, so an interrupted recovery still blocks every other mutation.
    [string[]]$RecoverUnconfirmed
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'DevBridge.IpcPolicy.ps1')
if(-not $ExchangeDirectory){
    if(-not $GameRoot){
        $candidate=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\..'))
        if(Test-Path -LiteralPath (Join-Path $candidate 'System\Gothic2.exe')){$GameRoot=$candidate}
        else{throw 'Provide -GameRoot or -ExchangeDirectory; the game root could not be inferred.'}
    }
    $GameRoot=[IO.Path]::GetFullPath($GameRoot)
    $exchangeName='ZenGinDevBridge'
    $configPath=Join-Path $GameRoot 'ZenGinDevBridge.config.json'
    if(Test-Path -LiteralPath $configPath){
        $config=Get-Content -LiteralPath $configPath -Raw -Encoding UTF8|ConvertFrom-Json
        if($config.exchange_directory){$exchangeName=[string]$config.exchange_directory}
    }
    if([string]::IsNullOrWhiteSpace($exchangeName) -or $exchangeName -in @('.','..') -or $exchangeName -match '[/\\:]'){
        throw 'exchange_directory in local configuration must be one folder name.'
    }
    $ExchangeDirectory=Join-Path $GameRoot $exchangeName
}
[void][IO.Directory]::CreateDirectory($ExchangeDirectory)
if($Command -eq 'vob' -and [string]::IsNullOrWhiteSpace($Name)){throw '-Name is required for vob'}
if($Command -eq 'raycast' -and ($Start.Count -ne 3 -or $Direction.Count -ne 3)){throw 'Raycast requires three values in -Start and -Direction'}
if($CancelFile){$CancelFile=[IO.Path]::GetFullPath($CancelFile)}
if($CancelFile -and (Test-Path -LiteralPath $CancelFile -PathType Leaf)){throw 'Cancelled before sending the request.'}

$payload = $null
if($PayloadJson){
    $payload=ConvertFrom-Json -InputObject $PayloadJson
    if($null -eq $payload -or $payload -isnot [System.Management.Automation.PSCustomObject]){throw '-PayloadJson must be a JSON object'}
    foreach($property in $payload.PSObject.Properties){
        if($property.Name -in @('id','command','protocol_version','expires_at_unix_ms')){throw 'Payload cannot replace the request envelope'}
    }
}
function Read-RequestIds([string[]]$Values,[string]$Parameter){
    $ids=@($Values | ForEach-Object { "$_" -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    foreach($entry in $ids){if($entry -cnotmatch '^[a-f0-9]{32}$'){throw "$Parameter requires request IDs from the unconfirmed.<id>.json files."}}
    return $ids
}
$acknowledged=@(Read-RequestIds $AcknowledgeUnconfirmed '-AcknowledgeUnconfirmed')
$recovering=@(Read-RequestIds $RecoverUnconfirmed '-RecoverUnconfirmed')
if($recovering.Count -and ($acknowledged.Count -or $Command -notin $DevBridgeRecoveryCommands)){
    throw "-RecoverUnconfirmed only allows $($DevBridgeRecoveryCommands -join ', ') and no acknowledgement in the same call."
}
$changesState=-not (Test-DevBridgeAllowedWhileUnconfirmed $Command $payload)

$id=[Guid]::NewGuid().ToString('N')
$lockPath=Join-Path $ExchangeDirectory 'client.lock'
$requestPath=Join-Path $ExchangeDirectory 'request.json'
$tempPath=Join-Path $ExchangeDirectory "request.$id.tmp"
$responsePath=Join-Path $ExchangeDirectory 'response.json'
$lockStream=$null
$lockAcquired=$false
$ownerPath=Join-Path $ExchangeDirectory "client-owner.$id.json"
$ownerCreated=$false
$published=$false
$answered=$false
$rejected=$null
function Write-IpcRecord([string]$Path,$Record){
    [IO.File]::WriteAllText($Path,(ConvertTo-Json -InputObject $Record -Compress -Depth 20),[Text.UTF8Encoding]::new($false))
}
function Read-IpcRecord([string]$Path){
    try{return (Get-Content -LiteralPath $Path -Raw -Encoding UTF8 -ErrorAction Stop|ConvertFrom-Json)}catch{return $null}
}
# The marker blocks further mutations until the outcome is known or acknowledged.
# It is deleted last, so an interruption leaves mutations blocked.
function Resolve-UnconfirmedRequest([string]$RequestId,[string]$Outcome,$Response){
    $marker=Join-Path $ExchangeDirectory "unconfirmed.$RequestId.json"
    if(-not (Test-Path -LiteralPath $marker -PathType Leaf)){return}
    $record=Read-IpcRecord $marker
    # An incomplete late response proves nothing, so the request stays unconfirmed.
    if($Response -and ($null -eq $record -or (Get-DevBridgeEnvelopeProblem $Response $RequestId ([string]$record.owner.command)))){return}
    Write-IpcRecord (Join-Path $ExchangeDirectory "abandoned.$RequestId.json") @{owner=$record.owner;outcome=$Outcome;response=$Response}
    [IO.File]::Delete($marker)
}
function Repair-AbandonedClientLock {
    # Legacy locks have no owner record and must never be reclaimed automatically.
    $stream=$null
    try {
        $stream=[IO.File]::Open($lockPath,[IO.FileMode]::Open,[IO.FileAccess]::ReadWrite,[IO.FileShare]::Delete)
        $reader=[IO.StreamReader]::new($stream,[Text.Encoding]::ASCII,$false,1024,$true)
        try {$previous=$reader.ReadToEnd()} finally {$reader.Dispose()}
        if ($previous -notmatch '^[a-f0-9]{32}$') { return $false }
        $recordPath=Join-Path $ExchangeDirectory "client-owner.$previous.json"
        if (-not (Test-Path -LiteralPath $recordPath -PathType Leaf)) { return $false }
        $owner=Get-Content -LiteralPath $recordPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($owner.id -cne $previous -or $owner.pid -le 0 -or -not $owner.started_ticks) { return $false }
        $process=$null
        try {
            $process=[Diagnostics.Process]::GetProcessById([int]$owner.pid)
            if ($process.StartTime.ToUniversalTime().Ticks.ToString() -ceq [string]$owner.started_ticks) { return $false }
        } catch [ArgumentException] {
            # The recorded process no longer exists.
        } finally { if ($process) { $process.Dispose() } }
        if (Test-Path -LiteralPath $requestPath) { return $false }
        $response=$null
        if (Test-Path -LiteralPath $responsePath) {
            try { $response=Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8 | ConvertFrom-Json } catch { return $false }
            # Neither a late response to an even earlier request nor an incomplete one
            # says anything about this request.
            if (Get-DevBridgeEnvelopeProblem $response $previous ([string]$owner.command)) { $response=$null }
        }
        # A missing response is uncertain. Wait as long as the original client would
        # have waited, and preserve the uncertainty before allowing another request.
        if (-not $response -and -not (Test-DevBridgeResponseGraceExpired $owner.deadline_ms ([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()))) { return $false }
        $archive=Join-Path $ExchangeDirectory "abandoned.$previous.json"
        $record=@{owner=$owner;outcome=if ($response) {'response_received'} else {'unconfirmed'};response=$response}
        $bytes=[Text.UTF8Encoding]::new($false).GetBytes((ConvertTo-Json -InputObject $record -Compress -Depth 20))
        if (Test-Path -LiteralPath $archive) {
            $existing=Get-Content -LiteralPath $archive -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($existing.owner.id -cne $previous) { return $false }
        } else {
            $saved=[IO.File]::Open($archive,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
            try {$saved.Write($bytes,0,$bytes.Length)} finally {$saved.Dispose()}
        }
        # Older clients did not record whether the request could change the game state.
        if (-not $response -and $owner.changes_state -ne $false) {
            Write-IpcRecord (Join-Path $ExchangeDirectory "unconfirmed.$previous.json") @{owner=$owner}
        }
        [IO.File]::Delete($lockPath)
        $stream.Dispose();$stream=$null
        [IO.File]::Delete($recordPath)
        return $true
    } catch [IO.IOException] {
        return $false
    } finally { if ($stream) { $stream.Dispose() } }
}
function Add-HitColumns([System.Collections.IDictionary]$Row,[string]$Prefix,$Hit){
    $Row[$Prefix+'_hit']=[bool]$Hit.hit
    $Row[$Prefix+'_kind']=$Hit.kind
    $Row[$Prefix+'_height']=$Hit.height
    $Row[$Prefix+'_name']=$Hit.vob_name
    $Row[$Prefix+'_class']=$Hit.vob_class
    if($Hit.position){$Row[$Prefix+'_x']=$Hit.position[0];$Row[$Prefix+'_y']=$Hit.position[1];$Row[$Prefix+'_z']=$Hit.position[2]}
    if($Hit.normal){$Row[$Prefix+'_normal']=ConvertTo-Json -InputObject @($Hit.normal) -Compress}
    if($Hit.material){$Row[$Prefix+'_material']=$Hit.material.name;$Row[$Prefix+'_no_coll_det']=$Hit.material.no_coll_det}
}
try{
    if (Test-Path -LiteralPath $lockPath) { [void](Repair-AbandonedClientLock) }
    $lockStream=[IO.File]::Open($lockPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    $lockAcquired=$true
    $lockBytes=[Text.Encoding]::ASCII.GetBytes($id)
    $lockStream.Write($lockBytes,0,$lockBytes.Length)
    $lockStream.Dispose()
    # Hold a read lease for the lifetime of the client. Existing clients can
    # still inspect the request ID, while another writer cannot reclaim it.
    $lockStream=[IO.File]::Open($lockPath,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    $deadline=[DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
    $owner=@{id=$id;pid=$PID;started_ticks=(Get-Process -Id $PID).StartTime.ToUniversalTime().Ticks.ToString()
        deadline_ms=([DateTimeOffset]$deadline).ToUnixTimeMilliseconds();command=$Command;changes_state=$changesState}
    [IO.File]::WriteAllText($ownerPath,(ConvertTo-Json -InputObject $owner -Compress),[Text.UTF8Encoding]::new($false))
    $ownerCreated=$true
    # The plugin removes an answered request right after its response. A slow file system can
    # delay that; wait for a moment instead of failing, but never remove the file here.
    $cleanupUntil=[DateTime]::UtcNow.AddSeconds([Math]::Min($DevBridgeRequestCleanupSeconds,$TimeoutSeconds/2))
    while((Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $cleanupUntil){Start-Sleep -Milliseconds 50}
    if(Test-Path -LiteralPath $requestPath){throw 'Unprocessed request exists and was preserved'}
    $unconfirmed=@(Get-DevBridgeUnconfirmedIds $ExchangeDirectory)
    if($unconfirmed.Count -and (Test-Path -LiteralPath $responsePath)){
        # A response that arrived after its client gave up settles that request.
        $late=Read-IpcRecord $responsePath
        if($late -and $late.id -cin $unconfirmed){Resolve-UnconfirmedRequest $late.id 'late_response_received' $late}
    }
    foreach($entry in $acknowledged){
        if($entry -cnotin $unconfirmed){throw "No unconfirmed request $entry exists; nothing was sent."}
        Resolve-UnconfirmedRequest $entry $(if($BaselineRestored){'baseline_restored'}else{'acknowledged'}) $null
    }
    $unconfirmed=@(Get-DevBridgeUnconfirmedIds $ExchangeDirectory)
    # A late response may settle one of them meanwhile; a request added later is a new problem.
    $unexpected=@($unconfirmed|Where-Object{$_ -cnotin $recovering})
    if($recovering.Count -and $unexpected.Count){
        throw "Nothing was sent: another request became unconfirmed during the recovery ($($unexpected -join ', '))."
    }
    if($changesState -and $unconfirmed.Count -and -not $recovering.Count){
        throw "Nothing was sent: the outcome of an earlier state-changing request is unconfirmed ($($unconfirmed -join ', ')). Check the game state with read-only commands or restore a save, then repeat with -AcknowledgeUnconfirmed <id>."
    }
    # A previous response is no longer needed once its client released the lock. Remove it
    # before posting the next request so the game can publish response.json without replacing
    # a file that this client's polling loop repeatedly opens.
    if(Test-Path -LiteralPath $responsePath){Remove-Item -LiteralPath $responsePath -Force -ErrorAction Stop}
    $request=[ordered]@{
        command=$Command
        id=$id
        protocol_version=1
        expires_at_unix_ms=([DateTimeOffset]$deadline).ToUnixTimeMilliseconds()
    }
    if($Command -in @('vob','npc_inspect','mover_inspect','lock_state') -and -not [string]::IsNullOrWhiteSpace($Name)){$request.name=$Name}
    if($Command -in @('mob_inspect','trigger_inspect') -and -not [string]::IsNullOrWhiteSpace($Name)){$request.name=$Name}
    if($Command -eq 'raycast'){$request.start=@($Start);$request.direction=@($Direction);$request.flags=$Flags}
    if($null -ne $payload){
        foreach($property in $payload.PSObject.Properties){
            $request[$property.Name]=$property.Value
        }
    }
    $json=$request|ConvertTo-Json -Compress -Depth 16
    $encoding=[Text.UTF8Encoding]::new($false)
    [IO.File]::WriteAllText($tempPath,$json,$encoding)
    $published=$true
    try{[IO.File]::Move($tempPath,$requestPath)}
    catch{if(Test-Path -LiteralPath $tempPath){$published=$false};throw}   # still here means never sent
    $cancelPath=Join-Path $ExchangeDirectory "cancel.$id"
    $cancelSent=$false
    $cancelDeadline=$null
    $cancelReason=$null
    while($true){
        if(Test-Path -LiteralPath $responsePath){
            # A file that is busy or still being written is read again. Everything after a
            # complete response runs outside this block, so its errors are not hidden.
            $response=$null
            try{$response=Get-Content -LiteralPath $responsePath -Raw -Encoding UTF8|ConvertFrom-Json}catch{$response=$null}
            if($null -ne $response){
                if($response.id -ceq $id){
                    $problem=Get-DevBridgeEnvelopeProblem $response $id $Command
                    if($problem){
                        $rejected=$response
                        throw "The response to $Command is incomplete: $problem. The outcome is unconfirmed; do not retry mutations automatically."
                    }
                    $answered=$true
                    $responseJson=ConvertTo-Json -InputObject $response -Depth 20
                    Write-Output $responseJson
                    if($SaveJsonPath){[IO.File]::WriteAllText([IO.Path]::GetFullPath($SaveJsonPath),$responseJson,[Text.UTF8Encoding]::new($false))}
                    if($ExportCsvPath){
                        $rows=@()
                        foreach($item in $response.results){
                            $row=[ordered]@{index=$item.index}
                            if($response.command -eq 'surface_grid'){
                                $row.x=$item.x;$row.z=$item.z;$row.ray_start_y=$item.ray_start_y
                                Add-HitColumns $row 'visual' $item.visual
                                Add-HitColumns $row 'static_world' $item.static_world
                                Add-HitColumns $row 'vob_cd_dynamic' $item.vob_cd_dynamic
                                if($item.vob_bbox){Add-HitColumns $row 'vob_bbox' $item.vob_bbox}
                                $support=$item.character_support
                                $row.support_available=$support.available;$row.supported=$support.supported
                                $row.floor_y=$support.floor_y;$row.water_y=$support.water_y;$row.ceiling_y=$support.ceiling_y
                                $row.floor_is_vob=$support.floor_is_vob;$row.floor_is_stair=$support.floor_is_stair
                                if($support.floor_material){$row.floor_material=$support.floor_material.name;$row.floor_no_coll_det=$support.floor_material.no_coll_det}
                            }else{Add-HitColumns $row 'ray' $item}
                            $rows+=([pscustomobject]$row)
                        }
                        $csvParent=Split-Path -Parent ([IO.Path]::GetFullPath($ExportCsvPath))
                        if($csvParent -and -not(Test-Path -LiteralPath $csvParent)){[void][IO.Directory]::CreateDirectory($csvParent)}
                        $rows|Export-Csv -LiteralPath ([IO.Path]::GetFullPath($ExportCsvPath)) -NoTypeInformation -Encoding UTF8
                    }
                    if(-not $response.ok){exit 2}
                    exit 0
                }
                # A response to an earlier request never completes this one. If it cannot be
                # recorded now, the earlier request simply stays unconfirmed.
                if($response.id -cmatch '^[a-f0-9]{32}$'){try{Resolve-UnconfirmedRequest $response.id 'late_response_received' $response}catch{}}
            }
        }
        $now=[DateTime]::UtcNow
        $externalCancel=$CancelFile -and (Test-Path -LiteralPath $CancelFile -PathType Leaf)
        if(-not $cancelSent -and ($externalCancel -or $now -ge $deadline)){
            # The plugin may already have consumed request.json while an
            # asynchronous operation is still running. Its ID remains owned
            # by this client until the response or cancellation deadline. The marker names
            # only this ID, so it is sent even while request.json cannot be read.
            [IO.File]::WriteAllText($cancelPath,'',[Text.UTF8Encoding]::new($false))
            $cancelSent=$true
            $cancelReason=if($externalCancel){'external'}else{'timeout'}
            $cancelDeadline=$now.AddSeconds($DevBridgeResponseGraceSeconds)
        }elseif($cancelSent -and $now -ge $cancelDeadline){
            if(-not (Test-Path -LiteralPath $requestPath) -and (Test-Path -LiteralPath $cancelPath)){
                Remove-Item -LiteralPath $cancelPath -Force -ErrorAction SilentlyContinue
            }
            if($cancelReason -eq 'external'){
                throw "Cancelled after a cancellation marker was sent; no response arrived within $DevBridgeResponseGraceSeconds seconds. Check the request files in $ExchangeDirectory."
            }
            $healthState='unavailable'
            if($GameRoot){
                try {
                    $health= & (Join-Path $PSScriptRoot 'Get-DevBridgeRuntimeHealth.ps1') -GameRoot $GameRoot -ExchangeDirectory $ExchangeDirectory | ConvertFrom-Json
                    $healthState=[string]$health.state
                } catch {}
            }
            throw "Timeout after $TimeoutSeconds seconds; cancellation was sent. Runtime health: $healthState. The outcome is unconfirmed; do not retry mutations automatically. Check the response and request files in $ExchangeDirectory."
        }
        Start-Sleep -Milliseconds 100
    }
}
finally{
    if($lockStream){$lockStream.Dispose()}
    if(Test-Path -LiteralPath $tempPath){Remove-Item -LiteralPath $tempPath -Force}
    # Written before the lock is released. If it cannot be written, the error keeps the
    # lock and the owner record, and recovery decides later.
    if($published -and -not $answered -and $changesState){
        $record=@{owner=$owner}
        if($null -ne $rejected){$record.rejected_response=$rejected}
        if($recovering.Count){$record.recovery_for=$recovering}
        Write-IpcRecord (Join-Path $ExchangeDirectory "unconfirmed.$id.json") $record
    }
    $lockRemoved=!(Test-Path -LiteralPath $lockPath)
    if($lockAcquired -and (Test-Path -LiteralPath $lockPath)){
        for($attempt=0;$attempt -lt 10;$attempt++){
            try{
                if([IO.File]::ReadAllText($lockPath,[Text.Encoding]::ASCII) -cne $id){break}
                Remove-Item -LiteralPath $lockPath -Force -ErrorAction Stop
                $lockRemoved=$true
                break
            }catch{
                Start-Sleep -Milliseconds 25
            }
        }
    }
    # Keep the owner record if deletion failed so abandoned-lock recovery
    # can still verify the process and deadline.
    if($ownerCreated -and $lockRemoved -and (Test-Path -LiteralPath $ownerPath)) {
        Remove-Item -LiteralPath $ownerPath -Force -ErrorAction SilentlyContinue
    }
}
