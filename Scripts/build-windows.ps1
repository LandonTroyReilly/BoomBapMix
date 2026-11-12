$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$cmake = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if (-not (Test-Path $cmake)) { throw "CMake from Visual Studio Build Tools was not found." }
& $cmake -S $root -B "$root\build\windows-x64" -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $cmake --build "$root\build\windows-x64" --config Release --parallel --target BoomBapMix_VST3 BoomBapMaster_VST3 BoomBapMixTests BoomBapMasterTests
exit $LASTEXITCODE
