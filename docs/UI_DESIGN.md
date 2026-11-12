# UI design

The editor is a custom vector LookAndFeel. It is not the JUCE generic editor and it does not draw a hardware faceplate.

Tokens:

| Token | RGB |
| --- | --- |
| Background | `#101316` |
| Panel | `#1B2025` |
| Raised | `#252B31` |
| Border | `#343A41` |
| Text | `#F0EBE2` |
| Muted | `#A7AEB5` |
| Copper | `#D8A16B` |
| Meter | `#77CBA8` |
| Warning | `#E46C64` |

The window opens at about 1320×840 and will not shrink below about 1000×670.

Every view shows the title **BOOM BAP MIX**, the mode tabs **DRUM MIX / SAMPLE MIX / BASS MIX**, the large mode title, the preset menu, A/B, bypass, input and output meters, wet/dry, oversampling, and latency. Meters read a lock-free snapshot. Sub-tabs only change which controls are on screen. Every knob is an `AudioProcessorValueTreeState` attachment, returns to its default on double-click, and shows a tooltip with units.

Drum pages: OVERVIEW, TONE, TRANSIENT, SAMPLER, ANALOGUE, GLUE, MAGNETIC, PARALLEL, OUTPUT, ANALYZE.

Sample pages: OVERVIEW, TONE, SAMPLER, ANALOGUE, VINYL, DYNAMICS, MAGNETIC, STEREO, SPACE, RHYTHM, ANALYZE. SPACE has nested REVERB, DELAY, and ROUTING views. RHYTHM draws the 16 step toggles for `sample.rhythm.steps`.

Bass pages: OVERVIEW, TONE, RECORD FILTER, SAMPLER, HARMONICS, ENVELOPE, DYNAMICS, KICK SPACE, STEREO, OUTPUT, ANALYZE. KICK SPACE can read NO SIDECHAIN CONNECTED.

Drum TONE, Sample TONE, and Bass TONE draw the magnitude of the filters that are actually in the path, from 20 Hz to 20 kHz. Flat controls draw a flat line. The LOW / BODY / EDGE meters, and the sample REV / DLY / GR meters, sit on ANALYZE only so they stay off the knobs. New controls are named by the job: Box, Smile Low, Smile Air, Snare Pocket, Filter Q, Drift, Kick Note, and Kick Pocket. Smile and smash follow Crush Mix.

The preset menu lists only the presets for the current mode. Factory data is 16 drum, 43 sample, and 37 bass programs. Names and the one-line description for each program are in `Source/Parameters/FactoryPresets.cpp`. Each program stores a full parameter set for its mode. Clean / Neutral is present in all three modes.

This UI was not screenshot-checked on a Retina display. There is no browser harness for the native editor.
