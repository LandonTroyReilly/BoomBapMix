# Host test report

Date: 2026-11-11. Machine: Windows 11 x64 (build 26200). Compiler: MSVC 19.44.35229.0 via Visual Studio 2022 Build Tools. Windows SDK 10.0.26100.0. Generator: Visual Studio 17 2022, x64, Release. JUCE tag 9.0.5, fetched at configure time.

## Windows build

Result: **passed**.

VST3 bundle:

`build\windows-x64\BoomBapMix_artefacts\Release\VST3\Boom Bap Mix.vst3`

The binary inside the bundle is `Contents\x86_64-win\Boom Bap Mix.vst3`. `moduleinfo.json` was written by the JUCE VST3 helper.

Offline DSP tests: **passed**, exit code 0. Log in `docs/TEST_MATRIX.md`.

The bundle was not copied into `C:\Program Files\Common Files\VST3`. No DAW loaded it.

## Not run

| Check | Result |
| --- | --- |
| Studio One session | Not run. Studio One is not installed on this machine. |
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` builds the arm64 VST3s and the selectable installer. It was not executed on this machine. |
| Notarisation or Developer ID signing | Not run. |
| pluginval | Not run. |
| Retina screenshot of the editor | Not run. |

Do not treat this report as a host certification or a universal binary.

## Boom Bap Master

Date: 2026-11-12. Same machine, compiler, SDK, generator, and JUCE tag as the Mix build above.

Result: **passed**. One configure produced both VST3s. Mix sources were not edited.

VST3 bundle:

`build\windows-x64\BoomBapMaster_artefacts\Release\VST3\Boom Bap Master.vst3`

Offline Master DSP tests: **passed**, exit code 0. The existing Mix tests were run again and still passed. Both logs are in `docs/TEST_MATRIX.md`.

| Check | Result |
| --- | --- |
| Studio One 7 session | Not run. Studio One is not installed on this machine. |
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` lists both plugins and was not executed. |
| Notarisation or Developer ID signing | Not run. |

The Master loudness readout is a working guide, not a certified EBU meter. Sampler, console, and tape are original models, not measured clones.

## Boom Bap Scratch

Date: 2026-11-12. Same machine, compiler, SDK, generator, and JUCE tag as the Mix build above.

Result: **passed**. One configure produced Mix, Master, and Scratch. Mix and Master sources were not edited.

VST3 bundle:

`build\windows-x64\BoomBapScratch_artefacts\Release\VST3\Boom Bap Scratch.vst3`

Offline Scratch tests: **passed**, exit code 0. Mix and Master tests were run again and still passed. The log is in `docs/TEST_MATRIX.md`.

| Check | Result |
| --- | --- |
| Studio One session | Not run. Studio One is not installed on this machine. |
| MPC Desktop session | Not run. |
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` lists all four plugins and was not executed. |
| Notarisation or Developer ID signing | Not run. |

The scratch engine moves a playhead and cuts a crossfader. It does not fake the motion with a pitch LFO. Word search uses typed labels. [Ahh Yeah.wav by BaDoink](https://freesound.org/people/BaDoink/sounds/560404/) is CC0, but it was not embedded because it was not auditioned in this session.

## Boom Bap Harmonics

Date: 2026-11-12. Same machine, compiler, SDK, generator, and JUCE tag as the Mix build above.

Result: **passed**. One configure produced Mix, Master, Scratch, and Harmonics. Mix, Master, and Scratch sources were not edited.

VST3 bundle:

`build\windows-x64\BoomBapHarmonics_artefacts\Release\VST3\Boom Bap Harmonics.vst3`

Offline Harmonics tests: **passed**, exit code 0. Mix, Master, and Scratch tests were run again and still passed. The log is in `docs/TEST_MATRIX.md`.

| Check | Result |
| --- | --- |
| Studio One session | Not run. Studio One is not installed on this machine. |
| MPC Desktop session | Not run. |
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` lists all four plugins and was not executed. |
| Notarisation or Developer ID signing | Not run. |

The stages are synthetic. Nickel and steel share one flux equation and differ by knee. There is no measured transformer, tape deck, or valve in this build. The even/odd figure is a balance guide, not an IMD analyser. Harmonic labels match a single sine; loops also intermodulate. Provisional scale: −18 dBFS RMS ≈ +4 dBu.

## Seven more plugins

Date: 2026-11-13. Same machine, compiler, SDK, generator, and JUCE tag.

Result: **passed**. One configure produced Mix, Master, Scratch, Harmonics, Drum Punch, Master Spectrum, Noise, Magnetismus, Bassline, Sample Match, and Sample Synth. Mix, Master, Scratch, and Harmonics sources were not edited.

Release bundles:

`build\windows-x64\BoomBapDrumPunch_artefacts\Release\VST3\Boom Bap Drum Punch.vst3`

`build\windows-x64\BoomBapSpectrum_artefacts\Release\VST3\Boom Bap Master Spectrum.vst3`

`build\windows-x64\BoomBapNoise_artefacts\Release\VST3\Boom Bap Noise.vst3`

`build\windows-x64\BoomBapMagnetismus_artefacts\Release\VST3\Magnetismus.vst3`

`build\windows-x64\BoomBapBassline_artefacts\Release\VST3\Boom Bap Bassline.vst3`

`build\windows-x64\BoomBapSampleMatch_artefacts\Release\VST3\Boom Bap Sample Match.vst3`

`build\windows-x64\BoomBapSampleSynth_artefacts\Release\VST3\Boom Bap Sample Synth.vst3`

Offline tests for all seven, then Mix, Master, Scratch, and Harmonics again: **passed**, exit code 0. The log is in `docs/TEST_MATRIX.md`.

| Check | Result |
| --- | --- |
| Studio One session | Not run. Studio One is not installed on this machine. |
| MPC Desktop session | Not run. |
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` lists all eleven plugins and was not executed. |
| Notarisation or Developer ID signing | Not run. |

Drum Punch is causal and linked stereo. Spectrum is a provisional shape meter, not a certified loudness meter. Noise is seeded and synthesized, with no factory field recordings. Magnetismus follows the published timing ends and is not a measured unit. Bassline export is a Type 0 MIDI file plus WAV, not an MPC keygroup. Sample Match resamples pitch and time together and keeps its index in memory. Sample Synth is a harmonic fit, not a neural model.
