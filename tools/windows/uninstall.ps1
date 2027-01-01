# Removes what install.ps1 made. Settings stay in %APPDATA%\Bloody Code, the list of open files and copies of
# unsaved text in %LOCALAPPDATA%\Bloody Code. With -Wait the window stays until Enter is pressed, for Settings >
# Apps, which closes it at the end. The other parameters are for tests.
param(
    [string]$Target = '',
    [string]$StartMenu = [Environment]::GetFolderPath('Programs'),
    [string]$Registry = 'HKCU:\Software',
    [string]$Environment = 'HKCU:\Environment',
    [switch]$Wait
)
$ErrorActionPreference = 'Stop'
function Stop-Here([string]$Text, [int]$Code) {
    Write-Output $Text
    if ($Wait) { Read-Host 'Press Enter to close this window' | Out-Null }
    exit $Code
}

trap { Stop-Here "Bloody Code is not removed completely: $_ Try again." 1 }

# Windows does not delete a folder that a program works in.
[Environment]::CurrentDirectory = [IO.Path]::GetTempPath()
$entry = "$Registry\Microsoft\Windows\CurrentVersion\Uninstall\BloodyCode"
# The one that is installed, also when this file is started from elsewhere.
if (-not $Target) {
    if (-not (Test-Path -LiteralPath $entry)) { Stop-Here 'Bloody Code is not installed.' 1 }
    $Target = (Get-ItemProperty -LiteralPath $entry).InstallLocation
    if (-not $Target) { $Target = $PSScriptRoot }
}
# Windows does not let a program that runs be written to. A window from before an update runs one with another
# name. All are looked at before anything is changed, so no window is left without its program.
# The program itself can be gone, for example into the quarantine of a virus scanner.
$bin = Join-Path $Target 'bin'
$servers = Join-Path $Target 'servers'
$programs = @(Get-ChildItem -LiteralPath $Target, $bin -Force -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -like 'bloody-code.exe*' })
# Its language servers run only as long as a window is open.
$programs += @(Get-ChildItem -LiteralPath $servers -Force -File -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Name -like '*.exe*' })
foreach ($program in $programs) {
    try { [IO.File]::Open($program.FullName, 'Open', 'ReadWrite', 'None').Dispose() } catch {
        $why = $_.Exception.GetBaseException()
        if ($why -is [UnauthorizedAccessException]) { Stop-Here "$($program.FullName) cannot be removed: $($why.Message)" 1 }
        Stop-Here 'Bloody Code is still open. Close its windows and try again.' 1
    }
}
foreach ($program in $programs) { Remove-Item -LiteralPath $program.FullName -Force }
$key = "$Registry\Classes\Applications\bloody-code.exe"
if (Test-Path -LiteralPath $key) { Remove-Item -LiteralPath $key -Recurse -Force }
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
# Its entry in PATH, and everything else there as it was written.
if (Test-Path -LiteralPath $Environment) {
    $key = Get-Item -LiteralPath $Environment
    $path = [string]$key.GetValue('Path', '', 'DoNotExpandEnvironmentNames')
    $kind = if ($key.GetValueNames() -contains 'Path') { $key.GetValueKind('Path') } else { '' }
    $key.Close()
    $left = @($path.Split(';') | Where-Object { $_.TrimEnd('\') -ne $bin }) -join ';'
    if ($kind -and $left -ne $path) {
        if ($left) { New-ItemProperty -LiteralPath $Environment -Name 'Path' -Value $left -PropertyType $kind -Force | Out-Null }
        else { Remove-ItemProperty -LiteralPath $Environment -Name 'Path' }
        [Environment]::SetEnvironmentVariable('BloodyCodeNothing', $null, 'User')
    }
}
# Late, so that Settings can start this again when something before it failed.
if (Test-Path -LiteralPath $entry) { Remove-Item -LiteralPath $entry -Recurse -Force }
if (Test-Path -LiteralPath $Target) {
    foreach ($file in 'LICENSE.txt', 'THIRD-PARTY-NOTICES.md', 'uninstall.ps1') {
        $file = Join-Path $Target $file
        if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file -Force }
    }
    if (Test-Path -LiteralPath $servers) { Remove-Item -LiteralPath $servers -Recurse -Force }
    # Only when nothing else is in them.
    foreach ($folder in $bin, $Target) {
        if ((Test-Path -LiteralPath $folder) -and -not (Get-ChildItem -LiteralPath $folder -Force)) { Remove-Item -LiteralPath $folder -Force -ErrorAction SilentlyContinue }
    }
}
Stop-Here 'Bloody Code is removed. Your settings are still in %APPDATA%\Bloody Code, and unsaved text in %LOCALAPPDATA%\Bloody Code.' 0
