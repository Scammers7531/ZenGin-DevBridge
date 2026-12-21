[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [string]$ExchangeDirectory
)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($GameRoot)
$exe = [IO.Path]::GetFullPath((Join-Path $root 'System\Gothic2.exe'))
if (-not $ExchangeDirectory) {
    $name = 'ZenGinDevBridge'
    $config = Join-Path $root 'ZenGinDevBridge.config.json'
    if (Test-Path -LiteralPath $config -PathType Leaf) {
        $settings = Get-Content -LiteralPath $config -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($settings.exchange_directory) { $name = [string]$settings.exchange_directory }
    }
    if ([string]::IsNullOrWhiteSpace($name) -or $name -in @('.', '..') -or $name -match '[/\\:]') {
        throw 'Invalid exchange_directory in local configuration.'
    }
    $ExchangeDirectory = Join-Path $root $name
}
$ExchangeDirectory = [IO.Path]::GetFullPath($ExchangeDirectory)

# Only inspect the exact executable supplied by the caller. No input is sent.
if (-not ('DevBridgeWindowHealth' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class DevBridgeWindowHealth {
    [DllImport("kernel32.dll")] public static extern uint GetTickCount();
    public delegate bool EnumCallback(IntPtr hwnd, IntPtr data);
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int left,top,right,bottom; }
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumCallback callback, IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, StringBuilder name, int size);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr hwnd, out Rect rect);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr hwnd, out Rect rect);
    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool IsZoomed(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll",SetLastError=true)] static extern IntPtr SendMessageTimeout(
        IntPtr hwnd, uint msg, UIntPtr w, IntPtr l, uint flags, uint timeout, out UIntPtr result);
    public static object Inspect(int processId) {
        IntPtr found=IntPtr.Zero; uint thread=0;
        EnumWindows((h,p) => {
            uint id; uint tid=GetWindowThreadProcessId(h,out id);
            if(id!=(uint)processId)return true;
            var name=new StringBuilder(128); GetClassName(h,name,128);
            if(name.ToString()!="DDWndClass")return true;
            found=h;thread=tid;return false;
        },IntPtr.Zero);
        if(found==IntPtr.Zero)return null;
        Rect r,c; bool rectOk=GetWindowRect(found,out r), clientOk=GetClientRect(found,out c);
        UIntPtr result;
        bool responds=SendMessageTimeout(found,0,UIntPtr.Zero,IntPtr.Zero,3,150,out result)!=IntPtr.Zero;
        return new { handle=found.ToInt64(), thread_id=thread, iconic=IsIconic(found),
            maximized=IsZoomed(found), visible=IsWindowVisible(found), foreground=GetForegroundWindow()==found,
            rect_valid=rectOk, width=r.right-r.left, height=r.bottom-r.top,
            client_valid=clientOk, client_width=c.right-c.left, client_height=c.bottom-c.top,
            window_thread_responded=responds };
    }
}
'@
}
function Read-BoundedJson([string]$Path) {
    try {
        $file = [IO.FileInfo]::new($Path)
        if (-not $file.Exists -or $file.Length -gt 65536) { return $null }
        return (Get-Content -LiteralPath $Path -Raw -Encoding UTF8 | ConvertFrom-Json)
    } catch { return $null }
}
function Read-RuntimeHealthSnapshot([int]$ProcessId) {
    $mapping = $null
    $view = $null
    try {
        $mapping = [IO.MemoryMappedFiles.MemoryMappedFile]::OpenExisting(
            "Local\ZenGinDevBridgeHealth-$ProcessId", [IO.MemoryMappedFiles.MemoryMappedFileRights]::Read)
        $view = $mapping.CreateViewAccessor(0, 40, [IO.MemoryMappedFiles.MemoryMappedFileAccess]::Read)
        if ($view.ReadInt32(0) -ne 0x44424831 -or $view.ReadInt32(4) -ne $ProcessId) { return $null }
        $age = {
            param([int]$Offset)
            $tick = [long]$view.ReadInt32($Offset) -band 0xffffffffL
            if ($tick -eq 0) { return $null }
            # Read the clock after the field so a concurrent update cannot
            # appear to be one full 32-bit clock cycle old.
            $now = [long][DevBridgeWindowHealth]::GetTickCount()
            return (($now - $tick + 4294967296L) % 4294967296L)
        }
        return @{
            render_age_ms = & $age 8
            menu_age_ms = & $age 12
            pump_start_age_ms = & $age 16
            pump_end_age_ms = & $age 20
            worker_start_age_ms = & $age 24
            worker_end_age_ms = & $age 28
            active_workers = $view.ReadInt32(32)
            active_pump = $view.ReadInt32(36)
        }
    } catch { return $null }
    finally {
        if ($view) { $view.Dispose() }
        if ($mapping) { $mapping.Dispose() }
    }
}
$processes = @(Get-Process -Name Gothic2 -ErrorAction SilentlyContinue | Where-Object {
    try { [string]::Equals($_.Path, $exe, [StringComparison]::OrdinalIgnoreCase) } catch { $false }
})
$requestPath = Join-Path $ExchangeDirectory 'request.json'
$pending = Test-Path -LiteralPath $requestPath -PathType Leaf
$request = if ($pending) { Read-BoundedJson $requestPath } else { $null }
$response = Read-BoundedJson (Join-Path $ExchangeDirectory 'response.json')
$heartbeatPath = Join-Path $ExchangeDirectory 'plugin-heartbeat.json'
$heartbeat = Read-BoundedJson $heartbeatPath
$heartbeatAge = if ($heartbeat) {
    try { [math]::Max(0, [int64]([DateTime]::UtcNow - (Get-Item -LiteralPath $heartbeatPath).LastWriteTimeUtc).TotalMilliseconds) }
    catch { $null }
} else { $null }
$window = $null
$runtimeHealth = if ($processes.Count -eq 1) { Read-RuntimeHealthSnapshot $processes[0].Id } else { $null }
$state = if ($processes.Count -eq 0) { 'process_not_found' }
    elseif ($processes.Count -gt 1) { 'multiple_matching_processes' }
    else {
        try { $window = [DevBridgeWindowHealth]::Inspect($processes[0].Id) } catch {}
        if (-not $window) { 'game_window_not_found' }
        elseif ($window.iconic) { 'window_minimized' }
        elseif (-not $window.visible -or $window.width -le 200 -or $window.height -le 80) { 'window_hidden_or_small' }
        elseif (-not $window.window_thread_responded) { 'window_thread_unresponsive' }
        elseif ($pending) { 'ipc_request_pending' }
        else { 'process_present_runtime_unconfirmed' }
    }
