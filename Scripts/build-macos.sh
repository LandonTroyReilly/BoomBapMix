#!/bin/sh
# Run this on an Apple Silicon Mac. It is not executed by the Windows build.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cmake -S "$root" -B "$root/build/macos-arm64" -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build "$root/build/macos-arm64" --config Release --parallel --target BoomBapMix_VST3 BoomBapMaster_VST3 BoomBapScratch_VST3 BoomBapHarmonics_VST3 BoomBapDrumPunch_VST3 BoomBapSpectrum_VST3 BoomBapNoise_VST3 BoomBapMagnetismus_VST3 BoomBapBassline_VST3 BoomBapSampleMatch_VST3 BoomBapSampleSynth_VST3 BoomBapDrums_VST3 BoomBapSamples_VST3 BoomBapLowEnd_VST3 BoomBapLofi_VST3 BoomBapEcho_VST3 BoomBapLoop_VST3 SoundSaturator_VST3 BoomBapMixTests BoomBapMasterTests BoomBapScratchTests BoomBapHarmonicsTests BoomBapDrumPunchTests BoomBapSpectrumTests BoomBapNoiseTests BoomBapMagnetismusTests BoomBapBasslineTests BoomBapSampleMatchTests BoomBapSampleSynthTests RenderCheck SoundSaturatorTests
"$root/Scripts/package-macos.sh"
