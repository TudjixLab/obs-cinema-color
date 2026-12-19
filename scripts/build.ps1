param(
    [Parameter(Mandatory=$true)]
    [string]$ObsSourceDir,

    [Parameter(Mandatory=$true)]
    [string]$ObsBuildDir,

    [Parameter(Mandatory=$true)]
    [string]$ObsDepsDir,

    [Parameter(Mandatory=$true)]
    [string]$Qt6Dir,

    [string]$CMake = "cmake"
)

$ErrorActionPreference = "Stop"

$ObsSourceDir = $ObsSourceDir.Replace('\','/')
$ObsBuildDir = $ObsBuildDir.Replace('\','/')
$ObsDepsDir = $ObsDepsDir.Replace('\','/')
$Qt6Dir = $Qt6Dir.Replace('\','/')

$Source = (Split-Path $PSScriptRoot -Parent).Replace('\','/')
$Build = "$Source/build-native"
$Pthreads = "$ObsBuildDir/deps/w32-pthreads"
$Prefixes = "$ObsDepsDir;$ObsBuildDir;$Pthreads"

& $CMake --fresh `
    -S $Source `
    -B $Build `
    -G Ninja `
    "-DCMAKE_BUILD_TYPE=RelWithDebInfo" `
    "-Dlibobs_DIR:PATH=$ObsBuildDir/libobs" `
    "-Dw32-pthreads_DIR:PATH=$Pthreads" `
    "-DCMAKE_PREFIX_PATH:STRING=$Prefixes" `
    "-DCMAKE_MODULE_PATH:STRING=$ObsSourceDir/cmake/finders" `
    "-DSIMDe_INCLUDE_DIR:PATH=$ObsDepsDir/include" `
    "-DQt6_DIR:PATH=$Qt6Dir"

if ($LASTEXITCODE -ne 0) {
    throw "Configuration failed"
}

& $CMake --build $Build --config RelWithDebInfo

if ($LASTEXITCODE -ne 0) {
    throw "Build failed"
}

& $CMake --install $Build --prefix "$Source/out"

if ($LASTEXITCODE -ne 0) {
    throw "Staging failed"
}

Write-Host "BUILD COMPLETE" -ForegroundColor Green