param([Parameter(Mandatory=$true)][string]$LibobsDir)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
cmake -S . -B build -G Ninja "-Dlibobs_DIR=$LibobsDir" -DCMAKE_BUILD_TYPE=Release
if($LASTEXITCODE){throw 'Configure failed'}
cmake --build build
if($LASTEXITCODE){throw 'Build failed'}
cmake --install build --prefix "$PWD/stage"
if($LASTEXITCODE){throw 'Staging failed'}
