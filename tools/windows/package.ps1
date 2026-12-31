# Builds Bloody Code for Windows x64 and packs it with its installer: dist\bloody-code-<version>-windows-x64.zip
# and a file with its SHA-256. Needs Blood and LLVM, see the README. Works in Windows PowerShell 5.1 and PowerShell 7.
param([string]$Out = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not $Out) { $Out = Join-Path $root 'dist' }
# Seen from where the script was started. The build runs in another folder.
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
$line = Select-String -LiteralPath (Join-Path $root 'apps\ide\diary.blood') -Pattern 'const APP_VERSION: str = "([0-9]+\.[0-9]+\.[0-9]+)"'
if (-not $line) { throw 'APP_VERSION was not found in apps\ide\diary.blood.' }
$version = $line.Matches[0].Groups[1].Value
$name = "bloody-code-$version-windows-x64"
$stage = Join-Path $Out $name
$zip = "$stage.zip"
foreach ($old in $stage, $zip, "$zip.sha256") { if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Recurse -Force } }
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Push-Location -LiteralPath $root
try {
    & blood build --release apps/ide -o (Join-Path $stage 'bloody-code.exe')
    if ($LASTEXITCODE -ne 0) { throw "blood build ended with $LASTEXITCODE." }
    if (-not (Test-Path -LiteralPath (Join-Path $stage 'bloody-code.exe'))) { throw 'blood build made no bloody-code.exe.' }
} finally { Pop-Location }
foreach ($file in 'install.ps1', 'uninstall.ps1', 'Install.cmd', 'README.txt') { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $stage }
Set-Content -LiteralPath (Join-Path $stage 'version.txt') -Value $version -Encoding Ascii
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip)
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower()
Set-Content -LiteralPath "$zip.sha256" -Value "$hash  $name.zip" -Encoding Ascii
Write-Output "$zip"
Write-Output "SHA-256 $hash"
