# Removes what install.ps1 made. Settings, the list of open files and copies of unsaved text stay in
# %LOCALAPPDATA%\Bloody Code. The parameters are for tests.
param(
    [string]$Target = $PSScriptRoot,
    [string]$StartMenu = [Environment]::GetFolderPath('Programs'),
    [string]$Registry = 'HKCU:\Software'
)
$ErrorActionPreference = 'Stop'
$exe = Join-Path $Target 'bloody-code.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Bloody Code is not installed in $Target." }
# Windows refuses to delete a program that runs. Then nothing is changed, so no window is left without one.
try { Remove-Item -LiteralPath $exe -Force } catch {
    Write-Output 'Bloody Code is still open. Close its windows and try again.'
    exit 1
}
Get-ChildItem -LiteralPath $Target -Filter 'bloody-code.exe.old*' | Remove-Item -Force -ErrorAction SilentlyContinue
foreach ($key in "$Registry\Classes\Applications\bloody-code.exe", "$Registry\Microsoft\Windows\CurrentVersion\Uninstall\BloodyCode") {
    if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Recurse -Force }
}
# Keys that others use too stay, with all that is in them.
$classes = "$Registry\Classes"
if (Test-Path -LiteralPath $classes) {
    foreach ($type in Get-ChildItem -LiteralPath $classes -Name | Where-Object { $_.StartsWith('.') }) {
        $list = "$classes\$type\OpenWithList\bloody-code.exe"
        if (Test-Path -LiteralPath $list) { Remove-Item -LiteralPath $list -Recurse -Force }
    }
}
$link = Join-Path $StartMenu 'Bloody Code.lnk'
if (Test-Path -LiteralPath $link) { Remove-Item -LiteralPath $link -Force }
Remove-Item -LiteralPath (Join-Path $Target 'uninstall.ps1') -Force
# Only when nothing else is in it.
if (-not (Get-ChildItem -LiteralPath $Target -Force)) { Remove-Item -LiteralPath $Target -Force }
Write-Output 'Bloody Code is removed. Your settings are still in %LOCALAPPDATA%\Bloody Code.'
