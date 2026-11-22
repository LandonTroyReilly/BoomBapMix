# Suite inventory

Audited from the tree on 21 November 2026. Repository `https://github.com/LandonTroyReilly/BoomBapMix.git`, branch `main`, commit `ee70c56` at the start of this change. Framework is JUCE **9.0.5**, fetched by CMake, C++20, VST3 only. Manufacturer code `LnRy`. Suite version for this build is **1.1.1**.

`products.json` is the machine-readable list. Effect plugin codes below are unchanged. Transformer uses a new code, `Trn1`.

## Effects that stay in the installer

| Product | Code | Bundle | Target | UI |
| --- | --- | --- | --- | --- |
| BoomBap Mix | BbMx | com.boombapstudio.boombapmix | BoomBapMix | Full three-mode panel |
| BoomBap Drum Punch | BbDp | com.boombapstudio.drumpunch | BoomBapDrumPunch | One musical punch control plus small trims |
| BoomBap Master Spectrum | BbSp | com.boombapstudio.masterspectrum | BoomBapSpectrum | Analyzer |
| BoomBap Noise | BbNz | com.boombapstudio.noise | BoomBapNoise | Four layers |
| BoomBap Magnetismus | BbMg | com.boombapstudio.magnetismus | BoomBapMagnetismus | Full dynamics panel |
| BoomBap Transformer | Trn1 | com.boombapstudio.transformer | Transformer | Full signal-path bench |
| BoomBap Drums | BbDr | com.boombap.drums | BoomBapDrums | Shared suite panel |
| BoomBap Samples | BbSa | com.boombap.samples | BoomBapSamples | Shared suite panel |
| BoomBap Low End | BbLe | com.boombap.lowend | BoomBapLowEnd | Shared suite panel |
| BoomBap Lo-fi | BbLf | com.boombap.lofi | BoomBapLofi | Shared suite panel |
| BoomBap Echo & Space | BbEs | com.boombap.echo | BoomBapEcho | Shared suite panel |
| BoomBap Loop & Performance | BbLp | com.boombap.loop | BoomBapLoop | Shared suite panel |
| BoomBap Lab | BbLb | com.boombapstudio.boombaplab | BoomBapLab | Full repair panel |
| BoomBap Sound Saturator | Ss01 | com.soundsaturator.prototype | SoundSaturator | Full chain panel |

Noise is an insert. It does not emit MIDI and it is not an instrument.

## Instruments removed from the repository

Boom Bap Scratch (`BbSc`), Boom Bap Bassline (`BbBl`), and Boom Bap Sample Synth (`BbSy`) are deleted from the source tree. Those codes stay reserved. The uninstall script removes the installed bundles. See `docs/retired-instruments.md`.

## Phase 0 decisions

- VST3 only. No AU target exists in this tree.
- macOS arm64 and Windows x64 remain the two package targets.
- Safe default audio for Transformer is Direct quality, zero reported latency, and every colour stage off. Studio and High oversample without changing latency when a stage is switched inside that quality.
- No TK Audio unit was connected. Every Transformer stage is labelled manufacturer-guided or creative. See `docs/transformer-evidence.md`.
- The illustrated system replaces the old midnight-copper chassis. Text is ink on paper. Clip and error red stays separate from the coral decoration.
- Update checks read public GitHub Releases for `LandonTroyReilly/BoomBapMix`. They do not run on the audio thread.
