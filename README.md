# Boom Bap Effects

Suite **1.1.8**. Nine effect VST3s.

- Windows x64: [BoomBapEffects-1.1.8-Windows-x64.exe](https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.1.8/BoomBapEffects-1.1.8-Windows-x64.exe)
- Mac, Apple Silicon: [BoomBapEffects-1.1.8-macOS.pkg](https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.1.8/BoomBapEffects-1.1.8-macOS.pkg)

## macOS will block the installer

The package and the plugins are not signed with an official Apple certificate. Security will block them.

On a Mac, open System Settings, then Privacy & Security. Allow applications from unidentified developers, or choose Open Anyway. You can also right-click the installer and choose Open. The same prompt can appear the first time a host loads a plugin.

## Windows may ask before the installer runs

The Windows installer is not signed. SmartScreen may warn the first time you open it. Choose More info, then Run anyway.

## What this is

I've been making beats for 25 years. Over the last five years I've been looking for the perfect hardware chain. What this suite is trying to achieve is that 90s analog style: the warmth, the classic console saturation, and the tape feel, from before the clean, crisp digital chain. A rounded top, a little weight down low, and still clear.

I found models of the units I wanted, and measurements published for them, and built the plugins from that. BoomBap Sound Saturator is the master. The other eight are there to help it.

## BoomBap Sound Saturator

This is the plugin I use on the master. It puts the chain in one place: glue compression, magnetic flux, a transformer, and tape. The transformer sits in front of a light tape, so the top rounds off and the low end gets a small bump, and the beat stays clear.

A new instance opens on **Boom Bap Glue**. That preset is slow glue, the transformer ahead of the tape, tape drive at 2 and tape body at 0.5. The other factory presets are heavier or lighter versions of the same idea, from a dusty 90s master through to cleaner iron and air. Saved projects keep the knobs where you left them. Choosing a preset in the plugin is what loads a factory setting.

<img src="Images/BoomBap%20Sound%20Saturator.png" alt="BoomBap Sound Saturator" width="640">

## The other plugins

These assist the Saturator. Each one is its own VST3. The pictures below are the faces in this package.

### BoomBap Mix

The channel plugin. It has three modes, Drum Mix, Sample Mix, and Bass Mix. Only the selected mode runs. The other two keep their settings. Switching modes crossfades and does not change the reported plug-in delay.

<img src="Images/BoomBap%20Mix.png" alt="BoomBap Mix" width="640">

### BoomBap Transformer

The stereo colour stage laid out like the TK Audio Transformer: drive, gain, saturation and even harmonics, a germanium stage, blend, and Class A with a high band. The low bump eases off as the drive goes up. Direct quality is a true bypass until a stage is on.

<img src="Images/BoomBap%20Transformer.png" alt="BoomBap Transformer" width="640">

### BoomBap Magnetismus

The Tegeler Magnetismus 2 path: compressor, then the flux rounder (Nickel, Kobalt, or Eisen), then one output transformer. Timing steps run from the short pair to the long pair.

<img src="Images/BoomBap%20Magnetismus.png" alt="BoomBap Magnetismus" width="640">

### BoomBap Low End

The 90s filter for bass and samples. The presets split weight the way those records did, including the low-end-theory style cuts, without pushing the signal into distortion.

<img src="Images/BoomBap%20Low-End.png" alt="BoomBap Low End" width="640">

### BoomBap Lo-fi

The sample-rate, bit, cassette, wow, flutter, dust, and hiss stage for a worn copy of a loop.

<img src="Images/BoomBap%20Lo-Fi.png" alt="BoomBap Lo-fi" width="640">

### BoomBap Echo & Space

The slap, room, plate, and spring around the beat.

<img src="Images/BoomBap%20Echo%20%26%20Space.png" alt="BoomBap Echo and Space" width="640">

### BoomBap Noise

Four generated layers: dust, hiss, hum, pink, brown, radio, rain, vinyl, tape, room, and storm. They loop on their own. All layers off is the input.

<img src="Images/BoomBap%20Noise.png" alt="BoomBap Noise" width="640">

### BoomBap Master Spectrum

The stereo spectrum. Left is the filled trace, right is the second line. Audio stays a copy until a listen band is selected. A red wash means that region stays at least 2 dB above the captured shape for about 2 seconds. This is a picture of the mix, not a certified loudness meter.

<img src="Images/BoomBap%20Spectrum.png" alt="BoomBap Master Spectrum" width="640">

If you use them and something is off, post it on GitHub: https://github.com/LandonTroyReilly/BoomBapMix/issues

Boom Bap Scratch, Boom Bap Bassline, and Boom Bap Sample Synth are removed from this repository. `Scripts/Uninstall-BoomBap-Effects.command` deletes their installed bundles. See `docs/retired-instruments.md` and `docs/suite-inventory.md`.

## Build on Windows

Requirements used here: Windows 11 x64, Visual Studio 2022 Build Tools (MSVC 14.44), and the CMake that ships with those tools. JUCE is not on the PATH and is not committed. CMake downloads JUCE **9.0.5** at configure time.

```powershell
.\Scripts\build-windows.ps1
```

That configures `build\windows-x64` with the Visual Studio 2022 x64 generator, builds the nine Release effect VST3s plus their offline test apps, and then builds the Windows installer. Every plugin is published as manufacturer **Landon Reilly**.

