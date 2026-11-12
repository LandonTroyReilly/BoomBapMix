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

## Boom Bap Master

Runner: `build\windows-x64\BoomBapMasterTests_artefacts\Release\BoomBapMasterTests.exe`

Command result: exit code 0, after the Mix runner above also exited 0.

```text
PASS seven factory presets
PASS preset names are unique
PASS stereo input and no sidechain
PASS stereo output only
PASS no midi input
PASS mono is rejected
PASS stereo is the supported layout
PASS silence stays silent
PASS unity bypass nulls a delayed copy
PASS global bypass nulls the same delay
PASS glue at unity ratio stays a delayed copy
PASS flat mid side trim stays a delayed copy
PASS corrective low shelf lifts bass more than 4 kHz
PASS tonal bell cuts 250 Hz more than 4 kHz
PASS tonal low shelf lifts 40 Hz more than 4 kHz
PASS glue reports gain reduction
PASS glue lowers a hot sine
PASS classic limiter holds a hot peak to the ceiling
PASS classic limiter reports gain reduction
PASS unguarded true-peak estimate sits above the sample peak
PASS true-peak guard pulls an intersample tone down
PASS true-peak guard reports its own reduction
PASS multiband recombination stays near unity
PASS 90s punch low shelf is +0.5 dB
PASS 90s punch bell is -0.5 dB
PASS 90s punch bell sits at 250 Hz
PASS 90s punch bell Q is 0.7
PASS 90s punch glue is on
PASS 90s punch glue ratio is 2
PASS 90s punch glue attack is 30 ms
PASS 90s punch glue release is 100 ms
PASS 90s punch detector high-pass is 80 Hz
PASS 90s punch limiter is on
PASS 90s punch lookahead is 1.5 ms
PASS 90s punch limiter release is 100 ms
PASS 90s punch ceiling is -0.3 dBFS
PASS 90s punch leaves other stages off
PASS 90s punch program name
PASS 90s punch state recalls the low shelf
PASS 90s punch state recalls the ceiling
ALL MASTER TESTS PASSED
```

Covered: unity and stage bypass null, corrective and tonal EQ direction, glue gain reduction, a classic ceiling on a hot peak, the true-peak guard on an intersample tone, multiband recombination near unity, silence with no sidechain, and '90s Punch recall. Studio One 7 and Apple Silicon were not run.
