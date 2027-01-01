# Builds Bloody Code for Windows x64 and makes two files in dist, each with its SHA-256:
#   bloody-code-<version>-windows-x64-portable.zip   unpack and run; keeps everything in its own folder
#   bloody-code-<version>-windows-x64-setup.exe      installs for one user, without administrator rights
# Needs Blood and LLVM, see the README, Node.js 20 or newer, which puts the language servers together, and NSIS 3 for the setup program (winget install NSIS.NSIS). With -NoSetup
# only the first is made, and the folder for setup.nsi stays; makensis can do the rest on another system. Works in Windows PowerShell 5.1 and PowerShell 7.
param([string]$Out = '', [switch]$NoSetup)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not $Out) { $Out = Join-Path $root 'dist' }
# Seen from where the script was started. The build runs in another folder.
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
$line = Select-String -LiteralPath (Join-Path $root 'apps\ide\diary.blood') -Pattern 'const APP_VERSION: str = "([0-9]+\.[0-9]+\.[0-9]+)"'
if (-not $line) { throw 'APP_VERSION was not found in apps\ide\diary.blood.' }
$version = $line.Matches[0].Groups[1].Value
if (-not $NoSetup) {
    $nsis = Get-Command makensis.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source
    if (-not $nsis) { $nsis = Join-Path ${env:ProgramFiles(x86)} 'NSIS\makensis.exe' }
    if (-not (Test-Path -LiteralPath $nsis)) { throw 'makensis.exe was not found. Install NSIS, or use -NoSetup.' }
}
$name = "bloody-code-$version-windows-x64"
$portable = Join-Path $Out "$name-portable"
$setup = Join-Path $Out "$name-setup"
foreach ($old in $portable, "$portable.zip", "$portable.zip.sha256", $setup, "$setup.exe", "$setup.exe.sha256") { if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Recurse -Force } }
New-Item -ItemType Directory -Force -Path (Join-Path $portable 'bin'), (Join-Path $portable 'data'), $setup | Out-Null
Push-Location -LiteralPath $root
try {
    foreach ($part in @('apps/ide', 'bloody-code.exe', 'Bloody Code'), @('apps/cli', 'bin\bloody-code.exe', 'Bloody Code command')) {
        $exe = Join-Path $portable $part[1]
        & blood build --release $part[0] -o $exe
        if ($LASTEXITCODE -ne 0) { throw "blood build $($part[0]) ended with $LASTEXITCODE." }
        if (-not (Test-Path -LiteralPath $exe)) { throw "blood build made no $exe." }
        & (Join-Path $PSScriptRoot 'icon.ps1') -Program $exe -Icon (Join-Path $root 'assets\bloody-code.ico') -Version $version -Name $part[2]
    }
} finally { Pop-Location }
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination (Join-Path $portable 'LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $root 'THIRD-PARTY-NOTICES.md') -Destination $portable
& node (Join-Path $root 'tools\servers\build.mjs') (Join-Path $portable 'servers') win32
if ($LASTEXITCODE -ne 0) { throw "tools\servers\build.mjs ended with $LASTEXITCODE." }
Set-Content -LiteralPath (Join-Path $portable 'version.txt') -Value $version -Encoding Ascii

foreach ($file in 'bloody-code.exe', 'bin', 'servers', 'LICENSE.txt', 'THIRD-PARTY-NOTICES.md', 'version.txt') { Copy-Item -LiteralPath (Join-Path $portable $file) -Destination $setup -Recurse }
foreach ($file in 'install.ps1', 'uninstall.ps1') { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $setup }

Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.txt') -Destination $portable
Set-Content -LiteralPath (Join-Path $portable 'data\README.txt') -Value 'Settings, open files and copies of unsaved text are kept here. Without this folder they go to your profile.' -Encoding Ascii
# Windows PowerShell 5.1 would write names with \ into the zip, which other systems do not take for folders.
[AppContext]::SetSwitch('Switch.System.IO.Compression.ZipFile.UseBackslash', $false)
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($portable, "$portable.zip", 'Optimal', $true)
$made = @("$portable.zip")
if (-not $NoSetup) {
    & $nsis /V2 "/DVERSION=$version" "/DSTAGE=$setup" "/DICON=$(Join-Path $root 'assets\bloody-code.ico')" "/DART=$(Join-Path $root 'assets')" "/DOUT=$setup.exe" (Join-Path $PSScriptRoot 'setup.nsi')
    if ($LASTEXITCODE -ne 0) { throw "makensis ended with $LASTEXITCODE." }
    $made += "$setup.exe"
}
foreach ($file in $made) {
    $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLower()
    # As sha256sum writes it, with the line end it reads.
    [IO.File]::WriteAllText("$file.sha256", "$hash  $(Split-Path -Leaf $file)`n")
    Write-Output "$hash  $file"
}
