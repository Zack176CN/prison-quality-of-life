# Rebuild the Windows Forms manager around the *unmodified* 1.6.21 native catalog.
# The input is a developer's local copy of the manager delivered by Steam.
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Manager)
Set-StrictMode -Version 3.0
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 8 -or $PSVersionTable.PSEdition -ne 'Desktop') {
    throw 'Use 64-bit Windows PowerShell 5.1 (powershell.exe).'
}
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root 'app'
$inputFile = Get-Item -LiteralPath $Manager -Force
if ($inputFile -isnot [IO.FileInfo] -or $inputFile.Length -ne 7333376) {
    throw 'Expected the unmodified 1.6.21 Workshop manager (7333376 bytes).'
}
# Only the same byte array that passed the pinned SHA-256 is read below.
$bytes = [IO.File]::ReadAllBytes($inputFile.FullName)
$sha = [Security.Cryptography.SHA256]::Create()
try { $digest = [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-', '') }
finally { $sha.Dispose() }
if ($digest -ne '19D34BDEFB48F6F01343D350A78FF5A632AD74B1C44D88C6358580300D1BBE1E') {
    throw 'Workshop manager SHA-256 mismatch. Use the original 1.6.21 file.'
}
if ((Get-Content -LiteralPath (Join-Path $source 'AssemblyInfo.cs') -Raw) -notmatch 'AssemblyVersion\("1\.6\.21\.0"\)') {
    throw 'Check out the matching 1.6.21 manager sources.'
}
$python = Get-Command python -CommandType Application -ErrorAction Stop | Select-Object -First 1
& $python.Source -B -c 'import sys; sys.exit(int(sys.version_info < (3, 10)))'
if ($LASTEXITCODE) { throw 'Python 3.10 or later must be on PATH as python.' }

# Never reuse an old output directory or edit the source checkout.
$build = Join-Path $root 'build'
[IO.Directory]::CreateDirectory($build) | Out-Null
if (((Get-Item -LiteralPath $build -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
    throw 'The build directory must not be a junction or symbolic link.'
}
$work = Join-Path $build ('manager-1.6.21-' + [Guid]::NewGuid().ToString('N'))
New-Item -Path $work -ItemType Directory -ErrorAction Stop | Out-Null
Write-Host "Working directory: $work"
$app = Join-Path $work 'app'
[IO.Directory]::CreateDirectory($app) | Out-Null
foreach ($file in (Get-ChildItem -LiteralPath $source -File)) {
    if ($file.Extension -eq '.cs' -or $file.Name -in @('Build-App.ps1','pack_catalog.py','PrisonQoL.manifest')) {
        [IO.File]::Copy($file.FullName, (Join-Path $app $file.Name))
    }
}
foreach ($notice in 'features/staff_morale_decay/TYR-LICENSE.txt','features/pinyin_search/LICENSE-UNICODE.txt') {
    $target = Join-Path $work $notice
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
    [IO.File]::Copy((Join-Path $root $notice),$target)
}

# All 14 Win32 icon images are PNGs. Latin-1 preserves one character per byte.
# The separate header is an identical second copy of the 128px PNG.
$latin = [Text.Encoding]::GetEncoding(28591)
$raw = $latin.GetString($bytes)
$png = $latin.GetString([byte[]](137,80,78,71,13,10,26,10))
$end = $latin.GetString([byte[]](73,69,78,68,174,66,96,130))
$frames = @{}
$cursor = 0
while (($pos = $raw.IndexOf($png,$cursor,[StringComparison]::Ordinal)) -ge 0) {
    $last = $raw.IndexOf($end,$pos+8,[StringComparison]::Ordinal)
    if ($last -lt $pos+24) { throw 'Malformed PNG in the Workshop manager.' }
    $cursor = $last + 8
    $size = 256 * [int]$bytes[$pos+18] + [int]$bytes[$pos+19]
    $frames[$size] = @($pos,($cursor-$pos))
}
if ($frames.Count -ne 14) { throw 'Unexpected Workshop icon frame count.' }
$icon = Join-Path $app 'PrisonQoL.ico'
$writer = New-Object IO.BinaryWriter ([IO.File]::Open($icon,[IO.FileMode]::CreateNew))
try {
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]$frames.Count)
    $offset = 6 + 16 * $frames.Count
    $sorted = @($frames.Keys | Sort-Object)
    foreach ($size in $sorted) {
        $edge = [byte]($size % 256)
        $writer.Write([byte[]]($edge,$edge,0,0))
        $writer.Write([uint16]1)
        $writer.Write([uint16]32)
        $writer.Write([uint32]$frames[$size][1])
        $writer.Write([uint32]$offset)
        $offset += $frames[$size][1]
    }
    foreach ($size in $sorted) {
        $writer.Write($bytes,[int]$frames[$size][0],[int]$frames[$size][1])
    }
} finally { $writer.Dispose() }
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $icon).Hash -ne '6C43B1A069EC059590E44DB007C497CE637F96C7BCCB6D3F083F7A6B1C007442') {
    throw 'Reconstructed icon SHA-256 mismatch.'
}

# Only access the catalog decoder. Neither the GUI entry point nor the game runs.
$assembly = [Reflection.Assembly]::Load($bytes)
$decoder = $assembly.GetType('PrisonQoL.PackedCatalog',$true)
$resource = $assembly.GetManifestResourceStream('PrisonQoL.patches.json')
if ($null -eq $resource) { throw 'Missing catalog resource.' }
$catalog = Join-Path $work 'catalog/patches.json'
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($catalog)) | Out-Null
try {
    $json = $decoder.GetMethod('Decode').Invoke($null,(,$resource))
    try {
        $file = [IO.File]::Open($catalog,[IO.FileMode]::CreateNew)
        try { $json.CopyTo($file) } finally { $file.Dispose() }
    } finally { $json.Dispose() }
} finally { $resource.Dispose() }
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $catalog).Hash -ne 'C10AA9037D6310AABA47BE7E0512CD0194DB58AABE87E7E0B8BBE740E6BB4B31') {
    throw 'Decoded catalog SHA-256 mismatch.'
}
$output = Join-Path $work 'Prison QoL.exe'
& (Join-Path $app 'Build-App.ps1') -OutputPath $output -CatalogPath $catalog | Out-Null
if (-not (Test-Path -LiteralPath $output -PathType Leaf)) { throw 'No manager was produced.' }
[pscustomobject]@{ Manager = $output; Icon = $icon; Catalog = $catalog; SHA256 = (Get-FileHash -LiteralPath $output -Algorithm SHA256).Hash }
