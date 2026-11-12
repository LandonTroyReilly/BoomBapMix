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
| Apple Silicon / arm64 bundle | Not run. `Scripts/build-macos.sh` was not executed. |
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