[ordered]@{
    state = $state
    process_ids = @($processes | ForEach-Object Id)
    window = $window
    ipc_request_present = $pending
    pending_id = $request.id
    pending_command = $request.command
    pending_deadline_unix_ms = $request.expires_at_unix_ms
    response_id = $response.id
    # This file records hook initialization, not a periodic liveness signal.
    hook_startup_pid = $heartbeat.pid
    hook_startup_age_ms = $heartbeatAge
    hook_startup_matches_process = [bool]($heartbeat -and $processes.Count -eq 1 -and $heartbeat.pid -eq $processes[0].Id)
    runtime_snapshot = $runtimeHealth
    render_hook_state = if ($null -eq $runtimeHealth -or $null -eq $runtimeHealth.render_age_ms) { 'unknown' }
        elseif ($runtimeHealth.render_age_ms -le 2000) { 'recently_observed' } else { 'not_recently_observed' }
    runtime_pump_state = if ($null -eq $runtimeHealth) { 'unknown' }
        elseif ($runtimeHealth.active_pump -gt 0) { 'in_progress' }
        elseif ($null -eq $runtimeHealth.pump_end_age_ms) { 'unknown' }
        elseif ($runtimeHealth.pump_end_age_ms -le 2000) { 'recently_completed' } else { 'not_recently_completed' }
    engine_busy_state = 'unknown'
    outcome = if ($pending) { 'unconfirmed_do_not_retry_mutations' } else { 'not_assessed' }
} | ConvertTo-Json -Depth 6
