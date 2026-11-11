# Decisions

- **One plug-in.** `Boom Bap Mix` is a single VST3. DRUM MIX, SAMPLE MIX and BASS MIX are processing modes, not separate products and not extra main inputs.
- **JUCE 9.0.5** is pinned. The tag exists. It is downloaded at configure time.
- **IDs.** Manufacturer code `BbSt`, plug-in code `BbMx`. These are original.
- **This machine is Windows 11 x64** with Visual Studio 2022 Build Tools (MSVC 14.44). There is no Apple Silicon toolchain and no Studio One here. Mac arm64, notarisation, and host session tests are not claimed.
- **Magnetic timing.** Index 0 is 7 ms / 11 ms and index 9 is 1.3 s / 4.5 s. The eight steps between are an even log spacing. They are not published hardware values.
- **Flux windows.** Eisen 40 ms, Kobalt 12 ms, Nickel 4 ms. Ordered wide to narrow. Not a hardware measurement.
- **Flux intensity 0, unity makeup and unity output** leave that stage linear. Transformer colour appears when makeup drives the stage.
- **Reverse Bloom** is a causal rising envelope. It does not look into future audio.
- **Default patch** is nearly dry: sends, drives, dust and glue start off. Factory presets are the musical starting points.
- **Oversampling** is Off / 2x / 4x / 8x and wraps the nonlinear section only. Reverb and delay stay at the host rate. Reported latency follows the quality setting.
- **Bass source** chooses a filter cap as a starting point. It does not detect an instrument.
- **Rhythm** is a 16-step mask (`sample.rhythm.steps`) plus depth and mix. Sends are post-gate unless Pre-Gate Sends is on.
- **Preset state** resets only the selected mode and the global trims, then applies that preset's overrides. The other two modes stay as they were.
