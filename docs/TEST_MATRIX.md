# Test matrix

Runner: `build\windows-x64\BoomBapMixTests_artefacts\Release\BoomBapMixTests.exe`

Host: Windows 11 x64, MSVC 19.44.35229.0, built Release after the compile fixes for Magnetic Dynamics followers, parameter IDs, and the rhythm-step mask.

Command result: exit code 0.

```text
PASS crossover sum stays near unity magnitude
PASS compressor reports gain reduction
PASS compressor lowers a hot sine
PASS flux intensity 0 at unity drive is neutral
PASS tape and transformer transfers differ
PASS plate reverb is finite and audible
PASS delay feedback stays bounded
PASS bypass at zero latency matches the input
PASS non-finite input does not escape
PASS silence stays silent in the default drum mode
PASS factory preset counts
PASS preset names are unique inside each mode
COUNTS drum 16 sample 43 bass 37
PASS drum state survives reload
PASS sample state survives reload
PASS bass state survives reload
PASS selected mode survives reload
PASS a real sidechain ducks the bass
PASS silent sidechain is reported disconnected
PASS a 300 Hz box cut drops that band more than 2 kHz
PASS smile wet is not a copy of dry
PASS raising sample Q changes the low-pass
PASS a bass kick-note cut drops that frequency more than 400 Hz
PASS sample duck stays at unity with a silent sidechain
PASS silent sample sidechain is reported disconnected
ALL TESTS PASSED
```

Covered:

- Linkwitz–Riley magnitude sum near unity.
- Compressor gain reduction moves the right way and a hot sine gets quieter.
- Flux intensity 0 at unity drive is neutral.
- Tape and transformer transfers are not the same curve.
- Plate reverb stays finite and produces energy. Dub delay feedback stays bounded.
- Bypass at zero latency matches the input. NaN and Inf do not leave the processor. Default drum silence stays silent.
- Preset counts are 16 / 43 / 37 and names are unique inside each mode.
- A three-mode state round-trip keeps drum, sample, bass, and the selected mode.
- A real sidechain ducks the bass. A silent sidechain is reported disconnected.

Not covered here: a DAW session, Apple Silicon, pluginval, and CPU load inside a host. See `docs/HOST_TEST_REPORT.md`.
