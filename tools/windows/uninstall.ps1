# Removes what install.ps1 made. Settings stay in %APPDATA%\Bloody Code, the list of open files and
# copies of unsaved text in %LOCALAPPDATA%\Bloody Code. With -Wait the window stays until Enter is pressed, for Settings > Apps, which closes
# it at the end. The other parameters are for tests.
param(
    [string]$Target = $PSScriptRoot,
    [string]$StartMenu = [Environment]::GetFolderPath('Programs'),
    [string]$Registry = 'HKCU:\Software',
    [switch]$Wait
)
$ErrorActionPreference = 'Stop'
function Stop-Here([string]$Text, [int]$Code) {
    Write-Output $Text
    if ($Wait) { Read-Host 'Press Enter to close this window' | Out-Null }
    exit $Code
}

$exe = Join-Path $Target 'bloody-code.exe'
if (-not (Test-Path -LiteralPath $exe)) { Stop-Here "Bloody Code is not installed in $Target." 1 }
# Windows does not let a program that runs be written to. A window from before an update runs one with another
# name. All are looked at before anything is changed, so no window is left without its program.
$programs = @(Get-ChildItem -LiteralPath $Target -Force | Where-Object { $_.Name -like 'bloody-code.exe*' })
foreach ($program in $programs) {
    try { [IO.File]::Open($program.FullName, 'Open', 'ReadWrite', 'None').Dispose() } catch {
        $why = $_.Exception.GetBaseException()
        if ($why -is [UnauthorizedAccessException]) { Stop-Here "$($program.FullName) cannot be removed: $($why.Message)" 1 }
        Stop-Here 'Bloody Code is still open. Close its windows and try again.' 1
    }
}
foreach ($program in $programs) { Remove-Item -LiteralPath $program.FullName -Force }
foreach ($key in "$Registry\Classes\Applications\bloody-code.exe", "$Registry\Microsoft\Windows\CurrentVersion\Uninstall\BloodyCode") {
    if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Recurse -Force }
}
# Keys that others use too stay, with all that is in them.
$classes = "$Registry\Classes"
if (Test-Path -LiteralPath $classes) {
    foreach ($type in Get-ChildItem -LiteralPath $classes -Name | Where-Object { $_.StartsWith('.') }) {
        $list = "$classes\$type\OpenWithList\bloody-code.exe"
        if (-not (Test-Path -LiteralPath $list)) { continue }
        Remove-Item -LiteralPath $list -Recurse -Force
        foreach ($key in "$classes\$type\OpenWithList", "$classes\$type") {
            $left = Get-Item -LiteralPath $key
            $empty = $left.SubKeyCount -eq 0 -and $left.ValueCount -eq 0
            $left.Close()
            if (-not $empty) { break }
            Remove-Item -LiteralPath $key -Force
        }
    }
}
$link = Join-Path $StartMenu 'Bloody Code.lnk'
if (Test-Path -LiteralPath $link) { Remove-Item -LiteralPath $link -Force }
Remove-Item -LiteralPath (Join-Path $Target 'uninstall.ps1') -Force
# Only when nothing else is in it.
if (-not (Get-ChildItem -LiteralPath $Target -Force)) { Remove-Item -LiteralPath $Target -Force }
Stop-Here 'Bloody Code is removed. Your settings are still in %APPDATA%\Bloody Code, and unsaved text in %LOCALAPPDATA%\Bloody Code.' 0
