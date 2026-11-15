# Boom Bap Mix

One Windows configure builds sixteen VST3s. **Boom Bap Mix** is the three-mode mix plugin. **Boom Bap Scratch** is a separate instrument for cutting a vocal phrase like a turntable. Beside them: Drum Punch, Master Spectrum, Noise, Magnetismus, Bassline, and Sample Synth. The BoomBap suite (Drums, Samples, Low End, Lo-fi, Echo & Space, Loop & Performance), Boom Bap Lab, and Sound Saturator are built from the same configure.

Boom Bap Mix has three processing modes: **DRUM MIX**, **SAMPLE MIX**, and **BASS MIX**. Only the selected mode runs. The other two keep their parameters. Switching modes crossfades and does not change the reported plug-in delay.

This is original processing. It is not a measured clone of a sampler, tape machine, or hardware compressor.

## Build on Windows

Requirements used here: Windows 11 x64, Visual Studio 2022 Build Tools (MSVC 14.44), and the CMake that ships with those tools. JUCE is not on the PATH and is not committed. CMake downloads JUCE **9.0.5** at configure time.

```powershell
.\Scripts\build-windows.ps1
```

That configures `build\windows-x64` with the Visual Studio 2022 x64 generator, builds all sixteen Release VST3s plus their offline test apps, and then builds the Windows installer. Every plugin is published as manufacturer **Landon Reilly**.

The installer is `installer\LandonReillyPlugins-Setup.exe`, also written to `build\windows-x64\installer\LandonReillyPlugins-Setup.exe`. It asks which plugins to install, with all of them selected. Boom Bap Plugin is one choice and installs the six Boom Bap suite plug-ins together. Sound Saturator is its own choice. Every other plug-in is listed on its own. They go to `C:\Program Files\Common Files\VST3`. Inno Setup 6 is installed automatically if the compiler is missing.

The plug-ins from the successful Release build are:

`build\windows-x64\BoomBapMix_artefacts\Release\VST3\Boom Bap Mix.vst3`

`build\windows-x64\BoomBapScratch_artefacts\Release\VST3\Boom Bap Scratch.vst3`

`build\windows-x64\BoomBapDrumPunch_artefacts\Release\VST3\Boom Bap Drum Punch.vst3`

`build\windows-x64\BoomBapSpectrum_artefacts\Release\VST3\Boom Bap Master Spectrum.vst3`

`build\windows-x64\BoomBapNoise_artefacts\Release\VST3\Boom Bap Noise.vst3`

`build\windows-x64\BoomBapMagnetismus_artefacts\Release\VST3\Magnetismus.vst3`

`build\windows-x64\BoomBapBassline_artefacts\Release\VST3\Boom Bap Bassline.vst3`

`build\windows-x64\BoomBapSampleSynth_artefacts\Release\VST3\Boom Bap Sample Synth.vst3`

`build\windows-x64\BoomBapDrums_artefacts\Release\VST3\BoomBap Drums.vst3`

`build\windows-x64\BoomBapSamples_artefacts\Release\VST3\BoomBap Samples.vst3`

`build\windows-x64\BoomBapLowEnd_artefacts\Release\VST3\BoomBap Low End.vst3`

`build\windows-x64\BoomBapLofi_artefacts\Release\VST3\BoomBap Lo-fi.vst3`

`build\windows-x64\BoomBapEcho_artefacts\Release\VST3\BoomBap Echo & Space.vst3`

`build\windows-x64\BoomBapLoop_artefacts\Release\VST3\BoomBap Loop & Performance.vst3`

`build\windows-x64\SoundSaturator_artefacts\Release\VST3\Sound Saturator.vst3`