The published installer is [BoomBapEffects-1.1.8-Windows-x64.exe](https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.1.8/BoomBapEffects-1.1.8-Windows-x64.exe). A local build writes that same file to `installer\BoomBapEffects-1.1.8-Windows-x64.exe` and `build\windows-x64\installer\BoomBapEffects-1.1.8-Windows-x64.exe`. It asks which plugins to install, with all of them selected. BoomBap Plugin is one choice and installs BoomBap Low End, Lo-fi, and Echo & Space together. BoomBap Sound Saturator is its own choice. Every other plug-in is listed on its own. They go to `C:\Program Files\Common Files\VST3`. An upgrade removes the retired bundles named in `docs/retired-instruments.md`. Inno Setup 6 is installed automatically if the compiler is missing.

The plug-ins from the successful Release build are:

`build\windows-x64\BoomBapMix_artefacts\Release\VST3\BoomBap Mix.vst3`

`build\windows-x64\BoomBapSpectrum_artefacts\Release\VST3\BoomBap Master Spectrum.vst3`

`build\windows-x64\BoomBapNoise_artefacts\Release\VST3\BoomBap Noise.vst3`

`build\windows-x64\BoomBapMagnetismus_artefacts\Release\VST3\BoomBap Magnetismus.vst3`

`build\windows-x64\Transformer_artefacts\Release\VST3\BoomBap Transformer.vst3`

`build\windows-x64\BoomBapLowEnd_artefacts\Release\VST3\BoomBap Low End.vst3`

`build\windows-x64\BoomBapLofi_artefacts\Release\VST3\BoomBap Lo-fi.vst3`

`build\windows-x64\BoomBapEcho_artefacts\Release\VST3\BoomBap Echo & Space.vst3`

`build\windows-x64\SoundSaturator_artefacts\Release\VST3\BoomBap Sound Saturator.vst3`

`COPY_PLUGIN_AFTER_BUILD` is off, so the bundle stays in `build\`. To try it in a host, copy that `.vst3` bundle to:

`C:\Program Files\Common Files\VST3`

## Build on a Mac

Run this on an Apple Silicon Mac. It was not executed on the Windows machine.

```sh
./Scripts/build-macos.sh
```

That configures `build/macos-arm64` with Xcode for arm64, builds the same nine Release effect VST3s and test apps, then builds the Mac installer. Every plugin is published as manufacturer **Landon Reilly**.

The published installer is [BoomBapEffects-1.1.8-macOS.pkg](https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.1.8/BoomBapEffects-1.1.8-macOS.pkg). A local build writes it to `build/macos-arm64/installer/BoomBapEffects-1.1.8-macOS.pkg`. It asks which plugins to install, with all of them selected. BoomBap Plugin is one choice and installs BoomBap Low End, Lo-fi, and Echo & Space together. BoomBap Sound Saturator is its own choice. Every other plug-in is listed on its own. They go to `/Library/Audio/Plug-Ins/VST3`. The package is unsigned. macOS will block it until you allow applications from unidentified developers, or choose Open Anyway, under Privacy & Security.

## Tests

```text
build\windows-x64\BoomBapMixTests_artefacts\Release\BoomBapMixTests.exe
```

The logs from the runs on this machine are in `docs/TEST_MATRIX.md`. Host, Apple Silicon, and signing notes are in `docs/HOST_TEST_REPORT.md`.

Transformer is a stereo colour effect. Direct quality is a true bypass until a stage is engaged. It is a manufacturer-guided topology, not a measured TK Audio clone. See `docs/transformer-evidence.md`.

Boom Bap Master Spectrum is a stereo spectrum display. Left is the filled trace, right is the second line, and the pins mark the strongest peaks. Audio stays an exact copy until a listen band is selected. A red wash means that region stays at least 2 dB above the captured shape for about 2 seconds. This is not a certified LUFS or EBU meter.

Boom Bap Noise stacks four seeded layers: dust, hiss, hum, pink, brown, radio, rain, vinyl, tape, room and storm. All of them are generated and loop on their own. All layers off is the input. The same seed matches across block sizes.

Magnetismus is a circuit-inspired VCA, Flux, and output stage. Flux intensity 0 leaves that stage out. The ten timing steps are log-spaced between the published 7/11 ms and 1,300/4,500 ms ends. It is not a measured Tegeler.

The BoomBap suite plugins that remain from the Cursor `boombap-plugin` repo are Low End, Lo-fi, and Echo & Space. They keep their own processor code under `Source/Suite`. Sound Saturator is the VCA, Flux, and tape prototype from the Sound-Saturator repo, under `Source/SoundSaturator`. This build produces VST3 only. The saturator's standalone app is not part of it.

## What was not run

An arm64 check build compiled Transformer, Mix, the shared suite editor, and Sound Saturator, and the Transformer and update tests passed. The full `Scripts/build-macos.sh` package was not produced.

- No Developer ID signature or notarisation. The Mac package script does not sign the installer.
- No Studio One or MPC session was opened.

## Layout

`Source/PluginProcessor.*` owns the Mix buses, state, and the mode crossfade. Shared DSP is under `Source/DSP`. The three Mix processors are under `Source/Modes`. Factory presets live in `Source/Parameters/FactoryPresets.cpp`. Transformer is under `Source/Transformer`. The update client is under `Source/Shared/Updates`. The newer plugins are under `Source/Spectrum`, `Source/Noise`, and `Source/Magnetismus`. Shared pitch and scoring helpers are in `Source/Common/Music.h`. The imported suite is under `Source/Suite`, and BoomBap Sound Saturator is under `Source/SoundSaturator`. Design notes are in `docs/`.
