param([string]$Image = 'bili10-host-tests:qt5')
$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
# Uses the Qt 4.8.6 grammar, hosted on Qt5 Core only for strings/containers.
# The checker does not instantiate Cascades controls or prove phone playback.
& docker run --rm --mount "type=bind,source=$projectRoot,target=/src,readonly" $Image sh -c 'cmake -S /src/tools/qt4-qml-parser -B /tmp/qml4 && cmake --build /tmp/qml4 -j2 && ctest --test-dir /tmp/qml4 --output-on-failure'
if ($LASTEXITCODE -ne 0) { throw 'Qt 4.8 QML grammar check failed. Do not package this version.' }