`COPY_PLUGIN_AFTER_BUILD` is off, so the bundle stays in `build\`. To try it in a host, copy that `.vst3` bundle to:

`C:\Program Files\Common Files\VST3`

## Build on a Mac

Run this on an Apple Silicon Mac. It was not executed on the Windows machine.

```sh
./Scripts/build-macos.sh
```

That configures `build/macos-arm64` with Xcode for arm64, builds the same sixteen Release VST3s and test apps, then builds the Mac installer. Every plugin is published as manufacturer **Landon Reilly**.

The installer is `build/macos-arm64/installer/LandonReillyPlugins.pkg`. It asks which plugins to install, with all of them selected. Boom Bap Plugin is one choice and installs the six Boom Bap Lab plug-ins together. Sound Saturator is its own choice. Every other plug-in is listed on its own. They go to `/Library/Audio/Plug-Ins/VST3`. The package is unsigned.

## Tests

```text
build\windows-x64\BoomBapMixTests_artefacts\Release\BoomBapMixTests.exe
```

The logs from the runs on this machine are in `docs/TEST_MATRIX.md`. Host, Apple Silicon, and signing notes are in `docs/HOST_TEST_REPORT.md`.

Boom Bap Scratch takes MIDI and plays stereo. Point it at a folder of WAV, AIFF, or FLAC files, type the words it finds, match pitch, then cut with the record hand and the crossfader as two separate controls. It does not transcribe speech and it does not ship other people's records.

Boom Bap Drum Punch is one bipolar control. Centre leaves the input untouched. Kick, snare, break, and bus profiles share one stereo gain. There is no look-ahead.

Boom Bap Master Spectrum is a stereo spectrum display. Left is the filled trace, right is the second line, and the pins mark the strongest peaks. Audio stays an exact copy until a listen band is selected. A red wash means that region stays at least 2 dB above the captured shape for about 2 seconds. This is not a certified LUFS or EBU meter.

Boom Bap Noise stacks four seeded layers: dust, hiss, hum, pink, brown, radio, synthesized rain, or a loop you import. All layers off is the input. The same seed matches across block sizes. There are no factory field recordings.

Magnetismus is a circuit-inspired VCA, Flux, and output stage. Flux intensity 0 leaves that stage out. The ten timing steps are log-spaced between the published 7/11 ms and 1,300/4,500 ms ends. It is not a measured Tegeler.

Boom Bap Bassline analyses a loop, writes three takes in six groove families, auditions a sine, triangle, or filtered tone, and exports a Type 0 MIDI file plus a loop WAV. That export is not an MPC keygroup.

Boom Bap Sample Synth fits a clean one-shot with a pitch estimate and eight harmonics, plays that fit from MIDI, and recalls the fit without analysing again. It does not use Basic Pitch or a neural model.

The BoomBap suite is the six plugins from the Cursor `boombap-plugin` repo: Drums, Samples, Low End, Lo-fi, Echo & Space, and Loop & Performance. They keep their own processor code under `Source/Suite`. Sound Saturator is the VCA, Flux, and tape prototype from the Sound-Saturator repo, under `Source/SoundSaturator`. This build produces VST3 only. The saturator's standalone app is not part of it.

## What was not run

There is no Apple Silicon Mac, no Studio One, and no MPC Desktop session on this machine.

- `Scripts/build-macos.sh` builds the arm64 VST3s and `LandonReillyPlugins.pkg`. It was not executed on this machine.
- No arm64 bundle, notarisation, or Developer ID signature exists. The Mac package script does not sign the installer.
- No Studio One or MPC session was opened.

## Layout

`Source/PluginProcessor.*` owns the Mix buses, state, and the mode crossfade. Shared DSP is under `Source/DSP`. The three Mix processors are under `Source/Modes`. Factory presets live in `Source/Parameters/FactoryPresets.cpp`. Scratch is under `Source/Scratch`. The newer plugins are under `Source/DrumPunch`, `Source/Spectrum`, `Source/Noise`, `Source/Magnetismus`, `Source/Bassline`, and `Source/SampleSynth`. Shared pitch and scoring helpers are in `Source/Common/Music.h`. The imported suite is under `Source/Suite`, Boom Bap Lab is under `Source/BoomBapLab`, and Sound Saturator is under `Source/SoundSaturator`. Design notes are in `docs/`.
