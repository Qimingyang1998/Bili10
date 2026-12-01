param([string]$Image = 'ghcr.io/xiazy/blackberry10-toolchain@sha256:60ce49510a37ed92368cca010bbaabf97b12d209b9fab179e8491b266bb2578f')
$ErrorActionPreference = 'Stop'
$nativeRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\native'))
& docker info --format '{{.ServerVersion}}'
if ($LASTEXITCODE -ne 0) { throw 'Start Docker Desktop and wait for the Linux engine.' }
& (Join-Path $PSScriptRoot 'test-qml4.ps1')
& docker run --rm --mount "type=bind,source=$nativeRoot,target=/src,readonly" $Image bb10-check-project /src
if ($LASTEXITCODE -ne 0) { throw 'BB10 project check failed.' }
& docker run --rm --mount "type=bind,source=$nativeRoot,target=/src" $Image bb10-build /src
if ($LASTEXITCODE -ne 0) { throw 'BB10 compilation or BAR packaging failed.' }
Get-ChildItem (Join-Path $nativeRoot 'build') -Filter '*.bar' -Recurse
$sourceBar = Join-Path $nativeRoot 'build\org.bili10.q10.bar'
$outputRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\outputs'))
$directBar = Join-Path $outputRoot 'Bili10-0.7.0-direct.bar'
if (-not (Test-Path -LiteralPath $sourceBar)) { throw 'Expected Bili10 BAR was not generated.' }
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null
Copy-Item -LiteralPath $sourceBar -Destination $directBar -Force
& python (Join-Path $PSScriptRoot 'audit-direct.py')
if ($LASTEXITCODE -ne 0) { throw 'Generated BAR failed the standalone package audit. Do not install it.' }
Get-FileHash -LiteralPath $directBar -Algorithm SHA256
