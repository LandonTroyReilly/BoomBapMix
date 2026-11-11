# Boom Bap Mix

One VST3 with three processing modes: **DRUM MIX**, **SAMPLE MIX**, and **BASS MIX**. Only the selected mode runs. The other two keep their parameters. Switching modes crossfades and does not change the reported plug-in delay.

This is original processing. It is not a measured clone of a sampler, tape machine, or hardware compressor.

## Build on Windows

Requirements used here: Windows 11 x64, Visual Studio 2022 Build Tools (MSVC 14.44), and the CMake that ships with those tools. JUCE is not on the PATH and is not committed. CMake downloads JUCE **9.0.5** at configure time.

```powershell
.\Scripts\build-windows.ps1
```

That configures `build\windows-x64` with the Visual Studio 2022 x64 generator and builds the Release VST3 plus the offline test app.

The plug-in from the successful Release build is:

`build\windows-x64\BoomBapMix_artefacts\Release\VST3\Boom Bap Mix.vst3`

`COPY_PLUGIN_AFTER_BUILD` is off, so the bundle stays in `build\`. To try it in a host, copy that `.vst3` bundle to:

`C:\Program Files\Common Files\VST3`

## Tests

```text
build\windows-x64\BoomBapMixTests_artefacts\Release\BoomBapMixTests.exe
```

The log from the run on this machine is in `docs/TEST_MATRIX.md`. Host, Apple Silicon, and signing notes are in `docs/HOST_TEST_REPORT.md`.

## What was not run

There is no Apple Silicon Mac and no Studio One on this machine.

- `Scripts/build-macos.sh` is the later Xcode arm64 configure. It was not executed.
- No arm64 bundle, notarisation, or Developer ID signature exists.
- No Studio One session was opened. A later Mac install path is `~/Library/Audio/Plug-Ins/VST3`.

## Layout

`Source/PluginProcessor.*` owns the buses, state, and the mode crossfade. Shared DSP is under `Source/DSP`. The three processors are under `Source/Modes`. Factory presets live in `Source/Parameters/FactoryPresets.cpp` (16 drum, 43 sample, 37 bass). Design notes are in `docs/`.
