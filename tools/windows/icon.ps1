# Puts the pictures of an .ico file into a program as its icon, number 1, which is also the one its windows show, and
# the name and the version that Windows shows for it: in the menu of the taskbar, the Task Manager and its properties.
param([Parameter(Mandatory)][string]$Program, [Parameter(Mandatory)][string]$Icon, [Parameter(Mandatory)][string]$Version, [string]$Name = 'Bloody Code')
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
# One part of the version: its length, the length of its value, whether that is text, its name, the value, and the
# parts in it, each starting at a multiple of four bytes.
function New-Part([string]$Key, [byte[]]$Value, [int]$Length, [int]$Text, [object[]]$Parts) {
    $bytes = New-Object 'Collections.Generic.List[byte]'
    foreach ($n in 0, $Length, $Text) { $bytes.AddRange([BitConverter]::GetBytes([uint16]$n)) }
    $bytes.AddRange([Text.Encoding]::Unicode.GetBytes("$Key`0"))
    foreach ($more in @(, $Value) + $Parts) {
        if (-not $more) { continue }
        while ($bytes.Count % 4) { $bytes.Add(0) }
        $bytes.AddRange([byte[]]$more)
    }
    $all = $bytes.ToArray()
    [BitConverter]::GetBytes([uint16]$all.Length).CopyTo($all, 0)
    , $all
}
function New-Text([string]$Key, [string]$Value) { , (New-Part $Key ([Text.Encoding]::Unicode.GetBytes("$Value`0")) ($Value.Length + 1) 1 @()) }
$n = [int[]]$Version.Split('.')
$numbers = foreach ($part in 0xFEEF04BDL, 0x10000L, ($n[0] * 65536L + $n[1]), ($n[2] * 65536L), ($n[0] * 65536L + $n[1]), ($n[2] * 65536L), 0x3FL, 0L, 0x40004L, 1L, 0L, 0L, 0L) { [BitConverter]::GetBytes([uint32]$part) }
$texts = @(
    (New-Text 'FileDescription' $Name), (New-Text 'FileVersion' $Version), (New-Text 'LegalCopyright' 'MIT License'),
    (New-Text 'OriginalFilename' (Split-Path -Leaf $Program)), (New-Text 'ProductName' 'Bloody Code'), (New-Text 'ProductVersion' $Version)
)
# 0409 is English, 04B0 Unicode.
$strings = New-Part 'StringFileInfo' $null 0 1 @(, (New-Part '040904B0' $null 0 1 $texts))
$languages = New-Part 'VarFileInfo' $null 0 1 @(, (New-Part 'Translation' ([byte[]](9, 4, 0xB0, 4)) 4 0 @()))
$about = New-Part 'VS_VERSION_INFO' ([byte[]]$numbers) 52 0 @($strings, $languages)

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
if (-not [BloodyCode.Resource]::UpdateResourceW($update, [IntPtr]16, [IntPtr]1, 1033, $about, $about.Length)) { Stop-Failed 'UpdateResource' }
if (-not [BloodyCode.Resource]::EndUpdateResourceW($update, $false)) { Stop-Failed 'EndUpdateResource' }
