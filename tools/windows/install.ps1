# Installs Bloody Code for the current user, without administrator rights: the program, an entry in the Start
# menu, "Open with" in the Explorer, the command bloody-code for terminals, and an entry in Settings > Apps. No
# file type opens with it by itself, and nothing of VS Code is touched. The setup program runs this. The parameters
# are for tests.
param(
    [string]$Target = (Join-Path $env:LOCALAPPDATA 'Programs\Bloody Code'),
    [string]$StartMenu = [Environment]::GetFolderPath('Programs'),
    [string]$Registry = 'HKCU:\Software',
    [string]$Environment = 'HKCU:\Environment'
)
$ErrorActionPreference = 'Stop'
$from = Join-Path $PSScriptRoot 'bloody-code.exe'
if (-not (Test-Path -LiteralPath $from)) { throw 'bloody-code.exe is missing. Unpack everything first.' }
$version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'version.txt') -TotalCount 1).Trim()
if (Test-Path -LiteralPath $Target -PathType Leaf) { throw "$Target is a file. Move it elsewhere first. Nothing was changed." }
New-Item -ItemType Directory -Force -Path $Target | Out-Null
$exe = Join-Path $Target 'bloody-code.exe'

# A program that runs cannot be replaced, but it can be renamed. Open windows go on with the old one.
function Remove-Old([string]$Program) {
    $folder = Split-Path -Parent $Program
    if (Test-Path -LiteralPath $folder -PathType Container) { Get-ChildItem -LiteralPath $folder -Filter "$(Split-Path -Leaf $Program).old*" -File | Remove-Item -Force -ErrorAction SilentlyContinue }
}
function Copy-Program([string]$Source, [string]$Program) {
    Remove-Old $Program
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Program) | Out-Null
    # The copy is made first, so a full disk leaves the installed one as it is.
    $new = "$Program.new"
    if (Test-Path -LiteralPath $new) { Remove-Item -LiteralPath $new -Recurse -Force }
    Copy-Item -LiteralPath $Source -Destination $new
    if ((Get-Item -LiteralPath $new).Length -ne (Get-Item -LiteralPath $Source).Length) { throw "$new is not a whole copy." }
    $old = "$Program.old" + [DateTime]::Now.Ticks
    if (Test-Path -LiteralPath $Program) { Move-Item -LiteralPath $Program -Destination $old }
    try { Move-Item -LiteralPath $new -Destination $Program } catch {
        if (Test-Path -LiteralPath $old) { Move-Item -LiteralPath $old -Destination $Program }
        throw
    }
    Remove-Old $Program
}
$bin = Join-Path $Target 'bin'
$servers = Join-Path $Target 'servers'
# Nothing to copy when everything was unpacked into the place itself.
if ((Get-Item -LiteralPath $Target).FullName.TrimEnd('\', '/') -ne (Get-Item -LiteralPath $PSScriptRoot).FullName.TrimEnd('\', '/')) {
    # The language servers first, so that a new program never looks for them in vain.
    # Its whole name, because the folder for temporary files can come with a short one.
    $parts = (Get-Item -LiteralPath (Join-Path $PSScriptRoot 'servers')).FullName
    foreach ($file in Get-ChildItem -LiteralPath $parts -Recurse -File) {
        $to = Join-Path $servers $file.FullName.Substring($parts.Length + 1)
        if ($file.Extension -eq '.exe') { Copy-Program $file.FullName $to; continue }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $to -Force
    }
    Copy-Program $from $exe
    Copy-Program (Join-Path $PSScriptRoot 'bin\bloody-code.exe') (Join-Path $bin 'bloody-code.exe')
    foreach ($file in 'uninstall.ps1', 'LICENSE.txt', 'THIRD-PARTY-NOTICES.md') { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $Target -Force }
}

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
Set-Key $entry 'EstimatedSize' ([int]((Get-ChildItem -LiteralPath $exe, $bin, $servers -Recurse -File | Measure-Object -Property Length -Sum).Sum / 1024)) 'DWord'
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

# The command for terminals. What is in PATH is read as it is written, with names like %USERPROFILE% in it, and
# keeps its kind. An entry that is there already stays where it is.
if (-not (Test-Path -LiteralPath $Environment)) { New-Item -Path $Environment -Force | Out-Null }
$key = Get-Item -LiteralPath $Environment
$path = [string]$key.GetValue('Path', '', 'DoNotExpandEnvironmentNames')
$kind = if ($key.GetValueNames() -contains 'Path') { [string]$key.GetValueKind('Path') } else { 'ExpandString' }
$key.Close()
if (@($path.Split(';') | ForEach-Object { $_.TrimEnd('\') }) -notcontains $bin) {
    $joined = if ($path) { $path.TrimEnd(';') + ';' + $bin } else { $bin }
    Set-Key $Environment 'Path' $joined $kind
    # Removing a name that is not there tells the running programs that something changed.
    [Environment]::SetEnvironmentVariable('BloodyCodeNothing', $null, 'User')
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
Write-Output "Bloody Code $version is installed in $Target. It is in the Start menu now, and in a new terminal it is: bloody-code"
