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

## Boom Bap Scratch

Runner: `build\windows-x64\BoomBapScratchTests_artefacts\Release\BoomBapScratchTests.exe`

Command result: exit code 0. Mix and Master runners were run again on the same build and also exited 0.

```text
PASS open fader and speed +1 plays the slice from the cue
PASS speed 0 is silent
PASS forward gesture is open on the push and silent on the pull
PASS forward playhead returns to the cue
PASS chirp has two bursts and a gap across the turnaround
PASS a rising tone comes back reversed
PASS baby has energy on both halves
PASS transform pulses follow the fader on one record stroke
PASS YIN plus a constant ratio moves 150 Hz onto 180 Hz
PASS a scratch after the match still bends away from the note
PASS an onset split finds two bursts and does not invent a third
PASS test wav can be written
PASS a temp-folder scan indexes a wav
PASS a typed label is searchable
PASS processBlock does not read the disk
PASS a loaded word scratches from memory
ALL SCRATCH TESTS PASSED
```

Covered: constant-speed playback, a held record, forward, chirp, baby, and transform, pitch match then a bend, onset splitting, folder search, and in-memory playback. Studio One, MPC, and Apple Silicon were not run.

## Boom Bap Harmonics

Runner: `build\windows-x64\BoomBapHarmonicsTests_artefacts\Release\BoomBapHarmonicsTests.exe`

Command result: exit code 0. Mix, Master, and Scratch runners were run again on the same machine and also exited 0.

```text
PASS Empty rack at Quality Off is an exact copy
PASS Mix at 0% matches the delayed dry path at Eco
PASS Symmetric diode on a centred sine is dominated by odd harmonics
PASS Asymmetric diode raises the second harmonic
PASS Nickel and steel transformers differ on a 60 Hz tone at the same drive, and steel strains the low tone more
PASS Bass Protect holds a 50 Hz fundamental within about 0.5 dB while a midrange tone in the same slot is reduced
PASS Top Round lowers an 8 kHz tone more than a 200 Hz tone
PASS Harmonic designer H2 on a sine produces energy at twice the frequency
PASS Transformer-then-triode and triode-then-transformer do not match on a bass-heavy tone
PASS Six driven stages stay finite on silence, a hot sine, and a DC-like bass tone
PASS Rounded & Fat recall restores order, types, and drive
PASS processBlock does not allocate or read the disk
ALL HARMONICS TESTS PASSED
```

Covered: unity at Quality Off, a delayed dry null at Eco, odd and even diode harmonics, nickel versus steel at 60 Hz, bass protect, top round, a labelled second harmonic, stage order, six hot stages, and Rounded & Fat recall. Studio One, MPC, and Apple Silicon were not run. The models are synthetic.

## Boom Bap Drum Punch

Runner: `build\windows-x64\BoomBapDrumPunchTests_artefacts\Release\BoomBapDrumPunchTests.exe`

Command result: exit code 0.

```text
PASS centre punch is an exact copy
PASS positive punch raises the hit
PASS negative punch softens the hit
PASS bus profile moves less than kick
PASS both channels share one gain
ALL DRUM PUNCH TESTS PASSED
```

## Boom Bap Master Spectrum

Runner: `build\windows-x64\BoomBapSpectrumTests_artefacts\Release\BoomBapSpectrumTests.exe`

Command result: exit code 0.

```text
PASS monitor off is an exact copy
PASS 80 Hz energy sits in 60-100, not 1.5-4 kHz
PASS a short 8 kHz tone does not turn a band red
PASS a sustained 8 kHz tone turns a high band red
PASS that 8 kHz tone does not turn 60-100 red
PASS a louder copy of the same tone does not go red
PASS silence does not go red
ALL SPECTRUM TESTS PASSED
```

The reference shape is provisional. Red is a sustained high reading, not a certified LUFS or EBU meter.

## Boom Bap Noise

Runner: `build\windows-x64\BoomBapNoiseTests_artefacts\Release\BoomBapNoiseTests.exe`

Command result: exit code 0.

```text
PASS all layers off is an exact copy
PASS processBlock does not read the disk
PASS the same seed matches across block sizes
PASS a different seed changes the noise
PASS noise stays finite
PASS a hot input ducks the noise
PASS 50 Hz hum is stronger at 50 Hz than at 200 Hz
ALL NOISE TESTS PASSED
```

Dust, hiss, hum, pink, brown, radio, and rain are synthesized. No factory field recording is embedded.

## Magnetismus

Runner: `build\windows-x64\BoomBapMagnetismusTests_artefacts\Release\BoomBapMagnetismusTests.exe`

Command result: exit code 0.

```text
PASS quiet defaults leave a modest sine unchanged
PASS a hot sine above a low threshold is reduced
PASS timing 0 reduces the first 256 samples more than timing 9
PASS nickel and eisen differ on an impulse
PASS program 1 is the nickel snare edge
PASS the nickel program turns flux on
ALL MAGNETISMUS TESTS PASSED
```

The timing steps are log-spaced between the published endpoints. This is not a measured hardware capture.

## Boom Bap Bassline

Runner: `build\windows-x64\BoomBapBasslineTests_artefacts\Release\BoomBapBasslineTests.exe`

Command result: exit code 0.

```text
PASS 110 Hz is pitch class A
PASS kick pocket writes four notes across two bars
PASS those notes are MIDI 45
PASS the same seed writes the same notes
PASS locked notes survive a new seed
PASS processBlock does not read the disk
PASS a MIDI file can be written
PASS the MIDI file contains a note-on
PASS the first note has energy at 110 Hz
ALL BASSLINE TESTS PASSED
```

Export is Type 0 MIDI plus WAV. It is not an MPC keygroup, and no MPC firmware was used.

## Boom Bap Sample Match

Runner: `build\windows-x64\BoomBapSampleMatchTests_artefacts\Release\BoomBapSampleMatchTests.exe`

Command result: exit code 0.

```text
PASS the same key and tempo ranks above a distant one
PASS a temp wav can be written
PASS a folder scan finds the wav
PASS a match that is not auditioning is an exact copy
PASS processBlock does not read the disk
ALL SAMPLE MATCH TESTS PASSED
```

The index stays in memory. Audition resamples pitch and time together. Essentia, CLAP, Rubber Band, and SQLite are not used.

## Boom Bap Sample Synth

Runner: `build\windows-x64\BoomBapSampleSynthTests_artefacts\Release\BoomBapSampleSynthTests.exe`

Command result: exit code 0.

```text
PASS a 220 Hz sine lands within 20 cents
PASS the resynth fundamental is stronger than the third harmonic
PASS a steady note transcribes as one note
PASS a MIDI note at the root produces sound
PASS recall keeps the root without analysing again
ALL SAMPLE SYNTH TESTS PASSED
```

The fit is a pitch estimate plus harmonics. Basic Pitch and neural resynthesis are not used.

Mix, Master, Scratch, and Harmonics were run again on the same machine after these seven and each exited 0. Studio One, MPC, and Apple Silicon were not run.
