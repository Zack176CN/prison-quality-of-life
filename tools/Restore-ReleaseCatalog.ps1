[CmdletBinding()]
param([string]$OutputPath)
$ErrorActionPreference = 'Stop'
if ([IntPtr]::Size -ne 8) {
 $native = Join-Path $env:WINDIR 'Sysnative/WindowsPowerShell/v1.0/powershell.exe'
 $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $PSCommandPath)
 if ($OutputPath) { $arguments += @('-OutputPath', $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)) }
 & $native @arguments
 exit $LASTEXITCODE
}
$project = Split-Path -Parent $PSScriptRoot
if (-not $OutputPath) { $OutputPath = Join-Path $project 'catalog/patches.json' }
$OutputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
$packedPath = Join-Path $project 'catalog/releases/v1.6.16.qcp'
$expectedPacked = '320bbba4bc28ee3108e0eb0049474793e791eb9c47b75cfe524c8ad2d77d5591'
$expectedJson = 'cc498e90e350f87f42022b5feeb508510905f2e1e8efd5ca10e4b8e50f7eef49'
if ((Get-FileHash -LiteralPath $packedPath -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expectedPacked) { throw 'Release resource checksum mismatch.' }
$build = Join-Path $project 'build'
[IO.Directory]::CreateDirectory($build) | Out-Null
$library = Join-Path $build ('CatalogRestore-' + [Guid]::NewGuid().ToString('N') + '.dll')
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$sources = @(Get-ChildItem -LiteralPath (Join-Path $project 'app') -Filter '*.cs' -File | Sort-Object Name | ForEach-Object FullName)
& $compiler /nologo /target:library /platform:x64 /optimize+ /codepage:65001 "/out:$library" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Web.Extensions.dll @sources
if ($LASTEXITCODE -ne 0) { throw 'Decoder compilation failed.' }
$assembly = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes($library))
$decoder = $assembly.GetType('PrisonQoL.PackedCatalog', $true)
[IO.Directory]::CreateDirectory((Split-Path -Parent $OutputPath)) | Out-Null
$temporary = $OutputPath + '.' + [Guid]::NewGuid().ToString('N') + '.tmp'
try {
 $source = [IO.File]::OpenRead($packedPath)
 try { $json = $decoder.GetMethod('Decode').Invoke($null, @($source)) }
 finally { $source.Dispose() }
 try { $destination = [IO.File]::Create($temporary); try { $json.CopyTo($destination) } finally { $destination.Dispose() } }
 finally { $json.Dispose() }
 if ((Get-Item -LiteralPath $temporary).Length -ne 117106392 -or (Get-FileHash -LiteralPath $temporary -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expectedJson) { throw 'Restored JSON checksum mismatch.' }
 # Exercise both APIs: the existing raw loader and the embedded packed loader.
 $raw = [IO.File]::OpenRead($temporary)
 try { $catalog = $assembly.GetType('PrisonQoL.PatchCatalog').GetMethod('Load').Invoke($null, @($raw)) }
 finally { $raw.Dispose() }
 $source = [IO.File]::OpenRead($packedPath)
 try { $packedCatalog = $decoder.GetMethod('LoadEmbedded').Invoke($null, @($source)) }
 finally { $source.Dispose() }
 if (Test-Path -LiteralPath $OutputPath) { [IO.File]::Replace($temporary, $OutputPath, [NullString]::Value) }
 else { [IO.File]::Move($temporary, $OutputPath) }
 [pscustomobject]@{ path=$OutputPath; bytes=117106392; sha256=$expectedJson; rawAndPackedLoad=$true }
} finally {
 if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
 if (Test-Path -LiteralPath $library) { Remove-Item -LiteralPath $library }
}
