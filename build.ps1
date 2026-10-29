# Builds AutoPart and puts the Qt runtime beside it. -Clean starts from an empty build folder.
param([switch]$Clean, [string]$Qt = $(if ($env:QTDIR) { $env:QTDIR } else { 'C:\Qt\6.8.3\msvc2022_64' }))
$ErrorActionPreference = 'Stop'

$build = Join-Path $PSScriptRoot 'build'
$installer = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
$studio = & "$installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath

if (-not $studio) { throw 'Visual Studio with the C++ desktop workload was not found.' }
if (-not (Test-Path "$Qt\bin\Qt6Widgets.dll")) { throw "Qt 6 was not found at $Qt. Pass -Qt <path> or set QTDIR." }

# vcvars64.bat looks for vswhere on PATH.
$env:PATH = "$installer;$env:PATH"
cmd /c "`"$studio\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($Matches[1])" -Value $Matches[2] }
}

$tools = "$studio\Common7\IDE\CommonExtensions\Microsoft\CMake"
$cmake = "$tools\CMake\bin\cmake.exe"

if ($Clean -and (Test-Path $build)) { Remove-Item -Recurse -Force $build }

if (-not (Test-Path "$build\CMakeCache.txt")) {
    & $cmake --preset windows -S $PSScriptRoot "-DCMAKE_MAKE_PROGRAM=$tools\Ninja\ninja.exe" "-DCMAKE_PREFIX_PATH=$Qt"
    if ($LASTEXITCODE) { throw 'CMake configure failed.' }
}

& $cmake --build $build --parallel
if ($LASTEXITCODE) { throw 'Build failed.' }

& "$Qt\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw "$build\autopart.exe" | Out-Null
if ($LASTEXITCODE) { throw 'windeployqt failed.' }

Write-Host "Built $build\autopart.exe"
