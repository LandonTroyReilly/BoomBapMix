$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$cmake = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if (-not (Test-Path $cmake)) { throw "CMake from Visual Studio Build Tools was not found." }
& $cmake -S $root -B "$root\build\windows-x64" -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $cmake --build "$root\build\windows-x64" --config Release --parallel --target BoomBapMix_VST3 BoomBapMaster_VST3 BoomBapScratch_VST3 BoomBapHarmonics_VST3 BoomBapDrumPunch_VST3 BoomBapSpectrum_VST3 BoomBapNoise_VST3 BoomBapMagnetismus_VST3 BoomBapBassline_VST3 BoomBapSampleMatch_VST3 BoomBapSampleSynth_VST3 BoomBapDrums_VST3 BoomBapSamples_VST3 BoomBapLowEnd_VST3 BoomBapLofi_VST3 BoomBapEcho_VST3 BoomBapLoop_VST3 SoundSaturator_VST3 BoomBapMixTests BoomBapMasterTests BoomBapScratchTests BoomBapHarmonicsTests BoomBapDrumPunchTests BoomBapSpectrumTests BoomBapNoiseTests BoomBapMagnetismusTests BoomBapBasslineTests BoomBapSampleMatchTests BoomBapSampleSynthTests RenderCheck SoundSaturatorTests
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$bundles = @(
    "BoomBapMix_artefacts\Release\VST3\Boom Bap Mix.vst3",
    "BoomBapMaster_artefacts\Release\VST3\Boom Bap Master.vst3",
    "BoomBapScratch_artefacts\Release\VST3\Boom Bap Scratch.vst3",
    "BoomBapHarmonics_artefacts\Release\VST3\Boom Bap Harmonics.vst3",
    "BoomBapDrumPunch_artefacts\Release\VST3\Boom Bap Drum Punch.vst3",
    "BoomBapSpectrum_artefacts\Release\VST3\Boom Bap Master Spectrum.vst3",
    "BoomBapNoise_artefacts\Release\VST3\Boom Bap Noise.vst3",
    "BoomBapMagnetismus_artefacts\Release\VST3\Magnetismus.vst3",
    "BoomBapBassline_artefacts\Release\VST3\Boom Bap Bassline.vst3",
    "BoomBapSampleMatch_artefacts\Release\VST3\Boom Bap Sample Match.vst3",
    "BoomBapSampleSynth_artefacts\Release\VST3\Boom Bap Sample Synth.vst3",
    "BoomBapDrums_artefacts\Release\VST3\BoomBap Drums.vst3",
    "BoomBapSamples_artefacts\Release\VST3\BoomBap Samples.vst3",
    "BoomBapLowEnd_artefacts\Release\VST3\BoomBap Low End.vst3",
    "BoomBapLofi_artefacts\Release\VST3\BoomBap Lo-fi.vst3",
    "BoomBapEcho_artefacts\Release\VST3\BoomBap Echo & Space.vst3",
    "BoomBapLoop_artefacts\Release\VST3\BoomBap Loop & Performance.vst3",
    "SoundSaturator_artefacts\Release\VST3\Sound Saturator.vst3"
)
foreach ($bundle in $bundles) {
    $path = Join-Path "$root\build\windows-x64" $bundle
    if (-not (Test-Path $path)) { throw "Missing plugin bundle: $path" }
}

function Find-Iscc {
    $candidates = @(
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
        "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
    )
    $found = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if ($found) { return $found }
    $command = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }
    return $null
}
$iscc = Find-Iscc
if (-not $iscc) {
    winget install --id JRSoftware.InnoSetup -e --accept-source-agreements --accept-package-agreements
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $iscc = Find-Iscc
}
if (-not $iscc) { throw "Inno Setup compiler was not found after install." }
& $iscc "$root\installer\LandonReillyPlugins.iss"
exit $LASTEXITCODE
