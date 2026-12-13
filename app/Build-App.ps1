[CmdletBinding()]
param(
    [string]$OutputPath,
    [string]$CatalogPath
)

Set-StrictMode -Version 3.0
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 8) {
    $nativeShell = Join-Path $env:WINDIR 'Sysnative\WindowsPowerShell\v1.0\powershell.exe'
    if (-not (Test-Path -LiteralPath $nativeShell -PathType Leaf)) {
        throw 'A 64-bit Windows PowerShell process is required to verify the x64 application.'
    }
    $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $PSCommandPath)
    if ($OutputPath) {
        $arguments += @('-OutputPath', $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath))
    }
    if ($CatalogPath) {
        $arguments += @('-CatalogPath', $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($CatalogPath))
    }
    $previousDirectory = [Environment]::CurrentDirectory
    try {
        [Environment]::CurrentDirectory = $ExecutionContext.SessionState.Path.CurrentFileSystemLocation.Path
        & $nativeShell @arguments
        $nativeExitCode = $LASTEXITCODE
    } finally { [Environment]::CurrentDirectory = $previousDirectory }
    exit $nativeExitCode
}

function Get-StreamSha256([IO.Stream]$Stream) {
    $algorithm = [Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($algorithm.ComputeHash($Stream)).Replace('-', '').ToLowerInvariant() }
    finally { $algorithm.Dispose() }
}
function Get-FileSha256([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try { return Get-StreamSha256 $stream }
    finally { $stream.Dispose() }
}

$project = Split-Path -Parent $PSScriptRoot
if (-not $OutputPath) { $OutputPath = Join-Path $project 'Prison QoL.exe' }
$OutputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
if (-not $CatalogPath) { $CatalogPath = Join-Path $project 'catalog/patches.json' }
$catalog = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($CatalogPath)
$budgetBytes = 10000000
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler -PathType Leaf)) {
    throw 'The Windows .NET Framework 4.x compiler was not found.'
}
if (-not (Test-Path -LiteralPath $catalog -PathType Leaf)) {
    throw 'Run build_patch_catalog.py before compiling the application.'
}
$python = Get-Command python -CommandType Application -ErrorAction Stop | Select-Object -First 1
$packer = Join-Path $PSScriptRoot 'pack_catalog.py'
if (-not (Test-Path -LiteralPath $packer -PathType Leaf)) {
    throw 'The catalog resource encoder was not found.'
}
$manifest = Join-Path $PSScriptRoot 'PrisonQoL.manifest'
$icon = Join-Path $PSScriptRoot 'PrisonQoL.ico'
$tyrNotice = Join-Path $project 'features/staff_morale_decay/TYR-LICENSE.txt'
$unicodeNotice = Join-Path $project 'features/pinyin_search/LICENSE-UNICODE.txt'
$sourceFiles = @(Get-ChildItem -LiteralPath $PSScriptRoot -Filter '*.cs' -File | Sort-Object Name | ForEach-Object FullName)
if ($sourceFiles.Length -eq 0) { throw 'No application sources were found.' }
$inputPaths = @($sourceFiles) + @($catalog, $packer, $manifest, $icon, $tyrNotice, $unicodeNotice, $PSCommandPath)
if ($inputPaths -contains $OutputPath) {
    throw 'The output application must not replace a build input.'
}
$inputHashes = @{}
foreach ($path in $inputPaths) {
    $inputHashes[$path] = Get-FileSha256 $path
}
$hadOutput = Test-Path -LiteralPath $OutputPath -PathType Leaf
$outputHash = if ($hadOutput) { Get-FileSha256 $OutputPath } else { $null }
$outputDirectory = Split-Path -Parent $OutputPath
[IO.Directory]::CreateDirectory($outputDirectory) | Out-Null
# Stage beside the requested output, so the final rename stays on one filesystem.
$stage = Join-Path $outputDirectory ('.PrisonQoL-build-' + [Guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($stage) | Out-Null
$temporaryOutput = Join-Path $stage ([IO.Path]::GetFileName($OutputPath))
$headerImage = Join-Path $stage 'Workshop.png'
$packedCatalog = Join-Path $stage 'catalog.qcp'
$packReceipt = Join-Path $stage 'catalog-pack.json'
if ($temporaryOutput -eq $packedCatalog -or $temporaryOutput -eq $packReceipt -or $temporaryOutput -eq $headerImage) {
    [IO.Directory]::Delete($stage, $false)
    throw 'The output name conflicts with an internal build artifact.'
}
try {
    # Reuse the exact 128 px PNG. Framework Icon.ToBitmap misreads some
    # PNG-compressed ICO frames as uncompressed pixel data.
    $ico = [IO.File]::ReadAllBytes($icon)
    $count = [BitConverter]::ToUInt16($ico, 4)
    if ([BitConverter]::ToUInt32($ico, 0) -ne 65536 -or $ico.Length -lt 6 + 16 * $count) {
        throw 'Invalid manager icon directory.'
    }
    for ($i = 0; $i -lt $count; $i++) {
        $entry = 6 + 16 * $i
        if ($ico[$entry] -ne 128 -or $ico[$entry + 1] -ne 128) { continue }
        $length = [BitConverter]::ToUInt32($ico, $entry + 8)
        $start = [BitConverter]::ToUInt32($ico, $entry + 12)
        if ($length -lt 24 -or $start -gt $ico.Length - $length -or
            [BitConverter]::ToString($ico, $start, 8) -ne '89-50-4E-47-0D-0A-1A-0A') {
            throw 'Invalid PNG frame in manager icon.'
        }
        [IO.File]::WriteAllBytes($headerImage, $ico[$start..($start + $length - 1)])
        break
    }
    if (-not [IO.File]::Exists($headerImage)) { throw 'Manager icon needs a 128 px PNG frame.' }
    & $python.Source $packer $catalog $packedCatalog --receipt $packReceipt
    if ($LASTEXITCODE -ne 0) { throw "Catalog encoding failed (exit $LASTEXITCODE)." }
    $packed = Get-Content -LiteralPath $packReceipt -Encoding UTF8 -Raw | ConvertFrom-Json
    if (-not $packed.roundtripBytesEqual -or $packed.format -ne 'QCP1/QCD1+gzip' -or
        $packed.frameBytes -ne 40 -or $packed.blockBytes -ne 96) {
        throw 'The catalog encoder did not verify the expected full-history resource.'
    }
    $compilerArgs = @(
        '/nologo', '/target:winexe', '/platform:x64', '/optimize+', '/codepage:65001',
        "/out:$temporaryOutput", "/win32manifest:$manifest", "/win32icon:$icon",
        "/resource:$headerImage,PrisonQoL.Workshop.png",
        "/resource:$packedCatalog,PrisonQoL.patches.json",
        "/resource:$tyrNotice,PrisonQoL.Tyr-MIT.txt",
        "/resource:${unicodeNotice},PrisonQoL.Unicode.txt",
        '/reference:System.Windows.Forms.dll', '/reference:System.Drawing.dll', '/reference:System.Web.Extensions.dll'
    )
    & $compiler @compilerArgs @sourceFiles
    if ($LASTEXITCODE -ne 0) { throw "Application compilation failed (exit $LASTEXITCODE)." }
    if ((Get-Item -LiteralPath $temporaryOutput).Length -ge $budgetBytes) {
        throw 'The built application must be smaller than 10,000,000 bytes.'
    }

    # Load bytes, never Main: verify the actual embedded resource and production
    # decoder/loader before the existing output can be replaced.
    $assembly = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes($temporaryOutput))
    $decoder = $assembly.GetType('PrisonQoL.PackedCatalog', $true)
    $resource = $assembly.GetManifestResourceStream('PrisonQoL.patches.json')
    if ($null -eq $resource) { throw 'The built application is missing its catalog resource.' }
    try {
        if ((Get-StreamSha256 $resource) -ne $packed.packedSha256) {
            throw 'The embedded catalog differs from the verified packed resource.'
        }
        $resource.Position = 0
        $decoded = $decoder.GetMethod('Decode').Invoke($null, (,$resource))
        try {
            if ((Get-StreamSha256 $decoded) -ne $packed.canonicalSha256) {
                throw 'The production decoder changed the complete catalog JSON.'
            }
        } finally { $decoded.Dispose() }
    } finally { $resource.Dispose() }
    $resource = $assembly.GetManifestResourceStream('PrisonQoL.patches.json')
    try {
        $verifiedCatalog = $decoder.GetMethod('LoadEmbedded').Invoke($null, (,$resource))
        if ($null -eq $verifiedCatalog -or $verifiedCatalog.GetType().FullName -ne 'PrisonQoL.PatchCatalog') {
            throw 'The production loader did not validate the complete catalog.'
        }
    } finally { $resource.Dispose() }
    foreach ($path in $inputPaths) {
        if ((Get-FileSha256 $path) -ne $inputHashes[$path]) {
            throw "Build input changed before commit: $path"
        }
    }
    $finalSources = @(Get-ChildItem -LiteralPath $PSScriptRoot -Filter '*.cs' -File | Sort-Object Name | ForEach-Object FullName)
    if (($sourceFiles -join [Environment]::NewLine) -ne ($finalSources -join [Environment]::NewLine)) {
        throw 'The application source file set changed before commit.'
    }
    if ($hadOutput) {
        if (-not (Test-Path -LiteralPath $OutputPath -PathType Leaf) -or
            (Get-FileSha256 $OutputPath) -ne $outputHash) {
            throw 'The existing output changed during this build; it was not replaced.'
        }
        [IO.File]::Replace($temporaryOutput, $OutputPath, [NullString]::Value)
    } else {
        if (Test-Path -LiteralPath $OutputPath) { throw 'The output appeared during this build; it was not replaced.' }
        [IO.File]::Move($temporaryOutput, $OutputPath)
    }
} finally {
    # Delete only these individually named files owned by this invocation.
    foreach ($path in @($temporaryOutput, $headerImage, $packedCatalog, $packReceipt)) {
        if (Test-Path -LiteralPath $path -PathType Leaf) { Remove-Item -LiteralPath $path -Force }
    }
    if ([IO.Directory]::GetFileSystemEntries($stage).Length -eq 0) { [IO.Directory]::Delete($stage, $false) }
}
Get-Item -LiteralPath $OutputPath | Select-Object FullName,Length
