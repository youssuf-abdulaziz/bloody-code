# Puts the pictures of an .ico file into a program as its icon, number 1, which is also the one its windows show.
param([Parameter(Mandatory)][string]$Program, [Parameter(Mandatory)][string]$Icon)
$ErrorActionPreference = 'Stop'
Add-Type -Namespace BloodyCode -Name Resource -MemberDefinition @'
[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern IntPtr BeginUpdateResourceW(string file, bool deleteOthers);
[DllImport("kernel32.dll", SetLastError = true)]
public static extern bool UpdateResourceW(IntPtr update, IntPtr type, IntPtr name, ushort language, byte[] data, uint size);
[DllImport("kernel32.dll", SetLastError = true)]
public static extern bool EndUpdateResourceW(IntPtr update, bool discard);
'@
function Stop-Failed([string]$What) { throw "$What failed: $((New-Object ComponentModel.Win32Exception ([Runtime.InteropServices.Marshal]::GetLastWin32Error())).Message)" }
$ico = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Icon).ProviderPath)
$count = [BitConverter]::ToUInt16($ico, 4)
$update = [BloodyCode.Resource]::BeginUpdateResourceW((Resolve-Path -LiteralPath $Program).ProviderPath, $false)
if ($update -eq [IntPtr]::Zero) { Stop-Failed 'BeginUpdateResource' }
# The list of pictures is that of the file, with the number of each picture in place of where it is in the file.
$group = New-Object byte[] (6 + 14 * $count)
[Array]::Copy($ico, 0, $group, 0, 6)
for ($i = 0; $i -lt $count; $i++) {
    $size = [BitConverter]::ToUInt32($ico, 6 + 16 * $i + 8)
    $start = [BitConverter]::ToUInt32($ico, 6 + 16 * $i + 12)
    $picture = New-Object byte[] $size
    [Array]::Copy($ico, $start, $picture, 0, $size)
    [Array]::Copy($ico, 6 + 16 * $i, $group, 6 + 14 * $i, 12)
    [BitConverter]::GetBytes([uint16]($i + 1)).CopyTo($group, 6 + 14 * $i + 12)
    # 3 is one picture, 14 the list.
    if (-not [BloodyCode.Resource]::UpdateResourceW($update, [IntPtr]3, [IntPtr]($i + 1), 0, $picture, $size)) { Stop-Failed 'UpdateResource' }
}
if (-not [BloodyCode.Resource]::UpdateResourceW($update, [IntPtr]14, [IntPtr]1, 0, $group, $group.Length)) { Stop-Failed 'UpdateResource' }
if (-not [BloodyCode.Resource]::EndUpdateResourceW($update, $false)) { Stop-Failed 'EndUpdateResource' }
