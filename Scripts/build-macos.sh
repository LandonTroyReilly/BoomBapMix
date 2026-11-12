#!/bin/sh
# Run this on an Apple Silicon Mac. It is not executed by the Windows build.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cmake -S "$root" -B "$root/build/macos-arm64" -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build "$root/build/macos-arm64" --config Release --parallel --target BoomBapMix_VST3 BoomBapMaster_VST3 BoomBapMixTests BoomBapMasterTests
