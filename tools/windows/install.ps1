# Installs Bloody Code for the current user, without administrator rights: the program, an entry in the Start
# menu, "Open with" in the Explorer, and an entry in Settings > Apps. No file type opens with it by itself, and
# nothing of VS Code is touched. The parameters are for tests.
param(
    [string]$Target = (Join-Path $env:LOCALAPPDATA 'Programs\Bloody Code'),
    [string]$StartMenu = [Environment]::GetFolderPath('Programs'),
    [string]$Registry = 'HKCU:\Software'
)
$ErrorActionPreference = 'Stop'
$from = Join-Path $PSScriptRoot 'bloody-code.exe'
if (-not (Test-Path -LiteralPath $from)) { throw 'bloody-code.exe is missing. Unpack the whole zip file first.' }
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -TotalCount 1).Trim()
New-Item -ItemType Directory -Force -Path $Target | Out-Null
$exe = Join-Path $Target 'bloody-code.exe'

# A program that runs cannot be replaced, but it can be renamed. Open windows go on with the old one.
Get-ChildItem -LiteralPath $Target -Filter 'bloody-code.exe.old*' -File | Remove-Item -Force -ErrorAction SilentlyContinue
# Nothing to copy when the zip was unpacked into the place itself.
if ((Get-Item -LiteralPath $Target).FullName.TrimEnd('\', '/') -ne (Get-Item -LiteralPath $PSScriptRoot).FullName.TrimEnd('\', '/')) {
    # The copy is made first, so a full disk leaves the installed one as it is.
    $new = "$exe.new"
    if (Test-Path -LiteralPath $new) { Remove-Item -LiteralPath $new -Recurse -Force }
    Copy-Item -LiteralPath $from -Destination $new
    if ((Get-Item -LiteralPath $new).Length -ne (Get-Item -LiteralPath $from).Length) { throw "$new is not a whole copy." }
    $old = "$exe.old" + [DateTime]::Now.Ticks
    if (Test-Path -LiteralPath $exe) { Move-Item -LiteralPath $exe -Destination $old }
    try { Move-Item -LiteralPath $new -Destination $exe } catch {
        if (Test-Path -LiteralPath $old) { Move-Item -LiteralPath $old -Destination $exe }
        throw
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'uninstall.ps1') -Destination $Target -Force
}
Get-ChildItem -LiteralPath $Target -Filter 'bloody-code.exe.old*' -File | Remove-Item -Force -ErrorAction SilentlyContinue

function Set-Key([string]$Path, [string]$Name, $Value, [string]$Type = 'String') {
    if (-not (Test-Path -LiteralPath $Path)) { New-Item -Path $Path -Force | Out-Null }
    New-ItemProperty -LiteralPath $Path -Name $Name -Value $Value -PropertyType $Type -Force | Out-Null
}

# First the entry in Settings, so that whatever fails after it can be removed.
$entry = "$Registry\Microsoft\Windows\CurrentVersion\Uninstall\BloodyCode"
$remove = "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$(Join-Path $Target 'uninstall.ps1')`" -Wait"
Set-Key $entry 'DisplayName' 'Bloody Code'
Set-Key $entry 'DisplayVersion' $version
Set-Key $entry 'DisplayIcon' $exe
Set-Key $entry 'InstallLocation' $Target
Set-Key $entry 'UninstallString' $remove
Set-Key $entry 'EstimatedSize' ([int]((Get-Item -LiteralPath $exe).Length / 1024)) 'DWord'
Set-Key $entry 'NoModify' 1 'DWord'
Set-Key $entry 'NoRepair' 1 'DWord'

# "Open with": the program is listed for these types, and Windows keeps what opens them now.
$app = "$Registry\Classes\Applications\bloody-code.exe"
Set-Key $app 'FriendlyAppName' 'Bloody Code'
Set-Key "$app\shell\open\command" '(default)' "`"$exe`" `"%1`""
$types = '.blood', '.txt', '.md', '.json', '.toml', '.yaml', '.yml', '.xml', '.ini', '.cfg', '.log', '.csv', '.c', '.h', '.cpp', '.hpp', '.cs', '.rs', '.go', '.py', '.js', '.ts', '.jsx', '.tsx', '.html', '.css', '.java', '.sh', '.ps1', '.sql'
foreach ($type in $types) {
    Set-Key "$app\SupportedTypes" $type ''
    $list = "$Registry\Classes\$type\OpenWithList\bloody-code.exe"
    if (-not (Test-Path -LiteralPath $list)) { New-Item -Path $list -Force | Out-Null }
}

# The link can hold names in every script this way. WScript.Shell cannot. It is made under another name, so that
# one from before stays when this goes wrong.
$made = ''
try {
    # The header of a link with nothing in it.
    $blank = New-Object byte[] 76
    ([byte[]](0x4C, 0, 0, 0, 1, 0x14, 2, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46)).CopyTo($blank, 0)
    $blank[60] = 1
    $made = Join-Path $StartMenu 'Bloody Code new.lnk'
    [IO.File]::WriteAllBytes($made, $blank)
    $link = (New-Object -ComObject Shell.Application).NameSpace($StartMenu).ParseName('Bloody Code new.lnk').GetLink
    $link.Path = $exe
    $link.WorkingDirectory = $env:USERPROFILE
    $link.Description = 'Bloody Code'
    $link.Save()
    Move-Item -LiteralPath $made -Destination (Join-Path $StartMenu 'Bloody Code.lnk') -Force
} catch {
    Write-Output "The entry in the Start menu could not be made: $($_.Exception.Message)"
    if ($made) { Remove-Item -LiteralPath $made -Force -ErrorAction SilentlyContinue }
    Write-Output "Bloody Code $version is installed in $Target. Start $exe there."
    exit 0
}
Write-Output "Bloody Code $version is installed in $Target. It is in the Start menu now."
