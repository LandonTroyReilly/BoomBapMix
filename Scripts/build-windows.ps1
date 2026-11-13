$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$cmake = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if (-not (Test-Path $cmake)) { throw "CMake from Visual Studio Build Tools was not found." }
& $cmake -S $root -B "$root\build\windows-x64" -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $cmake --build "$root\build\windows-x64" --config Release --parallel --target BoomBapMix_VST3 BoomBapMaster_VST3 BoomBapScratch_VST3 BoomBapHarmonics_VST3 BoomBapDrumPunch_VST3 BoomBapSpectrum_VST3 BoomBapNoise_VST3 BoomBapMagnetismus_VST3 BoomBapBassline_VST3 BoomBapSampleMatch_VST3 BoomBapSampleSynth_VST3 BoomBapMixTests BoomBapMasterTests BoomBapScratchTests BoomBapHarmonicsTests BoomBapDrumPunchTests BoomBapSpectrumTests BoomBapNoiseTests BoomBapMagnetismusTests BoomBapBasslineTests BoomBapSampleMatchTests BoomBapSampleSynthTests
exit $LASTEXITCODE
