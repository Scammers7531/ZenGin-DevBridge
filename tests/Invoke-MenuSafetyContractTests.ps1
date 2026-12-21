$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$source = Get-Content -LiteralPath (Join-Path $root 'src/Lifecycle.ipp') -Raw
$menu = [regex]::Match($source, '(?s)json menuOpenResponse\(.*?json menuBackResponse\(').Value
if (!$menu -or $menu -notmatch 'upper\s*==\s*"MENUITEM_LEAVE_GAME_YES"') {
    throw 'The leave-game confirmation must be treated as destructive.'
}
if ($menu -notmatch 'destructive\s*&&\s*\(!request\.contains\("confirm_destructive"\)') {
    throw 'Destructive menu actions must require explicit confirmation.'
}
if ($menu -notmatch 'confirm_open_main_menu' -or $menu -notmatch 'requireMenuControl\(\)' -or
    $menu -notmatch 'inLoadSaveGame') { throw 'Opening the main menu must be guarded.' }
Write-Output 'PASS: leave-game confirmation uses the destructive-action guard (source contract).'
