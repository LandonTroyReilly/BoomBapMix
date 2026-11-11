# BOOM BAP MIX
## One Mac-First VST3 Plugin | DRUM MIX • SAMPLE MIX • BASS MIX
### Unified product specification, 1990s production research, DSP architecture, premium tabbed interface, implementation plan, coding-agent prompt and complete original specifications

**Edition:** 11 November 2026  
**Product title (displayed prominently at the top of every view):** **BOOM BAP MIX**  
**Plug-in name:** **Boom Bap Mix**  
**Format:** One stereo audio-effect **VST3** with three clearly labelled, selectable processing tabs.  
**Primary platform:** Native **macOS Apple Silicon (arm64)**, particularly Mac Studio M1 Ultra and **Studio One 7**.  
**Secondary:** macOS Universal 2 (arm64 + x86_64), optional AU from the same DSP, then Windows 11 x64.  
**Stack:** C++20; JUCE **9.0.5** (or a newer vetted, pinned JUCE 9 point release); CMake; Xcode / Apple Clang; original Retina-ready native JUCE GUI.  
**Document status:** Architecture and implementation specification; the VST3 has **not** been built by this document.  
**Historical references:** The sonic goals are *inspired by* 1990s hip-hop/sampling practices. Specific copyrighted equipment designs, branding, algorithms or recordings are not copied. Exact hardware modelling claims require licensed captures and measurements.

---

# 1. DEFINITIVE PRODUCT DECISION — THREE PLUGINS BECOME ONE

**Build exactly ONE plug-in bundle:** `Boom Bap Mix.vst3`. Do **not** ship three separate plug-in products for version 1. Its interface has **three main top-level tabs**, each with its **own visible title**, macro deck, processor graph, advanced pages, presets, analysis and internal signal path:

- **DRUM MIX** — complete stereo drum buses: punch, weight, snap, dust, VCA glue, colour, parallel crush, tightness and a full Magnetic Dynamics engine.
- **SAMPLE MIX** — melodic sample/chops buses: record/bass role, tonal filtering, real sampler-inspired DSP, analogue colour, vinyl movement, rhythmic processing, dry-first 1990s reverb and delay, and Magnetic Dynamics.
- **BASS MIX** — existing recorded/sampled/synth bass buses: filtered vinyl bass, musical sub/harmonic weight, pluck/body/decay, bass levelling, mono low end and optional kick-triggered frequency-selective ducking.

**Architecture rule:** A plug-in instance has **one active processing mode at a time**. The selected main tab identifies that mode and **changes the actual processing chain**, not just which panel happens to be visible. The selected mode is shown strongly and saved with the DAW session.

**Recommended Studio One routing:** Add the same Boom Bap Mix VST3 to three separate channels/buses: choose DRUM MIX on the drum bus, SAMPLE MIX on the melodic sample bus, and BASS MIX on the bass bus. These are **three instances of one installed plug-in**. A normal VST3 stereo insert cannot take three unrelated DAW buses just because its UI shows three tabs; a multi-main-bus product would require separate explicitly supported host routing and is **not** the V1 design. One standard main stereo input, one standard main stereo output, and one optional auxiliary sidechain input are sufficient. The VST3 API supports dynamically declared auxiliary buses if hosts enable them.

## 1.1 Tab semantics: deliberate and safe

- Clicking `DRUM MIX`, `SAMPLE MIX` or `BASS MIX` changes the active processing mode and displays its own controls. This is not merely navigation between arbitrary pages.
- **An independent internal secondary tab row** navigates a mode's pages (`OVERVIEW`, `TONE`, `DYNAMICS`, etc.) **without changing the sound**. This distinction is critical.
- The user sees an unobtrusive but persistent mode indicator: e.g. `ACTIVE PROCESSOR: SAMPLE MIX`.
- When switching top-level modes during playback, crossfade at matched, compensated latency over an adjustable safe duration (e.g. 30–100 ms); no clicks, memory corruption, out-of-bounds delay or accidental +12 dB jump. A/B and preset recalls also use artifact-safe smoothing. Do not promise seamless disappearance of existing reverb/delay tails unless explicitly managed; fade/carry active tails to a bounded end or expose a clearly documented `Cut Tails on Mode Switch` choice.
- Each mode retains its last-edited parameters and selected preset in the same instance **while inactive**, so switching back restores its own previous state. On DAW save/load, preserve all three mode states and the selected mode.
- The host exposes clearly namespaced automation IDs (such as `drum.glue.threshold`, `sample.space.delay.feedback`, `bass.kickspace.depth`) so that modes do not overwrite one another.
- Shared DSP **code** is reused; **shared audio-state or shared parameter values must not leak between modes**. In particular, Drum and Sample get independent Magnetic Dynamics settings despite using one common implementation.
- No automatic switching based on source detection; analysis may *recommend* a mode, never silently change the insert into another processor.

## 1.2 Product hierarchy

```text
BOOM BAP MIX  [DRUM MIX]  [SAMPLE MIX]  [BASS MIX]
  ├── common top bar: preset / save / previous-next / A-B / undo / global bypass
  ├── common side meters + responsive context-sensitive hero visual
  ├── mode-specific performance macros and modules
  ├── mode-specific detailed sub-tabs
  ├── common bottom strip: in/out, global wet-dry, loudness match, oversampling, CPU/latency
  └── common utility drawer: analysis, global settings, help, licensing/about
```

The actual tab titles must be visible at the **top**, not hidden in a menu, and **BOOM BAP MIX** must remain the largest product title. Each active panel must also display the corresponding large title (`DRUM MIX`, `SAMPLE MIX`, `BASS MIX`) immediately below the tabs.

---

# 2. PREMIUM USER INTERFACE — MIDNIGHT COPPER STUDIO

A first-class GUI is a **non-negotiable feature**, not something added after DSP. Build an original, elegant, modern, studio-grade interface; neither a default JUCE editor nor a misleading static picture of a hardware faceplate.

## 2.1 Visual identity

| Token | Intended value / behavior |
|---|---|
| App background | Deep graphite `#101316` / `#14171B` |
| Main panels | Dark charcoal `#1B2025` / `#20242A` |
| Raised surfaces | `#252B31`; restrained internal shadows |
| Border / track | `#343A41`, fine and precise |
| Primary typography | Warm white `#F0EBE2` |
| Supporting typography | Cool-warm grey `#A7AEB5`, still legible |
| Selected / illuminated accents | Restrained copper `#D8A16B` and warm amber |
| Audio activity | Soft green `#77CBA8` |
| Warning / overload | Red `#E46C64` only for meaningful warnings |
| Typography | Clean native Mac-style sans serif, mono numerics for values, subtle tracked uppercase headings |
| Knobs | Original vector-drawn circular controls, hairline indicators, illuminated copper arcs, tasteful tactile relief |
| Layout | 8-pixel spacing rhythm, consistent alignment, generous negative space, cards with 10–14 px corners |

**Do not** use third-party logo imagery, trademarks on rotary switches, pixelated PNG knobs, oversized fake screws, generic cyberpunk neon, busy graffiti wallpaper, copied device industrial design or unsupported custom font distributions.

The interface must be clearly readable at a normal screen distance on a Mac Studio display, with Retina-aware vector rendering, sensible minimum sizes, colour-safe indicators, keyboard/trackpad support and accessibility-minded contrast.

## 2.2 Unified window layout

Suggested normal size **1320 × 840 logical points**, minimum approximately **1000 × 670**, scalable up to a large studio display. Adapt panel distribution at narrower widths rather than clipping or simply shrinking all text.

```text
╭────────────────────────────────────────────────────────────────────────────────────╮
│  BOOM BAP MIX     GOLDEN ERA PRODUCTION SUITE       PRESET [▼]   A/B  ↶  ↷  ● ON    │
├────────────────────────────────────────────────────────────────────────────────────┤
│        [  DRUM MIX  ]       [  SAMPLE MIX  ]       [  BASS MIX  ]                   │
├────────────────────────────────────────────────────────────────────────────────────┤
│  DRUM MIX  /  PUNCH & GLUE            [ 90s East Coast Punch ▼ ]    [ DETAILS ▼ ]  │
├─────────────┬─────────────────────────────────────────────────────┬────────────────┤
│ INPUT L/R   │             LIVE IMPACT / TONAL VIEW                │  OUTPUT L/R    │
│ + peakhold  │          before/after • bands • GR • freeze         │  + peakhold    │
├─────────────┴─────────────────────────────────────────────────────┴────────────────┤
│           PUNCH    WEIGHT    SNAP    DUST    WARMTH    GLUE                     │
│             ◉         ◉        ◉       ◉        ◉       ◉                      │
│           CRUSH     TIGHT       GLOBAL MIX       OUTPUT TRIM                      │
│             ◉         ◉             ◉                ◉                           │
├───────────────────────────┬───────────────────────────┬──────────────────────────┤
│  TRANSIENT + WEIGHT       │  VCA / MAGNETIC DYNAMICS  │  SAMPLER + ANALOG COLOUR  │
│  low/body/edge response   │  VU, GR & Flux type       │  drive, type, mix         │
├───────────────────────────┴───────────────────────────┴──────────────────────────┤
│  [OVERVIEW] [TONE] [TRANSIENT] [SAMPLER] [ANALOGUE] [GLUE] [MAGNETIC] [OUTPUT]  │
├────────────────────────────────────────────────────────────────────────────────────┤
│  ANALYZE    LEVEL MATCH    [BYPASS]    2× QUALITY      CPU    LATENCY    HELP ⚙   │
╰────────────────────────────────────────────────────────────────────────────────────╯
```

That drawing shows **DRUM MIX active** only. For Sample and Bass, the same outer frame stays consistent, while the mode title, controls, cards, visualizer, advanced pages and preset selection change. The two rows of tabs have different purposes and must be visually differentiated.

## 2.3 DRUM MIX tab UI (complete, not simplified)

**Title:** `DRUM MIX` — `PUNCH & GLUE`  
**Main macros:** `PUNCH`, `WEIGHT`, `SNAP`, `DUST`, `WARMTH`, `GLUE`, `CRUSH`, `TIGHT`; additionally persistent `MIX` and `OUTPUT`.

**Overview cards:** `IMPACT / WEIGHT`, `VCA GLUE / MAGNETIC`, `SAMPLER / COLOUR`. **Hero visual:** true input-versus-output transient envelope, LOW/BODY/EDGE energies, dB scales, stereo peak meters and compressor gain reduction. **Advanced sub-tabs:** `TONE`, `TRANSIENT`, `SAMPLER`, `ANALOGUE`, `GLUE`, `MAGNETIC`, `PARALLEL`, `OUTPUT`, `ANALYZE`.

The Drum processing section includes all previously specified frequency-sensitive, phase-aware low/body/edge work, non-destructive swing policy, clipping/oversampling and Magnetic Dynamics VCA replacement routing; do not remove features simply because it is now one combined VST3.

## 2.4 SAMPLE MIX tab UI (complete, not simplified)

**Title:** `SAMPLE MIX` — `DUST & TEXTURE`  
**Main macros:** `DUST`, `WARMTH`, `FILTER`, `BODY`, `WOBBLE`, `SPACE`, `WIDTH`, `POCKET`; plus `MIX` and `OUTPUT`.

**Persistent Bass Role segment:** `SEPARATE BASS | SAMPLE HAS BASS | FULL`; user must see the active option and its low-frequency implications. **Overview cards:** `SAMPLE / TONE`, `REVERB / DELAY`, `VINYL / MAGNETIC`. **Hero visual:** tonal spectrum and waveform envelope, pre/post comparison, low-band/Bass Role guide, correlation, live FX-return indication.

**Advanced sub-tabs:** `TONE`, `SAMPLER`, `ANALOGUE`, `VINYL`, `DYNAMICS`, `MAGNETIC`, `STEREO`, `SPACE`, `RHYTHM`, `ANALYZE`. **Nested `SPACE` sub-tabs:** `REVERB | DELAY | ROUTING`, exposing ALL effects modes and separate returns. Tape echoes and pitch-shift echoes must have genuinely functional time, repeat filter, saturation, drive, ducking and stereo controls. Do not bury the 1990s effects deep enough to make them impractical.

## 2.5 BASS MIX tab UI (complete, not simplified)

**Title:** `BASS MIX` — `WEIGHT & DEPTH`  
**Main macros:** `WEIGHT`, `WARMTH`, `THUMP`, `TIGHT`, `GRIT`, `BODY`, `PLUCK`, `FILTER`, `KICK SPACE`, `BLEND`.

**Input-source selector:** `VINYL BASS`, `ELECTRIC`, `UPRIGHT`, `SYNTH / SUB`, `OTHER` as a **starting point only**, never falsely detecting an instrument with certainty. **Overview cards:** `LOW FOUNDATION`, `FILTER / HARMONICS`, `DYNAMICS / KICK SPACE`. **Hero visual:** detailed 20–500 Hz source vs processed spectrum, harmonic audibility, low-note envelope, dynamics GR, low-band mono correlation and real sidechain activity.

**Advanced sub-tabs:** `TONE`, `RECORD FILTER`, `SAMPLER`, `HARMONICS`, `ENVELOPE`, `DYNAMICS`, `KICK SPACE`, `STEREO`, `OUTPUT`, `ANALYZE`. **Sidechain status:** either a live connected detector or an explicit `NO SIDECHAIN CONNECTED`; do not animate fictitious kick detection.

A Bass instrument/synthesizer is future work as a **separate plugin target** or a clearly scoped new mode. V1 Bass Mix is an **effect for existing audio** and must not promise a virtual upright/electric bassist.

## 2.6 Shared interaction contract

- Every custom knob and switch is connected to an actual stable `AudioProcessorValueTreeState` parameter or other properly host-automatable parameter model, never fake UI.
- Double-click to default, Shift/Option fine adjust, typed value entry, meaningful units, useful tooltips, keyboard focus, logical tab navigation, pointer support and host-compatible automation menus.
- Preset browser supports mode-specific categories, Save As, favorites, descriptions, A/B, next/previous, dirty state and migration-safe project state. Do **not** mix three mode preset lists into one unsorted dump.
- Inactive modules are clearly labelled and CPU-gated where safe. Magnetic Dynamics is independently bypassable in DRUM and SAMPLE. Global bypass works identically in all modes.
- Meter sources are real DSP readings. Graphics update on UI/message thread at a bounded refresh rate (~20–40 Hz is appropriate for meters) via lock-free snapshots/ring buffers; hidden editors should cost almost nothing.
- A/B comparison should optionally **loudness match** with documented measurement and not silently defeat intentional drive changes. Store A/B state per mode.
- Preset and mode changes are audible only by deliberate action; navigating **advanced sub-tabs is sonically inert**.
- Take and inspect screenshots at default, minimum and large Retina sizes plus each main tab, the Magnetic Dynamics screen and Sample SPACE screen. Repair overlapping labels, clipping and illegible values before considering GUI done.

---

# 3. AUDIO DESIGN — KEEP ALL THREE ORIGINAL IDENTITIES

## 3.1 DRUM MIX: punch-first stereo drum processing

**Sonic target:** Rounded but defined kick, snare forwardness, controlled high hats, musical attack/body/decay, analogue and digital character, moderate bus cohesion. A DRUM tab should make reasonably chosen source drums feel tougher and more 1990s without flattening them.

**Engine order (independently bypassable; allow documented advanced variations):**

```text
DRUM BUS INPUT
 -> input trim, DC/rumble protection and metering
 -> musical EQ / LOW-BODY-EDGE band separation
 -> band-aware ATTACK, BODY and DECAY envelopes
 -> sampler-inspired conversion (Warm / Dusty / bypass)
 -> analogue TAPE / TRANSFORMER / TUBE-CONSOLE (optional)
 -> GLUE VCA or MAGNETIC DYNAMICS [Replace Glue / Flux Only / Stack Advanced]
 -> parallel crush/clip with frequency focus and time-aligned dry lane
 -> final dynamic low-weight safeguard, tone and gain stage
 -> oversampling compensation / output and peak metering
DRUM BUS OUTPUT
```

**Controls and fidelity contract:**

- User-variable LOW/BODY/EDGE crossovers; default design points around 140 Hz and 2.5 kHz; crossover null and mono checks.
- VCA glue: threshold, ratio, attack, release/auto, knee, linked stereo detection, detector HPF/tilt, makeup, mix; typical audition 1–3 dB of gain reduction; avoid gratuitous pumping.
- Transient attack/body/decay per band with safe short/long envelopes and sample-rate-stable coefficients, including explicit risk of processing overlapping kick/snare/hat frequencies.
- Low-weight EQ, dynamic LF harmonic enhancement and bounded decay; no mindless +6 dB sub shelf, no invented independent drum stems.
- MPC-like Warm Converter, SP-like Dusty Sampler, analog transformer/tape/tube/console, parallel crush and distinct clipper with alias-safe nonlinear processing.
- Dynamic source analysis: crest factor with defined measurement windows, energy ratios, clipping, mono delta, transient metrics, FFT and real GR. Analysis offers recommendations; never silently changes presets.
- Important: **Do not claim MIDI swing, perfectly isolated snare processing or exact source instrument separation on a stereo bus**.

## 3.2 SAMPLE MIX: musical-bus texture and vintage FX

**Sonic target:** A soulful, gritty or clean 1990s chopped/sample feel that remains musically alive, respects chord harmonies and occupies the intended arrangement space. Do not implement this tab as one global LPF plus vinyl crackle.

**Core signal path:**

```text
SAMPLE INPUT
 -> input trim / meters / rumble
 -> Bass Role policy and dynamic low-frequency management
 -> broad musical tone EQ, tilt, presence / mid control
 -> sampler converter profile / source-speed colour where meaningful
 -> tape / console / tube / transformer + optional amp/cab
 -> optional vinyl wear, wow/flutter/dropouts (linked/stereo-safe)
 -> controlled dynamics / optional MAGNETIC DYNAMICS
 -> dry musical bus, stereo focus and rhythm gate
       |-> REVERB send -> algorithm/return EQ/saturation/duck -> return|
       |-> DELAY send  -> tap/time/filter/saturation/duck -> return|
 -> output mixer / limiter safety / level match / meters
SAMPLE OUTPUT
```

**Important:** Magnetic Dynamics **defaults before** the parallel space sends/returns so delay echoes and reverb tails are not repeatedly crushed. `POST SPACE` can be a creative advanced option but needs feedback protection, no double-routing, explicit metering and proper latency alignment.

**Bass Role modes:**

- `SEPARATE BASS`: adjustable HPF generally 60–300 Hz, gentle auditional start ~90–130 Hz; clear room for independent Bass Mix.
- `SAMPLE HAS BASS`: protect fundamentals; rumble HPF ~20–45 Hz with optional dynamic control near 50–150 Hz and mono safety.
- `FULL`: minimal low-end alteration when the sample already contains useful complete arrangement material.

**Sample colour:** SP-like quantisation/rate conversion, MPC60-like warmth, S950-style variable bandwidth/filter response and a less-degraded clean vintage mode. These must sound different. Aliasing intentionally introduced in the sampler engine must be separate from unintentional nonlinear DSP aliasing. Provide flexible true filter response and controls for alias, output reconstruction, drive and mix.

**Analogue / lo-fi:** transformer, tape, tube/console, source-through-amp colour, chorus, flanger/phaser/rack modulation where appropriate, pitch-shift echo accents, wow/flutter, subtle hiss and opt-in wear; all independently bypassable with gain staging. Default should often be **dry**, not constantly wet. Vinyl noise on/off is opt-in rather than permanently imposed.

**Actual source-bass extraction:** If the sampled loop genuinely contains notes, offer a **band-limited parallel filtered bass lane** with tuned crossover, gain, subsonic protection, mono low and time-aligned recombination; label this `FILTERED SAMPLE BASS` rather than claiming a perfect isolated bass stem. It cannot create missing notes or isolate bass from overlap perfectly.

**Rhythm:** tempo-synced sample gating and amplitude movement, expressive 16-step rhythmic controls, bar/beat alignment and optional MIDI/host transport awareness. Do not promise rearranged chops or pitch-preserved source-speed resampling from an arbitrary live input without explicit capture, delay or future sampling-engine design.

### 3.2.1 Dedicated authentic-style 1990s REVERB

Implement **six meaningfully distinct algorithms** with adjustable early/late mix, pre-delay, size, damping, stereo spread, HPF/LPF, wet, send, return saturation, duck, tail-cut safety and complete tail lifecycle:

1. `DUSTY SMALL ROOM`: short, warm, tight reflections, intentionally subtle.
2. `VINTAGE DIGITAL PLATE`: dense/ringing 1980s/90s rack plate character, filtered highs.
3. `SMALL STUDIO / CHAMBER`: natural early reflection character and darker chamber decay.
4. `GATED / NONLINEAR`: era-inspired gated tail with precise envelope and no incidental clicks.
5. `REVERSE / BLOOM`: clearly distinguish causal approximation from true lookahead/captured reverse reverb; report latency if lookahead employed.
6. `SPRING / DARK CHAMBER`: a character algorithm with convincing modulation/dispersion; allow Spring and Dark Chamber as separate selectors if implementation provides both honestly.

Starting audition: tiny room 0.25–0.6 s, filtered reverb return with HPF ~200–400 Hz and LPF ~4–9 kHz, modest wet. More prominent plate/spring/gated options for deliberately featured chops. No claim that specific producers used any one unit on every record.

### 3.2.2 Dedicated authentic-style 1990s DELAY

Implement **six independently useful delay modes** with real algorithms, tempo sync (1/32 through whole-note plus dotted/triplet), free milliseconds, smoothing/tape-speed transitions, per-repeat tone aging, wet/feedback saturation, ducking, runaway protection, stereo routing and host automation:

1. `TAPE ECHO`: wow/flutter, regenerative head-like character, filtered repeats.
2. `DARK DIGITAL`: period-style bandwidth and light quantisation/return grain.
3. `SLAPBACK`: short 70–140 ms (adjustable), narrow or mono, lightly saturated.
4. `STEREO / PING-PONG`: clear width and controlled alternating repeats.
5. `MULTI-HEAD`: configurable three or more tap positions and feedback topology, not merely three synced delays stacked.
6. `DUB / FEEDBACK THROW`: gain-safe momentary/automatable feedback swells and post-filter movement.

Include a seventh **rack pitch-shift repeat** variation as a separate submode or processing option; it must not incorrectly pretend that changing pitch is harmless/zero-latency. In SAMPLE MIX the FX section must have independent reverb/delay bypass, wet paths, pre/post send routing, return EQ, saturation, decay, ducking and output clipping safeguards. Build a real 1990s effects suite, not a decorative presets-only box.

## 3.3 BASS MIX: source-respecting deep and musical bass

**Sonic target:** Strong, rounded, woody or sampled-electric bass with solid notes and upper harmonics audible on small speakers, not a continuous massive sub boost. Designed for mono-compatible foundations that fit with the kick.

**Engine:**

```text
BASS AUDIO INPUT
 -> trim, DC/sub-rumble guard, pre-spectrum
 -> record-bass resonant LPF / musical EQ
 -> frequency-selective harmonic weight + optional safe sub support
 -> attack/pluck/body/sustain envelope and leveling
 -> sampler colour (SP-like, S950-like, other subtle modes)
 -> tape / tube / transformer / amp cabinet (optional)
 -> optional kick sidechain -> low-band dynamic EQ / ducking
 -> low-mono focus, stereo/phase validation, output limiter safety
 -> global compensated wet/dry / final meters
BASS OUTPUT
```

Essential features:

- Record-filter and sampled-lowpass treatment suitable for **bass material actually present**, not algorithmically fabricating a specific vinyl record.
- 30–120 Hz **fundamental region** controls; musical body 100–350 Hz; optional pluck/presence above it; source-dependent EQ and harmonic generation that makes smaller speakers reproduce the bass audibly.
- Attack, decay/sustain, gain consistency and program-aware levelling; no unpredictable pitch-cycle distortion from fast detector behavior.
- Optional sub generator is a transparent, correctly tracked supplement with note detection/confidence and failure/bypass behavior; never overwrite real bass notes blindly.
- Optional independent **external kick sidechain** to Bass Mix: sidechain HPF/filter, detection, adjustable attack/hold/release, depth, duck low band only or whole signal, GR meter, no source present message. Do not invent a track named Kick or pretend to pull kick audio from Drum Mix automatically.
- Low-mono crossover, stereo correlation and anti-phase warnings; phase-preserving dry/wet blending.
- 36 distinct presets across FILTERED, JAZZ, SOUL, GRIT, SYNTH, MIX and SPECIAL, with source suitability notes and safe output headroom.

**Bass Mix does not require Magnetic Dynamics in V1.** Its existing compression/tape/transformer colour remains. Consider Magnetic Dynamics in Bass as a later explicit feature if tests show a reason; don't silently add more VCA processing and overcomplicate the core bass chain.

---

# 4. MAGNETIC DYNAMICS — ONE SHARED ENGINE, TWO SEPARATE INSTANCES

Magnetic Dynamics is a **required, independently switchable** engine in DRUM MIX and SAMPLE MIX. It is inspired by the published functional architecture of the **Tegeler Magnetismus 2**, not an exact reverse-engineered hardware clone, and it is **not** the generic Tape engine with a new name.

**Verified design principle:**

```text
VCA COMPRESSOR
 threshold / ratio / ten paired timing positions / makeup gain
    ↓
FLUX TRANSIENT ROUNDING
 Eisen = wide window / Kobalt = medium / Nickel = narrow
 Intensity 0 = the Flux stage is neutral
    ↓
ONE OUTPUT TRANSFORMER-INSPIRED STAGE
 output level controls coloration / density
```

The Flux modes are time windows, **not three transformers**. Actual Magnetismus 2 is tape-like **without containing a tape transport**. Manufacturer-published endpoints for the linked Timing switch are approximately 7 ms attack / 11 ms release through 1.3 s attack / 4.5 s release; the original intermediate positions are not public in the referenced material, so use 10 distinct labelled positions without claiming exact original time constants until measured. Its physical hardware has one output transformer.

**DSP implementation contract:**

1. Linked stereo VCA with actual detector topology, calibrated threshold/ratio/knee and makeup gain; gain reduction meter and 10 well-defined coupled timing positions.
2. Stateful **transient-sensitive rounder** using short/long envelope and derivative/flux estimation, temporal window specific to Eisen/Kobalt/Nickel, dynamic nonlinearity tied to stage input level, clear difference from ordinary attack boost and static clipping.
3. Output transformer-inspired, drive-dependent nonlinearity with harmonic response, low-frequency intermodulation safeguards and output level.
4. Hardware-style mode links makeup and Flux drive. Extended mode may add independent controls but they must not be represented as physical hardware controls.
5. `VCA ON`, `FLUX ON`, `TRANSFORMER ON`, stage bypass, dry/wet compensated blend, robust level meter and clean bypass. Intensity zero demonstrably nulls Flux stage.
6. Selective 2×/4× oversampling around nonlinear stages, bounded CPU, proper DC/NaN/denormal and automation safeguards.
7. Visual panel: clear **three-stage horizontal signal flow** on charcoal, tactile copper controls, VCA GR LED bar, warm calibrated Flux VU-style meter, three Flux segment buttons, drive and output meters. This original graphic must not imitate Tegeler brand artwork or industrial design.

**Different presets and placement:**

- DRUM: `REPLACE GLUE` (default when using Magnetic Dynamics), `FLUX ONLY`, `STACK ADVANCED` (explicit warning about overcompression); presets `Magnetic Tight Knock`, `Magnetic Wide Punch`, `Magnetic Break Smasher`, `Flux-Only Drums`.
- SAMPLE: after filter/sampler/colour and before space sends; presets `Magnetic Soul Glue`, `Magnetic Chopped Stabs`, `Flux-Only Vinyl`, `Magnetic Sample Crunch`.
- Engine implementation class is common; `drum.mag.*` and `sample.mag.*` parameters, bypass flags, envelopes and stored state are **independent per instance and per mode**.

**Accuracy gates:** If actual hardware recordings are available, compare matched-level impulses, multi-level drums, sine sweeps, two-tone IMD, dynamic burst and stereo passages; fit time windows, THD-vs-level, harmonic changes, envelope recovery and output. Without this: label `Magnetic Dynamics — Magnetismus-inspired`, not `Exact Magnetismus 2 Emulation`.

Manufacturer technical references:
- <https://www.tegeler.com/en-US/MAG2>
- <https://www.tegeler.com/en-US/News/Details/189>

---

# 5. ONE VST3 TECHNICAL ARCHITECTURE

## 5.1 Real-time processing graph and operating model

```text
DAW stereo main input (plus optional stereo/mono auxiliary sidechain)
  -> common I/O calibration, silence/denormal protection
  -> mode selector / host-stable latency compensator
       ├─ DRUM PROCESSOR: dedicated drum engine graph
       ├─ SAMPLE PROCESSOR: dedicated sample engine + REVERB/DELAY
       └─ BASS PROCESSOR: dedicated bass engine + kick sidechain
  -> quality/oversampling and latency-compensated dry/wet
  -> common peak / true peak as available / output trim / metering
  -> DAW stereo main output
```

**Only one selected mode is processed on a normal real-time block.** During mode change, pre-prime the target processor or ensure a deterministic transition, crossfade old/new with alignment, and reclaim old reverb/delay state safely after any controlled tail drain. Do not process three full chains continuously (wasteful CPU). Prepare memory for all three modes outside the audio callback if practical, or lazily initialise only in a host-safe non-audio path; switching must never allocate in `processBlock`.

**Primary/aux bus declaration:** `main stereo input` + `main stereo output`; optional `auxiliary sidechain input` usable by Bass Mix and optional Sample ducking. Add host negotiation, sidechain availability checks and clear UI status. V1 does not add three main audio inputs to impersonate multiple mixer channels. Steinberg's VST3 bus model is explicit: <https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Change%2BHistory/3.0.0/Multiple%2BDynamic%2BIO.html>.

## 5.2 Module layout and stable namespaces

```text
BoomBapMix/
  CMakeLists.txt
  README.md
  LICENSES.md
  cmake/
  assets/                      # Original artwork or procedurally drawn only
  presets/
    drum/                      # >=16
    sample/                    # >=42
    bass/                      # >=36
  Source/
    PluginProcessor.cpp/.h
    PluginEditor.cpp/.h
    PluginState.cpp/.h
    Parameters/
      ParameterIds.h
      ParameterLayout.cpp/.h
      PresetManager.cpp/.h
      StateMigrator.cpp/.h
    Core/
      ProcessContext.h
      GainStage.h
      BypassCrossfade.h
      LatencyManager.h
      MeterBridge.h
      RealtimeSafety.h
      QualitySettings.h
      ModeManager.h
      AnalysisService.h
    DSP/
      Filters/
      Crossovers/
      EnvelopeFollowers/
      Dynamics/VCACompressor.h
      Dynamics/TransientShaper.h
      Saturation/TapeEngine.h
      Saturation/TubeEngine.h
      Saturation/TransformerEngine.h
      Sampler/ConverterColour.h
      Sampler/RateReduction.h
      Saturation/MagneticDynamics.h
      Reverb/Room.h
      Reverb/Plate.h
      Reverb/Gated.h
      Reverb/ReverseBloom.h
      Reverb/Spring.h
      Delay/TapeEcho.h
      Delay/DarkDigital.h
      Delay/Multitap.h
      Delay/FeedbackProtection.h
      Utilities/Oversampling.h
      Utilities/Resampler.h
      Utilities/StereoUtilities.h
    Modes/
      Drum/DrumProcessor.cpp/.h
      Drum/DrumParameters.cpp/.h
      Sample/SampleProcessor.cpp/.h
      Sample/SampleParameters.cpp/.h
      Bass/BassProcessor.cpp/.h
      Bass/BassParameters.cpp/.h
    UI/
      Theme.h
      Shared/TopBar.cpp/.h
      Shared/MainModeTabs.cpp/.h
      Shared/Knob.cpp/.h
      Shared/ModuleCard.cpp/.h
      Shared/Meters.cpp/.h
      Shared/Spectrum.cpp/.h
      Shared/PresetBrowser.cpp/.h
      Shared/StateIndicators.cpp/.h
      Modes/DrumView.cpp/.h
      Modes/SampleView.cpp/.h
      Modes/BassView.cpp/.h
      Advanced/MagneticDynamicsView.cpp/.h
      Advanced/ReverbDelayView.cpp/.h
  Tests/
    Dsp/
    HostValidation/
    ReferenceAudio/
    PresetRegression/
  docs/
    DSP_DESIGN.md
    UI_DESIGN.md
    TEST_MATRIX.md
    HOST_TEST_REPORT.md
    PRESET_DESCRIPTIONS.md
```

Keep classes understandable. Prefer composable, testable units and deterministic offline test harnesses; don't introduce unnecessarily complex abstract inheritance. `ModeManager` selects *processing chain*. `TabNavigation` selects *screen*. These are separate concepts with separate parameters.

## 5.3 Automation, parameter identity and saved state

- One plug-in identity / stable component UID. Do not derive separate VST3 classes for the three modes.
- Stable, namespaced IDs: `global.mode`, `global.mix`, `global.output`, `global.bypass`, `drum.punch`, `drum.glue.ratio`, `drum.mag.flux`, `sample.filter.cutoff`, `sample.space.reverb.decay`, `sample.space.delay.feedback`, `sample.mag.intensity`, `bass.weight`, `bass.kickspace.depth`, etc.
- `global.mode` is a **discrete automatable enum** (`Drum=0`, `Sample=1`, `Bass=2`) if host implementation/latency switching is safe; if live automation cannot be made pop-free and host-consistent, expose mode as a DAW-project-recallable selection and document automation restrictions. Never let UI and DSP disagree.
- Each mode's macro-to-advanced mapping is **deterministic**; do not write competing parameter updates each audio block. Define advanced offsets or explicit linked-value ownership so automation restores exactly and independently of UI redraw.
- Save complete parameter state and metadata: selected main tab/mode, all mode state, selected preset per mode, each mode's A/B snapshot, host-independent global gains, routing choices, UI size, advanced sub-tab, version stamp.
- Preset migration must be versioned. The original three old plans were specifications, not existing user project state, so **no backward VST3 program state** from separate delivered products needs importing unless real separate products have since been built.
- Meter and visual state should normally be transient, not bloat DAW state. Keep saved state independent of loading factory-preset files at session reopening.

## 5.4 DSP engineering / latency / performance contract

- C++20, JUCE 9.0.5 vetted/pinned. Build a native arm64 VST3 first, test loading and GUI in Studio One 7 macOS. Universal 2 only after the arm64 build passes. Optional AU for Logic; Windows 11 x64 follows later.
- No memory allocation, lock/mutex, filesystem access, network, logging, `MessageManagerLock`, UI repaint or expensive setup inside `processBlock`.
- Support 44.1, 48, 88.2, 96 and 192 kHz where feasible; test 32/64/128/256/512/1024 sample blocks, silence, mono-host handling or explicit stereo-only validation, automation sweeps and offline bounce.
- Selective 2×/4× oversampling for nonlinear colour; optional 8× offline. **Do not** oversample entire plug-in or all reverbs by default. Prevent nonlinear aliasing, DC offsets and denormals. Sampler-artifact aliasing is deliberately generated in its own controlled module and must not be confused with accidental distortion aliasing.
- Dry/wet parallel routes must be sample-aligned (especially crossovers, compression, parallel distortion and Magnetic Dynamics); document effective latency under each quality mode.
- Strong recommendation: establish a **stable reported latency policy across the three real-time modes** (pad shorter internal paths to a common envelope) to avoid host PDC surprises when switching modes. If a quality setting genuinely changes plugin latency, issue the correct host update in a safe context and verify Studio One. Do not make unverified zero-latency promises.
- Reverb tails / delay feedback buffers must reset correctly for prepare/release, project seek, sample-rate change, bypass, mode switches and host stop/start while maintaining expected musical tail behavior. Bound feedback, handle parameter jumps, guard memory and sample-rate-independent time mapping.
- Implement mono compatibility and cross-mode level protection; guitar amp or vinyl texture must not cause unexpected hard clips on normal inputs.
- Set CPU budgets from measurements on an M1 Ultra. Example target—not a fabricated benchmark: at 48 kHz/128 samples and 2× saturation, one typical active instance should consume low single-digit percent of a **single realtime audio core** on representative material, with worst-case SAMPLE SPACE + FX specifically profiled. Avoid reporting percentages until measured. Test 3 simultaneous instances in Studio One in realistic routing.
- Offline reproducibility: support deterministic random seeds for vinyl/crackle/noise, or specify intentional nondeterminism and test repeatable behavior on render; no network or model calls in audio processing.
- Use correctly licensed/delivered dependencies and original code. Follow JUCE and VST3 SDK licences and include third-party notices.

## 5.5 Preset architecture and counts

**Required minimum 94 real factory presets, preserving all three source plans:**

| Mode | Original source presets | Additional magnetic presets | Minimum total |
|---|---:|---:|---:|
| DRUM MIX | 12 | 4 | **16** |
| SAMPLE MIX | 38 | 4 | **42** |
| BASS MIX | 36 | 0 (not required) | **36** |
| **TOTAL** | **86** | **8** | **94** |

Factory presets need named parameter states encoded as data (not empty stub definitions), a sound description, intended source, volume safety checks, selected route/mode and A/B recall. Keep user favorites and separate filtered browsers. Every preset must declare its mode and must not cause a silent mismatch with the selected top tab. Provide a cautious `Clean / Neutral` preset **in each mode**. Validate presets against multiple varied source recordings. All preset names from the three original specs are preserved in the appendices and shall be implemented unless explicitly superseded in this master plan.

## 5.6 Shared analysis and metering architecture

- Common input/output sample and peak meters, true-peak if implemented and correctly oversampled, clipping/DC flags, CPU and host-reported latency, oversampling state, bypass.
- DRUM metrics: transient envelopes, band energy, crest factor, GR, before/after low end and correlation.
- SAMPLE metrics: 4–8 band spectrum, low bass-role guide, low-band occupancy, stereo width/mono checks, vinyl wet activity, reverb/delay return level and ducking.
- BASS metrics: note/fundamental energy (source-relative), harmonic balance on smaller speakers, note envelope, 20–500 Hz band energy, kick-sidechain GR and stereo correlation.
- Never label suggestions as clinical facts or exact instrument identification. Inferred source classifications are heuristic only.
- Run FFT/spectral analysis using preallocated lock-free audio transfer to background/UI-side workers; no data races or GUI-dependent processing.
- Level-match A/B uses short-term audibly relevant measurement windows and enough dwell time; avoid fast pumping from instant automatic gain matching.

---

# 6. IMPLEMENTATION PHASES — BUILD WORKING SOFTWARE, NOT JUST DOCUMENTS

## Phase 0 — inspect environment and establish constraints

- Read this unified plan **and all three intact annexes** below; preserve every feature. Confirm target Mac architecture, installed Xcode/CMake/JUCE toolchain, Studio One 7 build and VST3 search path.
- Pin a verified JUCE 9 version (9.0.5 exists as of 6 Nov 2026; verify tag and licensing). Document package version, Xcode deployment target and compiler settings.
- Create clean git repository with CI test target, source/build separation, appropriate plugin IDs, plugin name `Boom Bap Mix`, exactly one VST3 target.
- Establish native UI theme, parameter namespaces and plugin state schema immediately.

**Exit gate:** One minimal JUCE stereo VST3 opens on Apple Silicon, processes transparent audio and has the **three real tabs with the title at the top**; pass empty-host/session reload test. No pretend DSP features yet.

## Phase 1 — shared components and Drum Mix vertical slice

- Implement metering, smoothing, gain stages, crossovers, reusable compressor, filters and oversampling foundation.
- Wire actual DRUM tab to band-aware transient/low-weight, EQ and VCA Glue with a useful preset, bypass and level matching.
- Build the main title/tab/preset/hero/macro UI with working controls and safe state persistence. Show clean and stressed loops, click-free parameter automation, correct stereo output.

**Exit gate:** A short render of bypass vs enabled proves audible non-placeholder processing, the GUI is usable on a real Mac Studio, and tab switching state is saved.

## Phase 2 — source-accurate analogue, sampler and Magnetic Dynamics

- Implement shared Tape, Transformer, Tube and Sampler engines with distinct tested spectra/transfer functions and source-appropriate filtering.
- Implement **Magnetic Dynamics** fully: real 3-stage graph, three meaningful windows, 10 coupled timing presets, Flux 0 neutral, transformer/output harmonics and original GR/VU interface.
- Link Drum `REPLACE GLUE`, `FLUX ONLY`, `STACK ADVANCED`; create four unique presets. Make the same reusable magnetic engine available with **separate state** on Sample.

**Exit gate:** Independent per-mode memory, no duplicate hidden full-band VCA on Drum, valid oversampling and phase/latency behavior.

## Phase 3 — complete Sample Mix with 1990s reverb and delay

- Implement Bass Role, musical tone, sampler modes, vinyl movement, source-bass filtered lane, amp colour, rhythm gate and stereo focus.
- Add functional, separate six-mode reverb and six-mode delay, including genuine tap/time/filter/feedback/ducking behavior. Add visible REVERB/DELAY/ROUTING screens and sensible dry-first presets.
- Wire SAMPLE Magnetic Dynamics pre-space by default and all four magnetic presets.
- Measure and eliminate feedback runaway, undesirable mono cancellation, excessive noise and default bass loss.

**Exit gate:** Sample can sound intentionally dry/warm, dark/filtered, gritty/degraded or spatious/echoed, with all engines operating and all 42 meaningful presets recalled correctly.

## Phase 4 — complete Bass Mix and external sidechain

- Implement source-record filter, low musical EQ/harmonic density, sustain/decay, sampler/amp colour, mono low, gain levelling, spectrum and correct optional sidechain routing.
- Show actual sidechain status when active and avoid phantom kick signal when disconnected; test on isolated bass and simultaneous drums.
- Create the full 36-preset factory bank with genuinely different parameter voicings and safe level.

**Exit gate:** Bass Mix works with jazz bass, electric bass, filtered source bass and synth notes; no basic kick/bass masking disaster; mono-compatible and no false instrument synthesis claims.

## Phase 5 — polished interface / QA / host testing

- Complete all three advanced sub-tab families and their response graphs; verify accurate real-data visualisations and full keyboard/trackpad behavior.
- Verify all **94+** presets, all parameter controls bound, distinct mode states, compatibility of session load, mono/stereo behavior, tail persistence, sidechain routing, CPU, latency and automation.
- Run Studio One 7 macOS smoke tests with one instance per drum, sample and bass bus simultaneously. Close/reopen the project, bounce/render each, switch modes, disable/enable modules, compare null/phase alignment and inspect macOS console crashes.
- Capture 1× and 2× screenshots at three window sizes, including the tab header and each active view. Fix artwork, alignments, copy and readability.

**Exit gate:** Mac arm64 `.vst3` built, validated and actually hosted (or mark hosting unverified if unavailable), with reproducible test evidence and no known critical issues.

## Phase 6 — release packaging and additional platforms

- Notarisation / hardened runtime / developer ID signing and installation instructions for macOS distribution as appropriate. Validate installer and plug-in search path.
- Universal arm64+x86_64 build and test if desired; optional AU for Logic from same processing core. Then port/test Windows 11 x64, retaining exact factory preset and parameter IDs.
- Provide source, test results, actual builds, licence manifest, versioned build instructions, screenshots and troubleshooting documentation. A future MIDI bass instrument is **not** silently included in V1.

---

# 7. ACCEPTANCE / REGRESSION MATRIX

| Test | DRUM | SAMPLE | BASS | Cross-product |
|---|---|---|---|---|
| Bypass identity/null (compensated) | Yes | Yes | Yes | Mode switching doesn't break bypass |
| Gain staging, oversampling, anti-aliasing | Yes | Yes | Yes | Shared library no mode regression |
| Preset save/restore & host automation | 16+ | 42+ | 36+ | All 94+ and independent states |
| Effect distinctly audible on suitable source | All engines | All engines | All engines | No dummy toggles |
| Transient or dynamic envelope attack/release | Low/mid/high | Gentle pocket + Magnetic | Pluck/sustain/leveller | No click/pop |
| Stereo/mono and phase coherence | Especially crossovers | Especially width & wet FX | Especially low mono | Host bus handling |
| Magnetic Flux modes / VCA / transformer | Required | Required | Optional future | Same algorithm, separate settings |
| Reverb and delay mode + FX tail routing | Not required | Six each required | Not required | No runaway feedback |
| External kick sidechain | Optional future | Optional duck | Required and genuinely connected | Host aux bus negotiation |
| Automation rapid-ramp & stress | All modes | All modes | All modes | 44.1–192 kHz, many buffers |
| Real-data visualisation & GUI scaling | Required | Required | Required | Retina and minimum size |
| Studio One session recall and offline bounce | Required | Required | Required | One installed VST3, three instances |

Additional tests:

1. **Silence, DC, NaN, denormal, zero-length blocks and repeated host resets** must remain stable.
2. Distinct stage bypasses and `Magnetic Flux Intensity=0` must be genuinely neutral for the relevant stage.
3. Drums at low/mid/high drive, full compressed loops and overlapping hits; no fake snare isolation.
4. Sample source material: Rhodes, horns, strings, vocal chop, full vinyl loop with original bass, full loop with embedded drums; no universal destructive high-pass.
5. Bass sources: upright, electric DI, filtered sampler, clean sine/synth, already distorted bass; no fabricated fundamental tracking.
6. Automated short delay sweeps, high feedback, tail recall, mode switches, transport jumps and input mute; ensure bounded wet-path energy and crossfade behavior.
7. Examine per-mode latency and automatic host PDC both singly and with three simultaneous instances; never hide an uncompensated sample offset behind a dry/wet knob.
8. Save a project with DRUM mode values, switch to SAMPLE and change its controls, then BASS, save and reload; all three modes must retain **their own exact values**.
9. Distinct mode parameter IDs and factory preset file names must be collision-free; mode selection cannot rewrite neighboring-mode state.
10. Measure CPU, memory and UI redraw cost on Mac Studio M1 Ultra; do not invent performance claims in the final report.

---

# 8. COPY-AND-PASTE UNIFIED MASTER BUILD PROMPT

> **This section is the primary agent instruction.** Give the agent this complete file, or give it Section 8 plus the three preserved annexes. The annexes are requirements and detailed technical references. Where the old documents name three separate products, **this Section 1 product decision takes precedence**: only ONE VST3 target named `Boom Bap Mix` with the three main tabs.

```text
Act as a senior C++20 / JUCE 9 VST3 developer, audio DSP engineer, Mac plugin release engineer,
and meticulous premium macOS GUI designer.

BUILD A REAL WORKING macOS Apple Silicon VST3 audio effect called exactly "Boom Bap Mix".
The ONE installed plugin must open with a polished title "BOOM BAP MIX" across the top
and THREE prominent selectable main tabs directly under it:

[ DRUM MIX ] [ SAMPLE MIX ] [ BASS MIX ]

Each main tab changes the actual active processing mode. Each mode has its own title,
fully functional custom macro panel, advanced sub-tabs, DSP chain, presets, analysis,
stored settings, automation namespace and meter/visuals. Each Studio One channel/bus
can host a separate INSTANCE of the same single VST3 and choose its own main mode.
Use one stereo main input/output with an optional auxiliary sidechain.
Do not interpret three tabs as three independent audio inputs.

PRIORITISE: native macOS arm64, Mac Studio M1 Ultra, Studio One 7, excellent Retina GUI.
Then macOS Universal 2, optional AU, then Windows. Use C++20, JUCE 9.0.5 stable
(or pinned validated newer compatible version), CMake and Xcode.

DESIGN: original 'Midnight Copper Studio' look; graphite, warm copper, cream type,
vector knobs, large legible values, responsive panels, real data views, scoped presets,
accurate GR/VU/peak meters and a premium studio product finish. No fake graphical controls.
Every control must change the DSP or a meaningful real parameter.

DRUM MIX: preserve complete original source spec, 8 macros PUNCH/WEIGHT/SNAP/DUST/
WARMTH/GLUE/CRUSH/TIGHT, multiband transient/body/decay, musical EQ, low weight,
VCA glue and detector HPF, vintage sampler, tape/transformer/tube, parallel crush,
phase-coherent mixing, analysis, and >=16 unique presets.

SAMPLE MIX: preserve complete original source spec, 8 macros DUST/WARMTH/FILTER/
BODY/WOBBLE/SPACE/WIDTH/POCKET, explicit 3-way Bass Role, sampler conversion,
source-speed colour, vintage filtering, vinyl wear, wow/flutter, amp/cab, filtered
sample-bass lane, rack multiFX, 16-step gate, stereo controls, independently routed
SIX-mode REVERB and SIX-mode DELAY (tempo sync, return filters, saturation,
feedback safety, ducking, signal-accurate delay taps), and >=42 unique presets.

BASS MIX: preserve complete original source spec, 10 macros WEIGHT/WARMTH/THUMP/
TIGHT/GRIT/BODY/PLUCK/FILTER/KICK SPACE/BLEND, source-dependent record LPF,
fundamental/harmonics, envelope/levelling, sampler/tape/amp/transformer colour,
mono-low foundation, correctly connected optional external kick sidechain and >=36
unique presets. Bass processing is an AUDIO EFFECT, not a MIDI instrument in V1.

MAGNETIC DYNAMICS is REQUIRED in DRUM and SAMPLE, with independent mode-specific
parameter state. Build its three real stages: linked VCA compressor (ten paired
Timing settings, ratio/threshold/makeup), three distinct time-windowed Flux transient
rounding modes (Eisen wide, Kobalt medium, Nickel narrow, zero intensity neutral),
and ONE transformer-inspired output stage with genuine level-dependent nonlinearities.
It is NOT tape processing. It may replace Drum Glue by default, must not blindly stack
compressors, and is before Sample's parallel reverb/delay sends by default. Make an
original responsive VU+GR interface. Don't claim exact Magnetismus 2 measurement
without actual controlled hardware comparisons.

TECHNICAL: one stable plugin identity, separate automation prefixes global./drum./
sample./bass., versioned session serialization of ALL three modes and selected tab;
macOS real-time safety (no heap alloc/lock/disk/UI on audio thread), parameter
smoothing, bypass/crossfade, oversampling on nonlinear stages, no unwanted aliasing,
phase-coherent parallel processing, accurate reported latency, sidechain negotiation,
true signal metering, mono/stereo correctness, tail lifecycle, 44.1–192 kHz tests.
Three simultaneous instances in Studio One must work on drum/sample/bass buses.

IMPLEMENT IN PHASES, not just a plan. Start with a loadable macOS arm64 VST3 and
working tabs + state. Then complete DRUM vertical slice, shared colour and Magnetic
Dynamics, full SAMPLE including reverb/delay, full BASS with sidechain, final UI,
94+ real presets, automated DSP tests, Studio One host validation and packaging.
Compile/test after each milestone; capture commands, outputs and screenshots.
Never claim a build, host run, hardware emulation or measurement was verified if not.

READ AND IMPLEMENT ALL DETAILS FROM THE THREE FULL PRESERVED SOURCE ANNEXES.
Where an annex says to build a separate Drum Mix, Sample Mix or Bass Mix VST3,
reinterpret it as a corresponding mode inside this single Boom Bap Mix VST3.
Keep each original sonic feature, mode-specific advanced control, validation criterion
and preset; only replace product boundary, plugin packaging and the top-level GUI.
No fake placeholders, no simplified generic one-knob saturation substitutes.

The deliverable is a functional VST3, complete source, CMake, documentation,
reproducible build commands, screenshots, test results, preset bank and known issues.
If a capability cannot be fully validated in the current environment, implement
what can be implemented and explicitly mark the remaining verification gap.
```

---

# 9. CONFLICT RESOLUTION — WHAT TAKES PRECEDENCE

The original documents were written for **three stand-alone plug-ins**. They are preserved below word-for-word for technical completeness. When requirements disagree, use this order:

1. **This master plan** decides single-product identity, three top-level selectable audio-processing tabs, shared UI, routing, parameter namespaces, packaging and Mac-first rollout.
2. **The detailed source annex belonging to a mode** controls that mode's DSP, features, UI content, preset names, starting values, research and historical caveats.
3. Shared modules are **one implementation with independent mode parameter/state instances**, not three duplicated algorithms. A feature that is specific to one mode is not quietly deleted or forced into all other modes.
4. Keep original source hardware claims cautious. The verified Magnetismus 2 has **one** output transformer and the three Flux choices are **time-window modes**, not transformers.
5. GUI sizing from each standalone spec becomes design guidance; combined root app needs a unified responsive window, not three independent and conflicting fixed window dimensions.
6. The multiple standalone product-specific build prompts inside the source annexes are **subordinate reference material**, not instructions to output three separate products.
7. Drum no-swing/isolated-stem limits, sample no-impossible-live-slicing limits, and Bass no-fake-instrument limits remain binding; new tabs do not change audio physics.

---

# 10. SOURCES AND SOURCE-PRESERVATION POLICY

This consolidated file incorporates the complete original specifications without trimming any detail:

- `Drum_Mix_VST3_Development_Prompt.md` — 9,209 source words; full drum analysis, algorithms, GUI, Magnetic Dynamics and build prompt.
- `Sample_Mix_Boom_Bap_Sample_Bus_VST3_Development_Prompt.md` — 17,176 source words; full sample analysis, detailed period reverb/delay, 1990s additions, Magnetic Dynamics and build prompt.
- `Bass_Mix_1990s_Boom_Bap_Bass_VST3_Development_Prompt.md` — 7,716 source words; full bass research, dynamics, kick management, UI, 36 presets and build prompt.

**Research / official developer sources checked 11 November 2026:**

- JUCE releases and documentation: <https://juce.com/download/> ; <https://github.com/juce-framework/JUCE/blob/master/CHANGE_LIST.md>
- Steinberg VST3 multiple bus and sidechain design: <https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Change%2BHistory/3.0.0/Multiple%2BDynamic%2BIO.html>
- Steinberg VST3 SDK: <https://github.com/steinbergmedia/vst3sdk>
- Tegeler Magnetismus 2 functional layout: <https://www.tegeler.com/en-US/MAG2>
- Tegeler Magnetismus 2 tape-like response explanation: <https://www.tegeler.com/en-US/News/Details/189>

All additional research citations and mixing reference links from the existing three documents are retained within the intact annexes.

---

# ANNEXES — COMPLETE ORIGINAL TECHNICAL SPECIFICATIONS (UNABRIDGED)

The three annexes below preserve the actual original text in full. These are **not separate release instructions**; they form the detailed technical requirements of the corresponding tabs in **Boom Bap Mix**. Disregard any old product-boundary statement that conflicts with Sections 1 or 9 above; preserve the sound, algorithms, UI content, test criteria and presets.



---

# ANNEX A — DRUM MIX: COMPLETE ORIGINAL SPECIFICATION

**Preserved source:** `Drum_Mix_VST3_Development_Prompt.md`  
**SHA-256 of original UTF-8 text:** `dc053bae195ad847deca87e343bc32dff3c0882bf8f033e7d6d88eb8159fe477`  
**Source text begins below, unchanged.**

# DRUM MIX
## Boom-Bap Stereo Drum-Bus Processor — Deep Analysis and AI Development Prompt

**Document date:** 11 November 2026  
**Product name:** Drum Mix  
**Deliverable:** A real, working **VST3 audio effect**, not a mock-up  
**11 November 2026 revision:** Added optional **Magnetic Dynamics** three-stage Magnetismus 2-inspired VCA / Flux transient rounding / output-transformer engine, dedicated Mac UI and dedicated presets.  
**Primary target:** **macOS Apple Silicon (arm64)**, especially an M1 Ultra Mac Studio, tested in **Studio One 7 for macOS**  
**Secondary targets:** macOS universal binary (arm64 + x86_64), then Windows 11 x64 after the Mac VST3 is validated  
**Required plugin format:** VST3 on macOS. **Optional:** Audio Unit (AU) from the same DSP source for Logic Pro  
**Implementation:** Modern C++20, JUCE 9 (pin a verified stable release), CMake + Xcode/Apple Clang, polished Retina-ready native JUCE GUI  
**Scope:** Stereo drum-bus processing. No sample library, instrument, MIDI generator, beat maker, or DAW required.

---

# PART A — DEEP AUDIO DESIGN ANALYSIS

## A1. What “boom-bap drums” actually means

Boom-bap is an aesthetic, not a single transfer function. Familiar traits include:

1. **Kick weight:** an audible, fairly short low-frequency body, generally with useful energy somewhere in the 50–100 Hz area; exact range depends on the source and arrangement. Kick beater/attack can live in the midrange. Thick does not mean unlimited sub-bass.
2. **Snare authority:** a strong transient, body in the lower mids, and a crack in the upper mids. The snare often reads as loud and close even if the mix is not heavily limited.
3. **Hats that support rather than dominate:** controlled upper-frequency brightness, modest grit and a naturally integrated relationship with the kick and snare.
4. **Harmonic density:** distortion, analogue stages, converters, resampling and/or clipping can change the perceived weight, presence and texture of drums. Each has different spectra and dynamics.
5. **Cohesion:** bus compression and common coloration make different samples feel part of one drum kit. Compression timing changes the apparent groove.
6. **Dynamic contrast:** solid attacks followed by body, followed by space. Heavy compression can remove the very quality we are trying to create.
7. **Character and restraint:** different records emphasize crunchy SP-like sonics, warmer MPC-like sonics, raw breakbeats or relatively clean, hard-hitting drums.

**The most important insight:** A drum bus contains overlapping instruments. A stereo insert cannot reliably isolate a kick, snare and hats simply by filtering their frequency bands. Therefore the plugin should perform **frequency-aware processing**, not pretend to offer perfect source separation. Wording in UI must reflect this limitation: use labels such as *Kick Weight*, *Snare Presence* and *Hat Dust* as perceptual controls, not claims of stem separation.

### What is possible on a bus

- Change broad spectral balance and resonances.
- Change low, mid and high transient envelopes independently to a degree.
- Compress in ways that favor punch and reduce pumping.
- Add separate harmonics to selected frequency regions.
- Recreate converter-inspired and analogue-inspired texture.
- Shorten/lengthen perceived low-frequency tails with envelope processing.
- Increase perceived density, punch, cohesion and controlled grit.
- Provide intelligent presets and level-matched comparisons.

### What is not reliably possible on a bus

- Move one snare hit off the grid without affecting other simultaneous sounds.
- Add authentic human timing or MPC swing to already mixed stereo audio without invasive, artifact-prone separation/time manipulation.
- Independently tune each kick and snare in a mixed loop.
- Restore transients clipped away before the plugin input.
- Make poor source samples indistinguishable from a specific producer or sampler.

**Explicit out-of-scope for V1:** a “swing” knob or fake stem separation. Keep groove-sensitive compression instead. A later experimental loop-slicing mode could be considered as a separate product feature if there is demand.

## A2. Psychoacoustics of punch, weight and loudness

- A **transient** is a short-term increase in signal energy; its perception depends on spectral content and the energy following it.
- **Crest factor** (peak relative to RMS, over a defined window) is one helpful measurement, not a universal target. Increasing crest factor can make a hit sharper yet less dense; decreasing it can make a drum louder yet duller.
- **Kick weight** is determined by spectral energy, decay, pitch, harmonic audibility and how the kick interacts with the bass line. A broad +6 dB boost at 60 Hz on an already bass-heavy loop often worsens clarity.
- **Snare impact** uses upper-mid transient information plus lower-mid body. Excessive top-end clipping can turn the snare into a brittle click.
- **Harmonic generation** can make a kick audible on smaller speakers by adding content above the fundamental, provided the extra harmonics are controlled.
- **Parallel compression** adds average energy while preserving a dry transient pathway, but dry/wet latency and phase alignment are mandatory.
- **Level-matched A/B** is essential: almost any change that is merely louder will seem initially better.

## A3. Frequency-aware drum-bus processing

Implement three broad, user-adjustable regions with phase-coherent recombination:

| Region | Default crossover concept | Primary job | Risks |
|---|---|---|---|
| LOW | roughly 25–140 Hz | kick mass, controlled decay, harmonic visibility | sub-bass buildup, distortion intermodulation |
| BODY | roughly 140 Hz–2.5 kHz | snare body, sample thickness, cohesion | boxiness, phase movement, masking |
| EDGE | roughly 2.5 kHz–Nyquist | attack, snare crack, hat texture | brittle clipping, noisy aliasing |

These are **not three independent instrument stems**. Let advanced users change crossovers with sensible bounds; test crossover and recombination nulls. Prefer phase-matched Linkwitz–Riley or a well-characterized minimum-phase crossover network. An optional linear-phase offline mode is only acceptable if full latency compensation and artifact testing are completed; it is not a prerequisite.

Low enhancement must blend dynamically with the original bass rather than continuously boost it. A frequency-selective saturator can often give a more convincing result than a large sine-oscillator enhancement.

## A4. Compression architecture

The centrepiece is a **stereo-linked VCA-style bus compressor**. Use transparent DSP with optional character rather than inaccurately claiming an exact hardware clone.

Key parameters:

- Threshold: -36 to +6 dBFS (input is calibrated by gain stage).
- Ratio: 1:1 to 10:1; default 2:1–4:1.
- Attack: 0.1–100 ms; begin with 20–30 ms for punch-preserving presets.
- Release: 20–1000 ms + Auto; typical starting region 80–160 ms, but adapt to tempo and song.
- Knee: soft to hard.
- Stereo linking: 0–100%; default 100%, with careful handling of the independent component.
- Sidechain HPF: Off, 40–250 Hz; begin near 90 Hz to prevent the kick fundamental from dominating the detector.
- Sidechain tilt / Punch detector: a separately designed detector weighting, not a copied or marketed implementation of a branded proprietary mode. Its purpose is to give the kick, snare and hat bands useful balance in the detector.
- Feed-forward first; if a feed-back mode is added, implement actual feedback detection, not merely new knob graphics.
- Parallel mix with sample-accurate wet/dry alignment.
- GR meter, auto release option, soft/medium/hard knee.

Implementation details:

1. Derive detector with peak/RMS or blendable envelope; document which detector mode is used.
2. Apply coefficients computed from actual sample rate (not block size); smooth controls and gain law.
3. Detect stereo safely using linked power or peak envelopes; avoid image motion and unstable pumping.
4. Enforce finite envelopes and stable gain coefficients on silence, transport jumps and parameter automation.
5. Keep default preset GR modest (typically 1–3 dB on calibrated suitable material). Presets must be tested on multiple drum loops with substantially different dynamics.
6. Provide a **Punch Protection** setting to limit excessive transient flattening, preferably by detector shaping, attack time and parallel blending rather than an opaque boost after compression.

References: API 2500 documentation describes feed-forward/feedback detection, sidechain weighting, and stereo link control; iZotope describes moderate compression and release timing on drum buses. Use the principles, not the names, trade dress or unverified claims of identical emulation.

## A5. Transient / sustain architecture

Three independently controlled perceptual dimensions:

- **ATTACK:** increase/decrease short-time transient emphasis, adjustable over at least -100% to +100%.
- **BODY:** increase/decrease post-transient body using envelope ratios or band-limited saturation.
- **DECAY:** control sustain/tail, particularly kick low-frequency tail and snare body; negative values tighten, positive values expand. Avoid hard-gate chop and avoid musical timing destruction.

Suggested implementation:

- Per band, compute fast and slow envelope followers with stable attack/release coefficients.
- Derive a normalized transient index from envelope disparity; map onto bounded dynamic gain.
- Smooth all gain changes with artifact-conscious control rates; avoid onsets becoming clicks.
- Do not indiscriminately increase the full treble band whenever the kick hits: this exaggerates hats.
- Provide transient preservation when following stages saturate or clip: after-wave-shaper transient behavior is part of evaluation.
- Protect overlapping kick+snare+hat events; do not promise independent control if signals collide.

Use a low-latency design for live monitoring and an optional lookahead mode for precision. Any lookahead requires properly aligned dry audio and correct host latency reporting.

## A6. Colour engines: distinct DSP, not cosmetic modes

### A. Warm Converter (MPC-like inspiration)

- Controlled quantization and benign conversion artifacts.
- Sample playback-style tone and reconstruction filtering.
- Preserve more top-end and perceived punch than the Crunch engine.
- Optional 12-bit-inspired nonlinear characteristic.
- **Do not claim it is an exact MPC60 hardware recreation unless calibrated against measurements of real hardware.**

### B. Dusty Sampler (SP-like inspiration)

Historical reference: the SP-1200 family uses **12-bit linear sampling at 26.04 kHz**, plus pitch and analogue filtering behaviors. For V1, model it as a creative **stereo-bus resampling texture**, with these independent controls:

- Pre-filter/anti-alias cutoff and steepness.
- Resampling to a user-selectable effective rate, e.g. 26.04 kHz inspired setting.
- Integer-depth quantizer around 12 bits, with optional dither.
- Hold/interpolation/reconstruction character with explicit aliasing controls.
- Output filtering and wet/dry mix.
- Preserve stereo phase consistency and avoid unintended wide stereo image degradation.
- Offer **Authentic-ish** and **Clean Reconstruction** paths; label accurately.
- The historical pitch-change artifacts generally come from **sample playback rate changes**. A fixed-rate stream-bus effect cannot automatically reproduce that entire workflow. Therefore do not label the effect as an exact SP-1200 clone.

Important DSP rule: A vintage intentional aliasing path is different from numerical aliasing introduced inadvertently by waveshapers. Treat them separately.

### C. Transformer Weight

- Low-order odd/even harmonic shaping with controlled asymmetry/hysteresis-inspired envelope behavior if supported by DSP tests.
- Gain-dependent saturation with smooth low-frequency response; protect DC offset with calibrated high-pass/DC removal.
- Distinct low, middle and upper band drive trims.
- Never assume a single static tanh curve exactly models a transformer.

### D. Magnetic Tape

- Frequency-dependent soft saturation, level-dependent transient smoothing, low-frequency head-bump-inspired response with controllable Q, gentle high-frequency compression/roll-off.
- Optional wow/flutter and hiss **off by default**, ideally absent from V1 unless convincingly implemented.
- Support tape speed *flavour* positions, but do not attach hardware-specific physical claims without measurement.

### E. Tube / Console Colour

- Smooth drive, adjustable even/odd harmonic balance, asymmetric transfer, bias and optional dynamic response.
- Tube-style character should be musically distinct from Tape and Transformer.
- The user can stack **one sampler texture** plus **one analogue colour engine** with independent drive and mix; do not oversaturate by default.

### F. Parallel Crush / Clip

- A separate parallel path including selectable hard clipping / soft clipping / compressed grit, with a high-pass in its detector or audio path as appropriate.
- Main output should not be forced into brickwall loudness; clipping is an optional artistic stage.
- High-quality antialiasing for nonlinear stages, including partial-band color paths.

**Critical:** Different engines must differ measurably in harmonic spectrum, frequency response, transient behavior and/or noise—not be one generic waveshaper with relabelled parameters.

## A7. Character EQ and low-end enhancement

Four-stage concept:

1. **Rumble cut:** optional 20–45 Hz high-pass with slope choice 12/24 dB/oct, off by default or 25 Hz on bass-light material. Ensure no exaggerated resonance.
2. **Kick Weight:** broad low-band emphasis, selectable centre around 45–110 Hz, ±6 dB; use subtle dynamic scaling, not blind static boosting.
3. **Body / Snare Presence:** broad tone shaping around ~180–300 Hz and ~2–5 kHz, with independent ±6 dB controls. Do not claim snare-only editing.
4. **Dust / Air:** shelf or low-pass around ~6–16 kHz, from neutral to notably rolled-off. Protect midrange crack.

Add **Low-End Control**:

- Detect energy distribution and approximate fundamental, not a single fixed “boom” frequency.
- Avoid generating resonant tails during silence or below sensible levels.
- Add sub energy only if requested and with bounded resonance / decay.
- Provide solo/meter for added low-frequency signal.
- Include phase/polarity validation, crossover testing and limiting safeguards.
- Make “Weight” increase audibility on small speakers via selective harmonics rather than only boosting 30–60 Hz.
- Offer Kick-Bass coexistence advisory in UI: the plugin does not listen to an external bass stem in V1.

## A8. Parallel signal routing and phase correctness

Proposed macro chain:

```text
INPUT (mono/stereo audio, primary stereo)
  -> Input Trim + DC / optional Rumble HPF
  -> Character EQ (pre)
  -> Three-band Transient / Body / Decay (phase-coherent)
  -> Sampler Texture [optional, independent blend]
  -> Tape / Tube / Transformer Colour [independent blend]
  -> VCA Stereo Glue (sidechain tilt + HPF)
  -> Low-End Enhance [controlled band-limited path]
  -> Parallel Crush / Density [phase + latency aligned]
  -> Finishing Tone / Damp
  -> Soft Clip / Safety Ceiling [optional]
  -> Output Gain / Metering
```

Dry bypass route is separately delayed to compensate for **all** internal lookahead, oversampling filters and any phase-critical parallel branches. All parallel paths must be explicitly latency matched. Host PDC is reported whenever a mode changes latency; changing processing quality during playback must either be glitch-free with correct host notification or require a clearly documented restart of processing. Off=actual bypass: with processing modules at unity and noise disabled, output should null with input after reported latency, to within floating-point tolerance.

A **Global Mix** crossfades latency-matched dry and wet signal with explicit pan law choice. Don't claim 50% linear wet/dry is a perceived loudness-neutral blend; gain-match the comparison separately.

## A9. Why an intelligent engine helps, and what it must not claim

Implement **Analyze (deterministic measurements, no machine learning required)**:

Measurements over a suitable rolling or capture interval:

- Input RMS; short-term loudness (if correctly implemented to BS.1770 principles); peak and optional true-peak.
- Crest factor with reported window definition.
- Three-band energy ratios and transient attack estimates.
- Low-end sustain/decay approximations (where individual kick events are sufficiently separable).
- Spectral centroid / upper-band energy; stereo correlation and width.
- Compression gain reduction, overdrive and clipping counters.

Recommendations should be descriptive and conservative:

- "Already bright — reduce Dust/Crunch or protect hat transients."
- "Heavy sub below 50 Hz — low enhancement should stay restrained."
- "Kick decay appears long — try Tighten."
- "Bus already highly compressed — preserve attack and reduce glue."

Rules must specify confidence/limitations, ignore silence and react to source dynamics. Do not market this as perfect 'AI mastering' or fabricated stem analysis. **Do not automatically change parameters while playing** unless the user explicitly chooses Apply. Optional adaptive controls must have bounded, smoothed movement and an off switch.

---

## MAGNETIC DYNAMICS — HARDWARE-INSPIRED CHARACTER ENGINE (REQUIRED ADDITION)

**Goal.** Add a selectable **Magnetic Dynamics** processor inspired by the **Tegeler Magnetismus 2** as a first-class module, not merely a tape-saturation preset or an extra `tanh` curve. It must recreate the hardware's *functional interaction* while being clear that sonic identity cannot be guaranteed absent hardware profiling.

### Verified hardware behaviour to model

1. **VCA compressor first**: Threshold, Ratio (from unity up to Limit), a **10-position coupled Timing** switch, and **Makeup Gain**. Published Timing endpoints span approximately **7 ms attack / 11 ms release** to **1.3 seconds attack / 4.5 seconds release**; the **eight intermediate pairs are not specified by the manufacturer's current product description** and must not be invented as hardware-accurate.
2. **Makeup Gain is also a drive control** into the following transient stage. Treat compression makeup and transient-stage operating level as causally linked in Hardware-style mode; show the gain-stage meter there.
3. **The Flux stage rounds transients rather than simply amplifying or attenuating sustain.** Three Flux modes alter the time window of the transient shaping: **Eisen (widest)**, **Kobalt (intermediate)**, **Nickel (narrowest)**. Flux **Intensity = 0** genuinely disables the shaping stage.
4. **An output transformer follows the transient stage.** It provides level-dependent colour/density, with an Output level control. The hardware does **not** have three Flux-mode transformers or a physical tape transport; tape wow, flutter, hiss, head bump and tape speed belong to the separate Tape engine, not this model.
5. **Two useful meters**: gain-reduction LEDs for the VCA; VU-style internal level meter for the transient operating point. Manufacturer guidance: aim loudest peaks around the internal 0 mark to affect mainly transients; stronger drive may affect the body and become aggressive. This meter is a **calibrated software reference**, not a claim of exact hardware dBu mapping.
6. **Useful without compression**: VCA off/unity + Flux and transformer on. Also useful with Flux off and just the compressor. Full bypass, stage-level bypass, and exact latency-matched parallel mix are required.

### DSP design, actual implementation requirements

- Processor graph: `Input -> linked VCA dynamics -> Makeup/Flux input drive -> time-windowed, level-dependent transient-rounding nonlinear stage -> transformer-inspired output saturation -> Output -> compensated dry/wet`.
- VCA: linked stereo detector with documented peak/RMS mode, soft/hard knee as needed, bounded ratio including Limit, accurate attack/release detector smoothing; 10 switchable **paired** Timing presets in hardware-style mode. Expose optional separate Attack/Release values in **Extended** mode without presenting them as original hardware controls. Timestamp/sample-rate independent interpolation; update coefficients without clicks.
- Transient rounder: combine short/long envelope detectors and derivative/flux estimation with a **stateful, signal-level-dependent nonlinear transfer law**. Process transient excursions differently from sustained harmonics using a finite, mode-dependent temporal window. Make envelope sensitivity, spectral response and nonlinear knee audibly distinct from a plain transient gain shaper or static soft clip. Prevent DC/overshoot and stabilize under dense polyphonic input. Flux-mode windows must be ordered `Eisen > Kobalt > Nickel`, but **do not claim measured window durations** until verified against the hardware.
- Transformer-inspired output: drive-dependent saturation and harmonic generation, memory/envelope-dependent modulation where beneficial, appropriate bandwidth and phase response, controlled LF intermodulation, energy conservation/level compensation and low-frequency handling. It is **one output stage**, never three Flux-selected physical transformers. Test drive/output interactions.
- Preserve the characteristic **tape-like rounding without inventing tape-machine functions**. Optional separate Tape engine remains independently selectable. This must still sound distinctive with all existing Tape/Sampler stages off.
- Oversample nonlinear stages at 2× or 4× selectable; avoid aliasing while retaining legitimate bass harmonics. Use DC blocking, denormal/NaN guards, smooth bypass and preallocated state. Keep processing realtime safe on Apple Silicon.
- Stereo: linked compression and default coherent L/R Flux processing to avoid stereo image drift; optionally adjust link in Extended mode with a correlation warning. Maintain stable and host-reported latency, aligned global wet/dry, deterministic offline renders.
- Gain staging: mark explicit `Input`, `VCA GR`, `After Makeup`, `Flux VU`, `Transformer Drive` and `Output`. When increasing Makeup Gain to drive Flux, let users reduce final Output and audition matched loudness; never auto-undo intentional coloration.

### Parameters and Mac-first UI

Place an elegantly styled **MAGNETIC DYNAMICS** page in the existing premium **Midnight Copper Studio** interface (not a photo of Tegeler hardware): brushed-charcoal panel, warm amber VU, copper knobs, precise segmented GR display, clearly labelled signal-path LEDs. Show the three stages in order, with animated but accurate input-to-output gain indicators and live envelope-contrast graph.

| Control | Requirement |
|---|---|
| Mode | Off / Magnetic Dynamics / Extended |
| VCA Enable | Independent on/off |
| Threshold | Full automatable compressor threshold |
| Ratio | Unity to Limit, showing actual numeric ratio or Limiting |
| Timing | 10 stepped coupled attack/release positions; label precise numbers **only after verification**; use `Fast 1`…`Slow 10` otherwise |
| Makeup / Flux Drive | One deliberately linked gain control in Hardware-style mode; optional explicit stage input trim in Extended |
| Flux Mode | Eisen / Kobalt / Nickel, with explanatory wide/medium/narrow transient-window captions |
| Intensity | 0–100%, where 0 is demonstrably neutral for the Flux stage |
| Transformer | On/Off plus optional Extended drive/calibration (do not claim hardware has a transformer bypass switch) |
| Output | Output stage level and harmonic drive interaction; provide additional final safety trim if necessary |
| Mix | 0–100% phase/latency-aligned dry/wet, a **software extension** not claimed as a hardware panel control |
| Metering | Live VCA GR LED + calibrated software Flux VU and separate final peak |

Use host-automatable stable parameter IDs such as `mag.enabled`, `mag.ratio`, `mag.timing_index`, `mag.flux_mode`, `mag.intensity`, `mag.makeup_gain`, `mag.output`, `mag.mix`. Save all states. A small help icon explains the complete signal flow and the fact that it is **not itself tape emulation**.

### Model-identification and testing plan

If the developer has access to a real Magnetismus 2 (local analog I/O or a legitimately accessible hardware test service), create **permissioned reference captures** at calibrated levels and all three Flux modes with: impulses/drum one-shots, multilevel sine sweeps, 2-tone IMD probes, sustained tones, step bursts, stereo L/R and full loops. Measure envelope recovery, spectrum/THD-vs-level, transient peak shape, timing, gain/stereo tracking and noise floor. Fit DSP parameters against *both* measurements and subjective level-matched listening. Respect test-source licensing. **No exact-gear emulation claim without this stage.**

Automated acceptance: mode independence and bypass nulls; `Intensity=0` changes no Flux audio; the 3 Flux settings yield measurably distinct time-window response; VCA off vs on; transformer low/higher drive harmonic difference; 10 timing indices are stable; predictable level vs makeup/output; distortion/aliasing, stereo correlation, no clicks with automation; latency-aligned 0/50/100% wet; replayable preset state; Mac arm64 host validation. Listen to level-matched low/medium/high dynamic source material. Reject a one-knob saturation approximation as incomplete.

### Drum Mix-specific behaviour and presets

- **Default position:** post-EQ/pre-final-clip, with Magnetic Dynamics optionally *replacing* the main Glue VCA. Never silently stack two strong full-band VCAs; make routing explicit: `REPLACE GLUE`, `STACK (advanced)` or `FLUX ONLY`.
- **Drum bus punch:** preserve kick body while gently rounding high peaks. Suggested audition target: 1–3 dB GR, moderate Flux Intensity, matching output level; no universal fixed threshold.
- **Snare Knock:** medium/narrow window to make snare spikes denser without removing crack; verify cymbals remain natural.
- **Breakbeat Smasher:** deliberately aggressive VCA drive and transient rounding for old-school breaks, with clear level and distortion warnings.
- **Drum preset additions:** `Magnetic Tight Knock`, `Magnetic Wide Punch`, `Magnetic Break Smasher`, `Flux-Only Drums`. Add these on top of the existing 12 presets (minimum **16**); store genuine distinct parameter states and equalized loudness where practical.
- Define interaction with the existing `GLUE` and `WARMTH` macros: avoid double-driving duplicate colour and compressor paths; expose clear linkage and routing. Regular Drum Mix Tape must remain a separate optional processor.

### Source accuracy and naming

- Manufacturer product and verified signal path: https://www.tegeler.com/en-US/MAG2
- Manufacturer explanation of tape-like sound **without tape**, and **one output transformer**: https://www.tegeler.com/en-US/News/Details/189
- This is a **Magnetismus 2-inspired processing model**, not a verified component-level clone. Never represent algorithms, dial mappings, time constants beyond manufacturer-disclosed endpoints, impulse responses or transformer behaviour as exact without reference-unit measurements. Do not use Tegeler artwork, trade dress or logo; release UI should use the original descriptive name **Magnetic Dynamics** and mention inspiration only in appropriate technical documentation, subject to normal trademark review.

---

# PART B — THE COPY/PASTE MASTER PROMPT FOR A CODING AGENT

> **Paste this entire section into Claude Code, Cursor Agent, Codex, or another coding agent running on your Apple Silicon Mac.** It is a direct implementation request. The agent must inspect and modify files, compile, run tests, and report evidence—not just produce an architecture proposal.

## ROLE

You are a senior audio DSP engineer and C++ plugin developer building a production-quality VST3 plugin named **Drum Mix**. You understand JUCE 9, real-time audio safety, professional plugin interfaces, oversampling, nonlinear modeling, phase-coherent multiband processing, compressor topology and drum-bus mixing. Work as an implementation engineer, not a product pitch writer.

## NON-NEGOTIABLE PRODUCT REQUIREMENTS

1. Build a **functional stereo audio-effect VST3 plugin**, named exactly **Drum Mix**, processing a complete drum bus. It must pass actual audio through functioning DSP; not placeholder knobs, mock algorithms or silent stubs.
2. Platform priority is strictly **macOS native Apple Silicon (arm64)**, with **Studio One 7 on macOS** as the first target host. Build and test on the actual Mac first. Support **M1 Ultra** as the principal performance reference. Deliver a macOS `.vst3` bundle before any Windows work. After macOS arm64 is proven, optionally create a **Universal 2 (`arm64;x86_64`)** bundle and an **AU** version if the architecture permits; only then port/test **Windows 11 x64**. Do not compromise macOS UX, packaging, QA or release readiness to prioritise Windows.
3. Use **C++20**, JUCE **9 stable pinned version** and CMake (minimum as required by selected JUCE). Check currently installed dependencies and exact API availability before writing code. JUCE 9.0.5 was announced 6 November 2026; verify its actual release tag. Document applicable JUCE licensing and third-party dependencies.
4. Provide a **premium, deliberately art-directed, Retina-sharp, resizable macOS-native JUCE GUI** matching the detailed visual contract below. UI quality is an acceptance criterion, not an optional polish task. Avoid browser-based UI or network services. Plugin must work offline.
5. The plugin must be genuinely useful on **full stereo drum buses**, not just solo kicks/snares. Do not fake source separation, swing, transient isolation or analogue emulation accuracy.
6. All plugin parameters must be host-automatable, saved/restored in sessions, and have stable parameter IDs. Presets must restore reliably after host restart.
7. Perform **no dynamic allocation, mutex locking, file I/O, network calls, console logging or heavyweight UI operations inside `processBlock`**. Preallocate buffers, smooth parameters, guard non-finite values and denormals.
8. Add realistic CPU budgets and test at 44.1 / 48 / 96 / 192 kHz, multiple block sizes, mono and stereo if supported. Avoid unconditional 8x processing as the default.
9. **Prove the result by building and testing the actual macOS arm64 VST3 in Studio One 7.** Never say "compiled", "passed" or "verified" without a command output/log or direct host result to support it. If no compiler or DAW is available, implement and report precisely which tests remain unverified.
10. Don't stop after generating a plan; implement the project in coherent milestones and fix compiler errors/test failures.

**Mandatory magnetic processing:** The optional **Magnetic Dynamics** module described below is in scope for this build. It is a Magnetismus 2-inspired three-stage VCA/Flux/output-transformer model, not a tape preset. All controls and Mac GUI shall be functional and independently testable.

## REQUIRED PRODUCT CONTROLS

### Main macro panel

| Macro | Range / semantic direction | What it must actually affect |
|---|---|---|
| PUNCH | 0–100 | frequency-aware attack/body contrast and optional punch-safe compressor guidance |
| WEIGHT | 0–100 | controlled low band EQ and low harmonics, with smart safeguards |
| SNAP | 0–100 | upper-mid transient emphasis; not a separate snare stem |
| DUST | 0–100 | sampler character, softened treble and grain, not indiscriminate broadband noise |
| WARMTH | 0–100 | tape/transformer/tube colour in a restrained, weighted way |
| GLUE | 0–100 | VCA compression threshold/ratio/mix with safe attack/release mapping |
| CRUSH | 0–100 | independent parallel saturation/clipping density path |
| TIGHT | 0–100 | shorten low-frequency and midrange sustain, with bounded reduction |
| OUTPUT | -24 to +12 dB | explicit final output trim |
| GLOBAL MIX | 0–100% | phase/latency aligned original vs processed blend |

Design the macro system as **a deterministic mapping from macro values plus advanced user offsets to final DSP parameters**. Do not mutate underlying advanced parameters every audio block. Ensure automation and session restore behave predictably; clearly show final values in the advanced screen.

**Magnetic Dynamics**: add a dedicated performance toggle and advanced panel as specified in the **MAGNETIC DYNAMICS** section. Main-page small strip: `[MAGNETIC] [flux type] [intensity] [meter] [bypass]`, always connected to functioning DSP.

### Detailed advanced panel

**Input & Tone**
- Input Trim (-24…+24 dB)
- HPF (Off, 20…45 Hz) / slope
- Kick Weight frequency (45…110 Hz), gain (-6…+6 dB), Q/shelf shape
- Body frequency (150…500 Hz), gain (-6…+6 dB)
- Snare Presence frequency (1.5…6 kHz), gain (-6…+6 dB)
- Dust low-pass or shelf (6…18 kHz), gain/depth

**Transient**
- Low Attack, Low Body, Low Decay
- Mid Attack, Mid Body, Mid Decay
- High Attack / High Sustain
- Crossovers (or fixed defaults with advanced adjustment)
- Transient amount and safety limits

**Sampler**
- Mode Off / Warm Converter / Dusty Sampler
- Effective rate, bit depth, reconstruction-filter character
- Aliasing character / dither choice (clearly labeled)
- Sampler mix

**Colour**
- Mode Off / Tape / Transformer / Tube-Console
- Input Drive, Bias/Harmonic Balance, Tone, Output Trim, Mix
- Low/Mid/High saturation weighting (advanced)
- Magnetic Head-Bump Amount/Frequency/Q (bounded)

**Glue**
- Threshold, Ratio, Attack, Release, Auto Release, Knee
- Sidechain HPF, Detector Tilt, Stereo Link
- Makeup Gain, Mix, Meter

**Parallel / Final**
- Crush Type, Drive, Mix, Band Focus, Tone
- Low Enhancement frequency (40…100 Hz), Amount, Decay, Solo, Enable
- Finish Damp / Output Tone
- Safety Clip Enable, Softness, Ceiling and optional true-peak metering
- Oversampling (Off / 2x / 4x / 8x optional), Quality (Realtime / Render)
- A/B, Level-Match, Bypass, Reset, Undo/Redo if feasible

**Safety behavior:** every amount control should do something audible at representative input levels; bypassing a stage must be accurate and should not unexpectedly change level. Default settings must never clip hard without user action. All value ranges and units must be visible in the UI or tooltip.

## REQUIRED PROCESSING MODULES AND ALGORITHMIC ACCEPTANCE

### 1. Input and Output

- Process planar float buffers; JUCE APIs as appropriate. Handle mono/stereo layout safely.
- Add dB-to-linear helpers, sample-rate-dependent smoothing, DC removal, clipping/NaN guards.
- Track sample peak and RMS, stereo correlation. Optional true-peak meter at adequate oversampling.
- Bypass must be musically honest: identical audio after latency matching when all processing is off.

### 2. Character EQ

- Implement stable, sample-rate-correct TPT SVF or bilinear-transform biquads. Check response at multiple rates and gain settings.
- Smooth coefficient changes without zippering; prevent instability under extreme parameter automation.
- Use broad tonal curves by default, with narrower precision only in advanced settings.

### 3. Multiband Transient / Body / Sustain

- Low/body/edge split, with phase-consistent recombination.
- Construct fast/slow envelopes per band and output bounded gain curves.
- Protect the kick attack from inadvertently raising the simultaneous hat level too much.
- Prevent thumps on parameter jumps and musical releases; test impulse and multi-hit material.
- Ensure bypassed multiband path has a correct recombination/null response.

### 4. Sampler Colour

- **Warm Converter:** mild quantization nonlinearity and controlled conversion tone.
- **Dusty Sampler:** continuous-time bus resampling effect with 12-bit/26.04 kHz historical inspiration; implement anti-alias, quantizer, optional dither, reconstruction filtering, bounded intentional aliasing and level matching.
- Use honest names/descriptions. Do not claim bit-exact behavior of any commercial sampler.
- Avoid decimating directly at the DAW sample rate with no appropriate resampling treatment.

### 5. Analogue Colour

- Provide distinct Tape, Transformer and Tube-Console engines with measured harmonics and different transient/frequency behavior.
- Begin with reproducible, stable DSP, then improve fidelity through controlled calibration; don't block release on unlicensed circuit schematics.
- Disable denormal-inducing state during long silence and restore cleanly after transport restarts.

### 6. Glue Compressor

- Actual VCA-style gain cell and envelope detector with stereo link.
- Sidechain HPF and frequency weighting; linked/unlinked modes must have documented trade-offs.
- Compressor should preserve attack when configured for punch; it must not pump severely on normal presets.
- Provide measured gain reduction and input/output meters.

### 7. Low-End Engine

- Add controlled energy around a tunable frequency without uncontrolled self-oscillation.
- Prefer harmonics and envelope-aware bass shaping before synthesized resonant low-frequency reinforcement.
- Measure/visualize added low-frequency component and expose a solo toggle.
- Verify phase and bass cancellation behavior with stereo and mono downmix.

### 8. Parallel Crush and Finishing

- Parallel distorted signal with explicitly compensated latency / crossover phase.
- Optional soft clip at output; no mandatory loudness maximization.
- Avoid clipping the output unless explicitly requested; clear clipping indication.

### 9. Oversampling

- Oversample nonlinear stages selectively using JUCE's DSP Oversampling or validated equivalent.
- Provide stable 2x and 4x, optional 8x for offline render.
- Set up oversampling buffer sizes in prepareToPlay, not processBlock.
- Recalculate/report host latency and align dry paths.
- Distinguish intentional vintage sampler aliasing from unintentional DSP aliasing.

### 10. Magnetic Dynamics — VCA, Flux rounding and output transformer (HIGH PRIORITY)

Implement the **complete MAGNETIC DYNAMICS contract above**, including all three real independently controllable stages, 10-position linked Timing, three ordered Flux windows, makeup/Flux drive interaction, output-transformer colour, live VU/GR metering, an original premium UI and full realtime/host automation and tests. Use an independent DSP module, not the existing Tape class renamed. Expose a `REPLACE GLUE` path to avoid two cascaded compressors by default. Include 4 new presets (at least 16 total). Do not advertise an exact Magnetismus 2 clone without properly calibrated reference comparisons.

## GUI SPECIFICATION — PREMIUM MAC-FIRST PRODUCT DESIGN (REQUIRED, NOT OPTIONAL)

Create a **distinctive, premium, beautiful studio tool** called **DRUM MIX**. Aim for the visual quality and control legibility of an expensive boutique hardware processor translated into a modern audio plugin, not a generic JUCE demo, utility settings panel, or screenshot of a hardware clone. The UI must be a **working, editable, parameter-bound JUCE interface**, not a background image with fake knobs. Every light, trace, meter and value must reflect actual state.

### Visual direction: “Midnight Copper Studio”

- **Personality:** solid, purposeful, tactile, warm, premium and understated. Blend 1990s hip-hop sampling heritage with precision mastering-tool clarity. Avoid cliché graffiti, spray paint, glowing RGB, fake rusty textures, giant screws or imitations of famous commercial products.
- **Palette (design tokens, adjust contrast empirically):** app backdrop `#101316`, panel `#1B2025`, raised surface `#252B31`, hairline `#343A41`, primary text `#F0EBE2`, secondary text `#A7AEB5`, accent warm copper `#D8A16B`, understated meter green `#77CBA8`, and red `#E46C64` **only** for actual clipping or errors. Warm copper indicates the selected control/active processing; neutral greys define structure. Do not spray the accent everywhere.
- **Typography:** clean, beautiful and consistent with macOS (system typography where licensing and availability permit; bundle only properly licensed fonts). Bold, tracked `DRUM MIX` wordmark; clean readable parameter labels; large numerical values with units; restrained tiny uppercase section captions. Never rely solely on thin low-contrast grey labels.
- **Geometry:** precision spacing on an 8 px grid; rounded rectangular modules (10–14 px corner radius), fine separators, subtle inner highlights, tasteful realistic shading on rotary knobs; no excessive bevels or skeuomorphism.
- **Microdetail:** softly illuminated rings for active macro values; amber-white ticks; only light shadowing; purposeful hover/focus/pressed states; understated, real LED-like indicators. Animation should be smooth but optional and low-CPU.
- **Branding:** custom DRUM MIX wordmark and a compact original visual emblem referencing a drum waveform. Do not use or copy brand logos, hardware faceplates, trade dress, third-party fonts without license, or copyrighted reference artwork.

### Layout and hierarchy

**Default window:** approximately **1280 × 780 logical points**, optimized for a Mac Studio 27–32-inch display and Studio One plugin-window constraints; resizable down to approximately **980 × 620**, expandable to around **1800 × 1100**. Minimum dimensions must be validated against the actual layout. On Retina screens, use logical coordinates with crisp vector rendering at 2× scaling; test ordinary/non-Retina scaling as well.

```text
╭──────────────────────────────────────────────────────────────────────────────╮
│ DRUM MIX  / BOOM-BAP BUS     PRESET  [90s East Coast ▾]   A/B  ↶  ↷   ● ON │
├──────────────────────────────────────────────────────────────────────────────┤
│   INPUT meter       IMPACT VIEW / TRANSIENT + SPECTRAL DISPLAY       OUTPUT  │
│   L ▏▏▏           original vs processed overlay; actual DSP data    ▏▏▏ L  │
│   R ▏▏▏          peak, density, low/body/edge, optional freeze        ▏▏▏ R  │
├──────────────────────────────────────────────────────────────────────────────┤
│     PUNCH       WEIGHT        SNAP        DUST        WARMTH       GLUE      │
│      ◉            ◉            ◉           ◉           ◉           ◉       │
│     CRUSH        TIGHT         [ GLOBAL MIX ◉ ]       [ OUTPUT dB ]         │
├─────────────────────────┬────────────────────────┬──────────────────────────┤
│ WEIGHT + TRANSIENT      │ GLUE / VCA             │ COLOUR                   │
│ low-end freq + decay    │ threshold / ratio      │ sampler / tape /         │
│ attack / body           │ attack / release       │ transformer / tube       │
│ subtle visual envelope  │ real GR LED bar        │ drive / mix              │
├─────────────────────────┴────────────────────────┴──────────────────────────┤
│ [BASIC  ADVANCED]   [ANALYZE]  [LEVEL MATCH]  [BYPASS]    2×   CPU   LATENCY │
╰──────────────────────────────────────────────────────────────────────────────╯
```

The diagram is *composition guidance*, not a demand to pack everything into one tiny row. If available width is insufficient, gracefully change into two columns or a tabbed advanced layout, **never overlap, truncate, clip or shrink controls below usability**.

### Main “Performance” page — genuinely delightful workflow

1. **Header:** logo and concise subtitle; large accessible preset chooser with category and favourite state; A/B snapshot switch with obvious active state; undo/redo; one-click global bypass; compact CPU/latency indicator if space permits.
2. **Hero visual (center):** `IMPACT VIEW`, a custom GPU-independent, efficiently rendered, **real-data visualizer**. Draw an informative level-aligned before/after waveform envelope overlay (no fake oscilloscope), 3-band energy representation and current gain reduction. Let users choose `Punch`, `Spectrum`, `Dynamics` modes. Add a pause/freeze button and honest legend. Small volume meter at each side with peak hold and clip indicator.
3. **Macro control deck:** **PUNCH, WEIGHT, SNAP, DUST, WARMTH, GLUE, CRUSH, TIGHT**. Each custom large rotary control needs elegant value arc, tick marks, prominent drag response, double-click reset, mouse-wheel with modifier/fine adjustment, keyboard operation, editable value, tooltip explaining what it does *on a full stereo bus*, automation indicator and small numeric readout. Choose a restrained, consistent visual language, not a row of stock rotary sliders.
4. **Character center modules:** `IMPACT` (transient + bass envelope), `GLUE` (VCA transfer/GR and timing), `COLOUR` (sampler/analogue types + blended drive). Provide meaningful information even in the basic view: 2–4 carefully chosen controls per card, with `DETAILS` opening the advanced page in the same window.
5. **Footer:** Analyze button, level-matched A/B toggle, detailed device status, 2×/4× quality choice, global dry/wet and output trim. Active stage status must be obvious without exposing an overwhelming wall of controls.

### Advanced page — engineered, not crammed

Use category tabs `TONE`, `TRANSIENT`, `SAMPLER`, `ANALOGUE`, `COMPRESSOR`, `PARALLEL`, `OUTPUT`. Provide a persistent mini-meter and quick-return Basic button. Each page uses cohesive signal-flow labeling and one contextual response plot that responds to the actual parameters (EQ response, compressor curve, harmonic spectrum **if measured/rendered**, sidechain curve, etc.). Controls must retain identical values when switching pages. Avoid large needless decorative visuals that hide important controls.

### UX and interaction standards

- Crisp native vector components and anti-aliasing. Implement a shared `LookAndFeel`, reusable `RotaryKnob`, `ValueLabel`, `SegmentControl`, `ModuleCard`, `Meter`, `ImpactView`, `PresetBrowser`, `Tooltip`, and `StatusBar`. Avoid fragile one-off pixel positioning.
- Fully resizable JUCE UI with layout constraints, minimum editor size, preserved resize state per instance, and no flicker on macOS display changes/Retina scaling; use current JUCE APIs appropriate to the pinned version.
- Respect dark UI aesthetics while retaining high text contrast, adequate hit areas, keyboard focus navigation and distinguishable colour-blind-safe states; test trackpad, mouse and keyboard on Mac.
- Prefer system-friendly frame and redraw timing (e.g. ~30 Hz UI refresh for meters, less for idle); **no audio-thread painting, no allocation on audio thread and no lock contention from GUI meters**. Cache static graphics; no dependency on OpenGL or a browser engine that destabilizes plugin hosts.
- Controls must use **stable APVTS/parameter attachments**. Right-click / control-click should preserve host parameter menus where available. Support double-click-to-default, shift/option-fine adjustment, typed value entry, keyboard focus and meaningful tooltips.
- Never cause gain jumps from selecting a tab or preset preview. Preset selection should apply explicit smoothed transitions while keeping stable automation semantics; show when a preset is modified.
- Input, output and GR meters must use actual DSP values, with sensible decay/peak hold and dB scales. If the hero view has a before/after comparison, its measurements must reference clearly defined points in the audio path and use correct alignment.
- Provide **three UI quality gates**: (1) a visually coherent default window at native resolution, (2) a readable compressed window at minimum size, (3) pixel-sharp Retina rendering at 2×; save screenshots of all three plus one Advanced view for review. Inspect screenshots and fix any poor alignment, clipped labels, illegible font or visual inconsistencies.
- A polished interface is part of **Milestone 1**, not a disposable final-stage addition. Core look-and-feel, header, meter and macro deck must exist alongside the first working DSP build, then be progressively refined.

**UX success criterion:** On launch, the product should clearly look like a credible premium audio plugin, and in fewer than 10 seconds a user should be able to choose a boom-bap preset, increase punch, adjust glue, see gain reduction and compare at matched loudness—without opening Advanced.

## PRESETS — CONTENT AND TEST EXPECTATIONS

Ship at least these **12 useful, genuinely distinct** factory presets **plus four Magnetic Dynamics presets (at least 16 total)**, and include parameter values in the source as data:

1. Default Clean Glue — least invasive.
2. 90s East Coast Punch — close, strong kick/snare, mid-forward, moderate grit.
3. Dusty Vinyl Break — filtered highs, restrained transients, texture.
4. Hard Underground — forceful snare and low-mid harmonics, parallel density.
5. Warm Sampler — converter-style character, dark but still present.
6. SP-Inspired Crunch — more aggressive, intentionally creative resampling texture.
7. Round Low-End — controlled, thick, short low-frequency weight.
8. Snare Forward — upper-mid and body presence without excessive hats.
9. Live Break Glue — natural dynamics and room preserved.
10. Magnetic Tape Knock — tape-flavoured transient rounding and low emphasis.
11. Modern Boom Bap — lower noise/grit, better extension and punch.
12. Extreme Lo-Fi — intentional creative effect, clearly not a default.

Each preset needs a one-sentence sound goal, source suitability, and calibrated output level. Test presets against at least (a) a clean programmed beat, (b) a dusty sampled break, (c) a pre-compressed loud loop, and (d) a dense loop with simultaneous kick/snare/hats. Never pretend one preset will work on everything.

## AUDIO ANALYSIS AND LEVEL MATCH

- Analyze a rolling 5–15 seconds or an explicit user-initiated capture, ignoring silence.
- Report peak, RMS, selected loudness estimate, crest factor, approximate low/body/edge energy, stereo correlation and gain reduction.
- Provide readable, bounded suggestions and one-click `Apply Suggested Settings` only after user action.
- Provide both `Manual Match` and `Auto Level Match` for A/B. Use appropriate analysis windows and smoothing; do not aggressively auto-level the artistic processing path while playing.
- In comparisons, aim for approximately ±0.3 dB perceived/loudness match when stable and measurable, and reveal when matching cannot be computed accurately.
- Never misrepresent approximate low-band analysis as kick-stem extraction.

## ENGINEERING STRUCTURE

A suggested directory layout:

```text
DrumMix/
  CMakeLists.txt
  README.md
  LICENSES.md
  docs/
    ARCHITECTURE.md
    DSP_NOTES.md
    USER_GUIDE.md
    TEST_REPORT.md
  Source/
    PluginProcessor.h/.cpp
    PluginEditor.h/.cpp
    Parameters.h/.cpp
    Presets.h/.cpp
    dsp/
      AudioMath.h
      CharacterEQ.h/.cpp
      MultibandTransient.h/.cpp
      VCACompressor.h/.cpp
      SamplerColour.h/.cpp
      AnalogueColour.h/.cpp
      LowEndEnhancer.h/.cpp
      ParallelCrush.h/.cpp
      OversamplingManager.h/.cpp
      LatencyAlignedMixer.h/.cpp
      Metering.h/.cpp
      AnalysisEngine.h/.cpp
    ui/
      DrumMixLookAndFeel.h/.cpp
      DesignTokens.h
      ResponsiveLayout.h/.cpp
      MainPanel.h/.cpp
      AdvancedPanel.h/.cpp
      RotaryKnob.h/.cpp
      ValueLabel.h/.cpp
      ModuleCard.h/.cpp
      SegmentControl.h/.cpp
      MeterComponent.h/.cpp
      ImpactView.h/.cpp
      PresetBrowser.h/.cpp
      TooltipComponent.h/.cpp
      StatusBar.h/.cpp
  Tests/
    CMakeLists.txt
    Unit/
    SignalFixtures/
    ReferenceRenders/
  Scripts/
    build-macos.sh
    test-macos.sh
    install-macos-user.sh
    validate-macos.sh
    package-macos.sh
    build-universal-macos.sh
    build-windows.ps1       # later
    validate-windows.ps1    # later
```

Use `juce_add_plugin(... FORMATS VST3 ...)`, a persistent parameter state (typically `AudioProcessorValueTreeState`), and a clearly versioned preset/state schema. Use a custom unique 4-character manufacturer ID and plugin code consistent with JUCE requirements; never copy another plugin's IDs. Include compatibility with older preset versions and explicit handling of unknown/missing fields.

**Real-time thread rules**

- No `new`, `delete`, `std::vector::resize`, locks, filesystem, runtime resampling-plan creation, network calls, or console output in the audio callback.
- Preallocate buffers for max block size and oversampling; handle larger-than-expected buffers by safe chunking or robust reinitialization off audio thread.
- Parameter reads are atomic or provided through JUCE thread-safe parameter access; precompute coefficient changes safely.
- Handle sample rates and buffer sizes from host; no hardcoded 44.1 kHz assumptions.
- Test silence and denormals, plus repeated host construction/destruction.
- Handle non-finite input samples safely and ensure output remains finite.
- CPU optimization should follow profile results; do not sacrifice stable, correct DSP for speculative SIMD.

## BUILD INSTRUCTIONS AND TESTABILITY — MACOS FIRST

First inspect the actual **Apple Silicon Mac**, active macOS version, Xcode/Apple Clang, Xcode Command Line Tools, CMake, JUCE tag and Studio One installation. Use **CMake + Xcode** or the system's supported CMake generator. Choose a verified JUCE 9 stable tag and pin it; do not merely assume a latest tag exists. Begin from JUCE's official CMake AudioPlugin example. Target `arm64` *natively* and create an actual `.vst3` macOS bundle. Keep JUCE formats config `VST3` for V1; optionally add `AU` later from the same signal-processing implementation.

**Required native development commands** (adjust paths/generator to real installation and report actual outputs):

```bash
xcodebuild -version
xcrun --find clang++
cmake --version
cmake -S . -B build/macos-arm64 -G Xcode -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/macos-arm64 --config Release --parallel
file "<actual built Drum Mix binary path>"
lipo -info "<actual built Drum Mix binary path>"
```

Do **not** paste `<actual ...>` placeholders literally into executed commands: discover and substitute real output paths. Create `Scripts/build-macos.sh`, `test-macos.sh`, `validate-macos.sh` and `install-macos-user.sh`, with safe shell behavior (`set -euo pipefail`), clear paths, no unwarranted `sudo`, and no assumptions about Homebrew or custom folders. Use CMake build products directly for validator tests where possible.

**Manual VST3 install locations:** prefer user-local `~/Library/Audio/Plug-Ins/VST3/` for development/testing, and `/Library/Audio/Plug-Ins/VST3/` only for a system-wide install. Install a whole `.vst3` bundle, not just its binary. Have the user rescan/restart Studio One as appropriate. Check actual bundle and binary architecture using `file` and `lipo`.

**Mac host QA is mandatory:** Studio One 7 on Apple Silicon should recognize the plugin *without Rosetta*, instantiate it without UI drawing failures, pass processed stereo audio, support parameter automation, save/reopen session, restore presets and window size, and render/bounce offline. Include change of sample rates and host buffer size, repeated UI opening and closing, full-screen/Retina and external-monitor testing, and plug-in scanner logs where available. Use Steinberg's VST3 validator/TestHost when available; do not fabricate host results.

**macOS signing and delivery:** local development may use appropriate ad-hoc code signing as needed by the host; distinguish local debugging from distribution. For distribution, document Developer ID signing, hardened runtime where required, Apple notarization and a signed/notarized installer or distributable as applicable. Do not describe an ad-hoc-signed development plugin as ready for external distribution. Add executable inspection and `codesign --verify --verbose=2` checks to validation scripts when appropriate. Avoid removing macOS quarantine on user machines as a generic installation instruction; ship correctly signed/notarized artifacts for distribution.

**Universal 2 next:** after working arm64, build optional combined `arm64;x86_64` binary with `-DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'`; verify both slices, all dependencies and loadability in appropriate host modes. Build optional AU only after macOS VST3 is good. **Windows comes last:** maintain portable C++ DSP and CMake setup; add Visual Studio x64 build and validate in Studio One 7 for Windows without delaying Mac-first quality gates.

### Minimum automated DSP test matrix

1. **Build**: Debug and Release x64 work; no missing symbols, undefined parameters or incomplete methods.
2. **Null/bypass**: with every effect disabled, latency-aligned output nulls against input within practical floating-point tolerance; no hidden gain offset/noise.
3. **Impulse / step / sine sweep**: EQ frequency response, filter stability, crossover phase and recombination behavior verified.
4. **Compressor**: GR tracks threshold and ratio; attack/release measured in seconds across multiple sample rates; stereo link behaves correctly.
5. **Transient engine**: attacks and decays change measurably in the intended direction on representative drums without major clicking.
6. **Sampler**: effective sample rate, quantization noise, reconstruction bandlimit and intentional aliasing are measured and distinguished from unintended aliasing.
7. **Saturation**: FFT/THD shows clearly different harmonic fingerprints in tape, transformer and tube modes; stress test high frequencies.
8. **Oversampling**: compare alias energy at 1x, 2x, 4x. Verify stable latency and correctly delayed dry path.
9. **Low-end**: no self-oscillation on silence, no extreme bass boost under default presets, no unacceptable stereo/mono cancellation.
10. **Parallel**: dry + wet in phase where appropriate; no comb filtering from uncompensated delays.
11. **Automation**: abrupt and rapid movements across each critical control produce no crash, invalid samples or severe zipper artifacts.
12. **Transport**: stop/start, seek, sample-rate changes, input silence, all-silence render, bouncing and offline render.
13. **Stress**: 44.1/48/96/192 kHz; block sizes 16/32/64/128/512/2048; stereo audio; optional mono support; randomized automation and buffer content.
14. **CPU & memory**: report approximate CPU at 48 kHz/128 samples, by oversampling mode, and verify memory allocation-free audio callback in debug instrumentation.
15. **Preset/state**: host save, reload, factory preset recall, cross-version fallback and automation ID persistence.
16. **Perceptual review**: level-matched blind or randomized A/B across reference drum loops; measure broad balance and listen for dull hats, harsh snare, bass pumping and loss of groove.

### Suggested release quality gates

- All DSP modules functional, no fake controls.
- Host scan and audio round-trip verified.
- No crackles, NaNs, UI freezes or crashes in normal playback and automated edge tests.
- Stereo centre remains stable and mono compatibility is reasonable.
- Default patch is nearly neutral; factory presets produce repeatable and noticeable differences.
- Levels can be fairly A/B compared without bias.
- Document any untested host/platform clearly.
- No unlicensed audio samples, manufacturer logos or copied branded faceplates bundled.

## IMPLEMENTATION ORDER — DO THIS, NOT JUST PLAN IT

**Milestone 0 — Environment and skeleton**
- Inspect **Mac Apple Silicon** environment, choose pinned JUCE release and CMake/Xcode setup.
- Create a loading **native arm64 macOS VST3** effect with safe stereo pass-through, parameters and state.
- Implement the **real visual identity and UI foundation now**: design tokens, LookAndFeel, header, macro rack, metering and a functional resizable window, even before advanced pages exist.
- Build and run macOS host/validator checks; save evidence.

**Milestone 1 — Useful musical MVP**
- Implement Input/Output, EQ, VCA glue, stereo-linked parallel mix, true bypass and accurate metering.
- Add Punch, Glue, Weight macros, three core presets and basic tests.
- Deliver a loadable, useful VST3 at this stage.

**Milestone 2 — Boom-bap dynamics**
- Add 3-band transient/body/decay, low-end safeguards and phase-verified routing.
- Validate all crossover and gain-matching issues.

**Milestone 3 — Colour and Magnetic Dynamics**
- Add sampler modes, tape/transformer/tube distinct DSP, parallel crush and optional oversampling.
- Add the three-stage Magnetic Dynamics engine, with 10 Timing positions, Eisen/Kobalt/Nickel distinct transient windows, linked VCA drive, output transformer colour, two meters and Replace-Glue routing. Verify all three stages by measurement and bypass tests.
- Analyze harmonic differences and aliasing; compensate latency.

**Milestone 4 — Professional workflow**
- Finish the premium **Mac Retina GUI** with Impact View and all Advanced screens; refine interaction/keyboard/trackpad usability, all 16+ presets, A/B snapshots, deterministic Analyze/Apply Suggestions and reliable saved state. Audit screenshots at default, compact and 2× Retina sizes; make corrections.

**Milestone 5 — Hardening / release**
- Mac arm64 regression tests, Steinberg validation, Studio One **macOS** project save/reload, performance and screen-scale tests, signing/distribution documentation, manual install scripts, documentation and release bundle. Only then pursue universal macOS, optional AU and Windows x64.

**At every milestone:** output exact files changed, commands run, test results, unresolved defects and next actions. Do not use vague status claims. Prioritize a correct working plugin over a large volume of scaffolding. Do not ask me to choose every minor implementation detail: make technically defensible decisions, document them and proceed.

## YOUR FINAL RESPONSE MUST INCLUDE

1. A summary of the implemented modules, distinguishing complete vs partial.
2. Verified **macOS Apple Silicon arm64** VST3 bundle/binary path and build configuration, including `file`/`lipo` evidence; if unavailable, explicit blocker.
3. Link/path to source repository or project files.
4. **macOS** VST3 install and host-rescan steps for Studio One 7, plus code-signing/notarization status; Windows notes only if it has actually been built.
5. Automated test output and real host validation results.
6. A short guide: how to use Drum Mix on a full drum bus, input level, conservative first settings and level-matched A/B.
7. Known limitations, especially where source instruments cannot be isolated from stereo input.

**Definition of done:** On a real **Apple Silicon Mac**, load **Drum Mix** as a **native arm64 VST3** insert in **Studio One 7** on a full stereo drum bus; see a **beautiful, crisp, fully functional Retina GUI**; hear genuinely controlled boom-bap transformation through working DSP; compare fairly to bypass; automate parameters; save/reopen a DAW project; and render without glitches. A Windows-only build, generic JUCE interface or static mockup does **not** meet this definition of done.

---

# PART C — PRACTICAL MIX PRESETS / DSP STARTING POINTS

These are *starting points*, not fixed “correct settings”. Always validate across source material.

| Preset | EQ & tone | Dynamics | Colour | Low end |
|---|---|---|---|---|
| Clean Glue | nearly flat | ~1–2 dB GR, 2:1, 30 ms attack | light transformer | Off / subtle |
| 90s East Coast | firm low-mid, 2–4 kHz snare crack, damp 11–14 kHz | 2:1–4:1, 15–30 ms, 80–150 ms release | mild sampler, soft clip | short controlled weight |
| Dusty Break | mild 250–500 Hz control, softened 8–12 kHz | subtle, preserve room | tape + moderate sampler texture | restrained |
| Underground Hard | forward 150–300 Hz body and 2–5 kHz impact | medium glue + parallel crush | transformer with clipping | firm, no runaway sub |
| Modern Boom Bap | broad tone, clearer upper mids | light transparent VCA | subtle analogue | tuned tightness |
| SP-Inspired | dark reconstruction tone | moderate compression | 12-bit/26.04 kHz-style *effect*, wet blend | no automatic sub boost |

### Critical production examples

- **Problem: Kick lacks weight but has a large peak.** First control envelope/tail and add harmonics, then consider restrained bass enhancement. Do not reflexively boost 60 Hz.
- **Problem: Snare has body but sounds weak.** Preserve or increase upper-mid transient, reduce excessive bus GR and use modest clipping on the *parallel* path.
- **Problem: Hats are harsh.** Reduce upper-band distortion, soften the top, and avoid high-band transient boosts triggered by coincident kick/snare hits.
- **Problem: Drums sound small after compression.** Increase attack time, decrease ratio/GR, reduce wet mix, adjust detector HPF and compare at matched loudness.
- **Problem: Break loses feel.** Back off sustained broadband compression, preserve room/ambience, and avoid overly aggressive transient shortening.

---

# PART D — REFERENCES AND IMPLEMENTATION SOURCES

The links below are research inputs, not licenses to copy code, model names or branded interfaces.

1. [Ableton Live 12: Drum Buss manual](https://www.ableton.com/en/manual/live-audio-effect-reference/) — compression, saturation, boom, damp and transient design ideas.
2. [iZotope: What is a drum bus?](https://www.izotope.com/community/blog/drum-bus) — common drum-bus signal paths and sonic trade-offs.
3. [iZotope: Ultimate Drum Compression Guide](https://www.izotope.com/en/learn/drum-compression) — preserving dynamics and using bus compression judiciously.
4. [Universal Audio: API 2500 Bus Compressor Manual](https://help.uaudio.com/hc/en-us/articles/4419505673620-API-2500-Bus-Compressor-Manual) — compressor type, sidechain weighting, knees and stereo linking.
5. [Rossum: SP-1200 specifications](https://www.rossum-electro.com/products/sp-1200) — historically grounded bit depth, rate, filtering and pitch artifacts.
6. [JUCE: Official CMake AudioPlugin example](https://github.com/juce-framework/JUCE/blob/master/examples/CMake/AudioPlugin/CMakeLists.txt) — starting build project.
7. [JUCE: Oversampling class](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html) — selectable upsampling filters and latency.
8. [Steinberg: VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) — VST3 SDK, tests and packaging.
9. [Steinberg: VST3 validator](https://steinbergmedia.github.io/vst3_dev_portal/pages/What%2Bis%2Bthe%2BVST%2B3%2BSDK/Validator.html) — conformance testing.
10. [JUCE 9 license](https://juce.com/legal/juce-9-licence/) — framework terms to assess before distribution.
11. [JUCE 9 release announcements](https://forum.juce.com/c/news-and-announcements/9) — verify the latest stable version/tag.
12. [FabFilter: Oversampling guidance](https://www.fabfilter.com/help/pro-mb/using/oversampling) — aliasing vs latency/CPU.
13. [JUCE: CMake API](https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md) — `FORMATS VST3 AU` and universal `CMAKE_OSX_ARCHITECTURES` support.
14. [Steinberg: Plugin locations](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Locations%2BFormat/Plugin%2BLocations.html) — official macOS user/system VST3 locations.
15. [Apple: Notarize macOS software](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) — distribution/signing considerations for plugin bundles.
16. [Apple: Universal binaries](https://developer.apple.com/documentation/apple-silicon/building-a-universal-macos-binary) — arm64 / x86_64 support and native Apple Silicon testing.

---

## Final product principle

**Drum Mix should turn a reasonable stereo drum bus into a more compelling boom-bap drum bus without forcing every beat through the same crush/dark/limit preset.** Its success depends more on useful transients, harmonic spectra, intelligent frequency interaction and transparent level matching than on dozens of cosmetic knobs.


---

# ANNEX B — SAMPLE MIX: COMPLETE ORIGINAL SPECIFICATION

**Preserved source:** `Sample_Mix_Boom_Bap_Sample_Bus_VST3_Development_Prompt.md`  
**SHA-256 of original UTF-8 text:** `472dda7bf03d47b73761963055d985229b94f0444196d0ba38655b9a836c46d5`  
**Source text begins below, unchanged.**

# SAMPLE MIX
## Boom-Bap Sample / Chops Bus Processor — 1990s Production Research, DSP Design, Mac-First VST3 Build Prompt

**Date:** 11 November 2026 — revised with documented 1990s production workflows  
**Product:** **Sample Mix** — a companion product to **Drum Mix**  
**Purpose:** Transform a stereo *musical sample bus* (soul, jazz, funk, keys, horns, strings, vocal chops, loops, sampled instruments) into an expressive boom-bap sound.  
**Deliverable:** A real, working, tested **native Apple Silicon VST3 effect**, not a prototype or design document.  
**Priority:** **macOS arm64** first (M1 Ultra reference hardware, Studio One 7), optional AU and Universal 2 second, Windows 11 x64 last.  
**Stack:** C++20, CMake, Xcode/Apple Clang, **JUCE 9 pinned to a verified stable release** (currently verify release/tag rather than guessing), vector-based Retina GUI, offline-capable DSP.  
**Magnetic Dynamics revision:** Added Magnetismus 2-inspired three-stage VCA, Flux transient rounding and output-transformer model, full controls, 4 additional presets, Mac-first UI and hardware-validation gates.  
**New in this revision:** Historical 1990s studio research; filtered sample-bass layering, sample-through-amp colour, Ensoniq-style multi-effects, short slap/ambience, speed-up/repitch workflow specifications, dry-first historical presets, genuine source-based acceptance tests, plus premium Mac UI additions.  
**Interpretation:** “sample cups bus” is treated here as a **sample chops / melodic sample bus**—not a drum bus and not a standalone instrument. See the explicit limits on live processing versus slicing/capture below.

---

# EXECUTIVE PRODUCT BRIEF

A convincing boom-bap sample is neither uniformly dark nor merely noisy. Its identity arises from **the interaction of record/source coloration, selected frequency bandwidth, repitch/resampling character, deliberately shaped low end, dynamic restraint, stereo focus, musical space, and how the sample leaves room for the kick, snare and bass**. The plugin must be able to produce warm and soulful results, dry and hard-hitting chops, dark filtered loops and intentionally damaged textures—without assuming they all share the same signal chain.

Sample Mix should make six normally separate tasks feel like one musical decision:

1. **Find the sample’s role:** Is it a melody sitting over a separate bass, a sample that carries its own bass, a vocal/horn stab, or a complete recorded phrase with drums baked in?
2. **Choose the tone:** Preserve the musical body, clean unwanted sub/low-mid energy, and shape the top so it sounds intentional rather than blanket-muted.
3. **Choose the source colour:** Distinguish actual rate/bit-conversion behaviour from tape, tube, transformer, vinyl and sampler output filtering.
4. **Fit the groove:** Retain attack and phrase movement; where appropriate let the sample give way briefly to the kick or snare, without audible pumping.
5. **Choose spatial and temporal character:** Narrow/mono authentic texture, tasteful width, wow/flutter, grain, reverb and per-repeat degraded echoes.
6. **Make decisions fairly:** Always provide level-matched before/after, reliable bypass, useful meters and preset descriptions that acknowledge source-dependent results.

**Non-goals for V1:** stem separation, automatic copyright clearance, autonomous harmonic recomposition, isolating instruments from a full mix, DJ-deck-style indefinite tempo/pitch changes on a live insert without buffering, or rebuilding chop order from a continuously arriving unknown stereo signal. These need dedicated engines or different input arrangements.

---

# PART A — IN-DEPTH SONIC & MIX ANALYSIS

## A1. What “boom-bap sample character” means

Classic sampled hip-hop draws heavily on existing recorded music and its artefacts: the arrangement captured in the source, tonal and dynamic limitations of playback/samplers, the producer’s particular pitch/chop decisions, and the interaction with hard drums. There is no single canonical EQ curve or distortion model.

Common but non-universal traits:

- **Midrange musicality:** recognizable melody and groove in piano, Rhodes, strings, horns, guitar and vocals; intelligibility usually survives even when the treble is reduced.
- **Intentional bandwidth:** a sample may have softened top-end, controlled low end and reduced sub; but a horn stab may need aggressive upper mids while an Rhodes loop may need velvety lower mids.
- **Expressive resampling:** changing playback rate together with pitch changes the performance’s apparent feel and is different from independently transposing the pitch while preserving the duration.
- **Nonlinear density:** modest overtones and soft rounding of peaks make music feel close and textured. Heavy multi-stage saturation can instead flatten it and erase musical articulation.
- **Mechanical motion:** subtle speed instability, wow/flutter and dropouts convey unstable playback, but they can cause unwanted detuning and stereo smear when overused.
- **Rhythmic separation:** the melody can groove *around* the drums. Sidechain ducking is an optional modern method, not an obligatory historical recipe.
- **Spatial contrast:** narrow sample / wider effects / centred bass is often effective, but not every source should be reduced to mono.
- **Human irregularity:** existing swing, gaps and phrase dynamics often matter more than additional “lo-fi.”

**Product principle:** Process the full bus honestly. Do not label an EQ band “remove piano,” “remove drums,” or “isolate vocal.” Frequencies overlap. Source separation is outside the V1 contract.

## A2. Primary source categories and what each needs

| Input category | Frequent problem | Processing priorities | Common failure |
|---|---|---|---|
| Soul or jazz loop | Bass overlaps programmed kick/bass | Role-based HPF or dynamic low cut; gentle character | Removing the warmth and chord fundamentals |
| Rhodes / electric piano | Mud, soft transients | Broad low-mid shaping, colour, subtle stereo movement | Too much high-pass; pitch warble that sounds seasick |
| Acoustic piano | Midrange spikes / overbright hammer | Smooth midband dynamics, tape/filter | Dark and lifeless piano |
| Horn chop | Piercing presence | Focused 2–5 kHz control, saturation and short room | Aggressive harshness or flattened attack |
| String loop / orchestral stab | Excess width / wash | Width control, mild compression, room, midrange presence | Phase cancellation after width processing |
| Vocal chop | Sibilance, masking, timing | De-ess-style dynamic band, subtle sampler/space, rhythmic gating | Losing words or introducing obvious glitches |
| Guitar / soul organ | Low-mid buildup | Notches/shelves, saturation, selective harmonics | Losing groove / too much distortion |
| Full record sample with embedded drums | Existing snare/hats conflict with new drums | Broad attenuation/dynamic management, optional future stem tool | Claiming drum bleed can be removed cleanly |
| Already degraded sample | Too much noise and thinness | Clean tone, gentle body, minimal additional grit | Double degrading it |
| Looped bass-containing phrase | Kick masks bass or vice versa | Bass-retain mode, low-band dynamics, mono compatibility | Fixed aggressive HPF destroys the bassline |

## A3. The most consequential control: “Bass Role”

Implement **three explicit low-end modes** rather than imposing a universal high-pass:

1. **Separate Bass (default for many chopped melodic loops):** Low-frequency room is cleared for an external bass and kick. User-adjustable high-pass approximately **60–300 Hz** (wide range, gentle defaults closer to **90–130 Hz**); variable slope 6/12/18/24 dB/oct. A 300 Hz cut is an extreme choice that can erase musical body.
2. **Sample Contains Bass:** Protect musical fundamentals. Starting point **20–45 Hz** high-pass plus optional, level-dependent **50–150 Hz** dynamic EQ reduction. Offer mono-safe low band, sidechain kick duck and no automatic removal of harmonic bass.
3. **Full / Reference:** Broadly transparent low-end, only gentle rumble control, useful when processing entire musical loops or material already mixed with drums.

Show the selected mode prominently and explain what the mode *actually* does. Auto-analyse may recommend, but never silently switch roles, remove bass, or overwrite user decisions.

**Spectral caution:** Static stereo mix analysis cannot reliably distinguish a bass guitar note from a low kick or a piano left hand. “Detected bass role” is a heuristic and must be framed as such.

## A4. Character EQ / filtering

A practical **six-section tone architecture**:

- **Sub Rumble HPF:** 12–48 dB/oct choices (6/12/24 as main); 20–300 Hz; role-based default.
- **Low Shelf / Body:** ~70–250 Hz, typically subtle. A broad shelf may be more musical than a narrow resonant boost.
- **Low-mid Control:** ~180–550 Hz. Gently cut boxed-up samples; positive adjustments can restore weight to thin sources.
- **Presence:** ~1.2–5.0 kHz; optional dynamic control for horns, piano hammer, vocal consonants.
- **Air / Dust LPF:** 2–20 kHz, variable slope and resonance with safe Q limits. Let users balance retro rounding against detail.
- **Tilt:** ±6 dB about a user-selectable pivot (e.g. 1 kHz). Makes broad tone decisions fast.

Use stable, topology-preserving filters (TPT SVF/biquad appropriately implemented), parameter smoothing, and safeguards against near-Nyquist or low-frequency extreme coefficients. For modulation/automation, avoid zipper noise and unstable resonant sweeps.

**Do not assume “boom bap = LPF at 5 kHz.”** Some classic loops have strong snare-like upper mids, cymbal air, or vocal consonants. The filter must be driven by source and arrangement.

## A5. Vintage sampler colour — four useful profiles

Create a genuinely separate **SAMPLER** engine with independent **model, input drive, bandwidth, crush, alias texture, output filter, and mix**.

### Profile 1: Dusty 12-bit / SP-inspired

Reference facts: Rossum reports **12-bit linear, 26.04 kHz** sampling and characteristic pitch/alias/imaging behavior on the SP-1200. Its real-world output circuitry and sample-playback behaviour matter alongside bit count. Implement:

- Rate conversion around the referenced bandwidth when model enabled (not a naive host-sample-rate reduction toggle).
- Optional prefilter versus deliberately aliased input; explicit distinction between correct anti-aliasing and period-style aliasing.
- Quantisation with selectable dither/noise-shaping policy, headroom and quantizer alignment.
- Pitch/speed interaction for **captured or imported audio**, not a false live stereo “pitch slider.”
- Post-converter/output analogue-style filtering.
- Signal-dependent or level-calibrated drive and 0–100% blended effect.

**Authenticity:** “SP-inspired” until measurement or direct reference tests establish a specific historical-emulation claim. Reproduce mechanisms rather than trademarks or unsupported physical-model claims.

### Profile 2: Warm 12-bit / MPC60-inspired

MPC60 manual documents **12-bit non-linear, 40 kHz** sampling. A convincing model must not be identical to the SP profile with a different preset name. Consider companding/nonlinear quantization, bandwidth, pre/de-emphasis style and analogue reconstruction stages. Any speculative details must be labeled “design approximation” and benchmarked with reference captures if available.

### Profile 3: Filtered Rack Sampler / S950-inspired

Bandlimited, variable-rate sampling, increasingly audible filtering and gritty reconstruction when driven. Provide more emphasis on **effective source bandwidth and output filter** than generic bitrate crushing. Do not claim a component-level S950 recreation without studying service/manual measurements.

### Profile 4: Modern Clean / Vintage-leaning

Mild reconstructed bandwidth and peak rounding without overt quantisation noise; best when the sample is already degraded or when modern punch must be preserved.

### Essential distinctions

- **Quantisation bit depth**, **sample-rate conversion**, **sample playback rate/pitch**, **resonant filtering**, **analogue output saturation** and **noise** are separate DSP behaviours. They must remain independently testable and musically adjustable.
- Deliberate vintage aliasing must be isolated from *unwanted* aliasing produced by nonlinear saturation stages.
- HQ oversampling can reduce nonlinear artifacts; do not accidentally remove the intentional sampler character.

## A6. Pitch, repitch, time and rhythmic processing — what is physically possible

**This is the biggest architectural trap.** An always-on stereo insert sees an endless stream of audio at the host's fixed sample rate.

- **Transient wow/flutter:** Yes. Use a smoothly varying fractional-delay / variable-read-point buffer with high-quality interpolation, bounded modulation depth, safe wraps and latency reporting where necessary. Perceptually small pitch deviations are practical.
- **Pitch shift with original duration:** Yes, in principle, with a proper windowed granular, phase-vocoder or suitable pitch-shift algorithm. It has latency, transient/formant trade-offs, and must be validated on polyphonic samples. If not implemented, omit the control.
- **Old-sampler-style permanent pitch down *and* slower duration:** Not as an indefinitely continuous lossless streaming transform of arbitrary input with no buffering or discontinuity. A slower read rate consumes fewer source samples than arrive. Proper solution: **capture/import bounded phrases**, change playback rate, and then output with host-tempo/transport integration and explicit buffer behaviour; or an offline bounce/export action.
- **Modern tempo-stretch independent of pitch:** Possible in a capture/time-stretch engine, but requires a serious algorithm and CPU/latency budget. Treat as a later module, not a placeholder.
- **Rearranging actual chops:** Requires a sample buffer and a slice/event scheduler, potentially host-synced MIDI or an internal pattern player. Ordinary stereo bus EQ/saturation cannot resequence individual phrases.
- **Tempo-synced rhythmic gating/ducking/filter steps:** Can work as a streaming V1 effect. Label it **Rhythm** or **Chop Gate**, not “automatic sample chopping.”

**V1 architecture boundary:** deliver a superb **continuous sample-bus processor** with light rhythmic processing. Design a clean interface for later **Capture & Chop** (V2) but do not delay reliable core DSP for an unfinished sampler.

## A7. Analogue colour: transformer, tape, tube and console

Separate analogue **COLOUR** engine from sample conversion.

**Transformer / console:** frequency-dependent nonlinear gain, subtle saturation and low-mid density; model symmetric/asymmetric nonlinearities with drive calibration, DC rejection and oversampling. Be careful not to create an uncontrolled sub-bass boost.

**Tape:** pre/de-emphasis, gentle HF compression, speed-dependent low-end head bump (optional), soft peak shape, hiss (separate), wow/flutter (separate) and soft saturation. True magnetic hysteresis is substantially more involved: implement a credible simplified dynamic nonlinearity first and document differences instead of claiming verified tape physics.

**Tube:** asymmetric harmonic content, mild dynamic compression and bias behaviour, with filters before/after nonlinearity; no one waveshaper is automatically “real tube.”

**Vinyl preamp / record:** band-limited and phase-affecting playback colour, small channel differences, mild harmonic density; mechanical wear/noise separate from the audio transfer. Do not casually reproduce RIAA compensation twice on already recorded material.

**Critical:** Gain-compensate input/output of colour modules, provide bypass/solo audition, per-module wet mix and an **oversampling selector (off/2×/4×; optional 8× offline)**. Oversampling may add latency and CPU; maintain aligned dry/wet paths.

## A8. Vinyl texture and wear

Separate **signal damage** from **added noises**:

- **Crackle:** sparse, variable-amplitude impulse families with filtered decays; randomized without becoming constant white noise.
- **Dust ticks:** smaller, less frequent transient impulses; level and density controls.
- **Surface noise:** filtered correlated noise with subtly fluctuating spectrum and movement.
- **Hiss:** tape/cassette-style coloured broadband component, separately filtered.
- **Hum:** selectable 50/60 Hz and harmonics, default off; never force electrical hum into music.
- **Wear:** slow changing upper-band losses and subtle roughness rather than simply adding crackle.
- **Dropouts:** rare amplitude/bandwidth dips with independently adjustable depth, frequency and duration; never permanently destroy host playback.
- **Wow:** slow quasi-periodic speed modulation (~0.1–4 Hz usable design range).
- **Flutter:** faster shallower speed modulation (~4–20 Hz as design range).
- **Stereo coherence:** default L/R-linked speed changes; independently modulated channels only via a clearly marked creative width setting to avoid mono phase problems.

**Factory defaults:** noise and wear **off or extremely subtle**. Noise stops/fades appropriately when input/transport stops (configurable) and is seeded deterministically for offline bounce where feasible. Offer **Noise Duck** so crackle recedes under meaningful input; avoid clicks at event boundaries. The noise generator should create original DSP noise, not embed copyrighted recordings.

## A9. Mix dynamics and pocket

For melodic samples, compress less than a drum bus. Strong bus compression can distort piano/vocal attacks, erase orchestral swells and make the loop interfere with snare attacks.

Implement:

1. **Gentle stereo glue compressor:** ratio ~1.2:1–2.5:1 with up to ~4:1 available, adjustable threshold, knee, attack, release/auto, makeup and blend. Starting target often 0.5–2 dB GR on appropriate source. Use linked stereo detection by default.
2. **Dynamic midrange control:** 250–600 Hz for build-up, 1.5–5 kHz for spikes, with attack/release that does not damage musicality. Clearly not a de-vocalizer.
3. **Kick sidechain pocket:** optional external sidechain from drum/kick routing when the host supports it. Adjustable depth 0–6 dB, attack ~0–20 ms, release ~60–300 ms, threshold/detection and focus. Default 0–1.5 dB with smooth envelope. Provide a **low-band-only** mode so the entire sample does not pump. Stereo-linked detection by default.
4. **No external sidechain fallback:** optional host-tempo rhythmic envelope, explicitly labeled **Tempo Duck**; not presented as kick-detection. It must not be enabled silently.
5. **Internal detector shaping:** ignore subsonic content when inappropriate, adjust spectral sensitivity, link channels safely and choose sensible RMS/peak weighting.
6. **Auto-gain / loudness-match:** robust smoothed post gain for comparison; never compensate by slamming the limiter.

Sidechain input availability is host-dependent. A VST3 with an auxiliary input does not guarantee that every Studio One track/bus configuration exposes a usable send. Validate with Studio One on the target Mac.

## A10. Stereo, mono and phase behaviour

Stereo treatment is vital because many sampled records contain reverbs, hard-panned instruments or phase differences.

- **Mono mode:** true L+R average with appropriate level rules; not just muting the side channel with accidental +6 dB gain.
- **Width:** operate in a normalized mid/side representation with controlled side gain and a centre-aware output trim; sample default near unity. Display mid/side levels and correlation.
- **Low band:** optional mono below an adjustable crossover (~70–180 Hz) with phase-coherent summing, not a naive mismatched crossover that hollows out the body.
- **Vintage channel mismatch:** independent small amplitude/EQ tolerances, not random uncontrolled stereo pitch.
- **Space as width:** short stereo delays/modulation can widen, but clearly flag mono-compatibility degradation and avoid extreme Haas effects by default.
- **Correlation meter:** show -1 to +1 and warn when sustained negative correlation is introduced by processing.
- **Bypass and dry/wet:** latency-compensated and crossfaded; ensure stereo/bass cancellation does not arise from mismatched phase paths.

## A11. Rhythmic texture and movement

A complete sample-bus creative processor should include restrained **Rhythm** features:

- **16-step gate / duck sequencer** (optional 8/16/32) with pattern rate, per-step depth, smooth attack/hold/release and swing, transport restart behavior and host tempo sync.
- **Filter motion** (LP/HP envelope or slow random movement) with deterministic transport-synced variants.
- **Stutter/Repeat (optional V1.5):** bounded last-buffer slices, short crossfades, host tempo support and explicit trigger/reset rules. Never imply that it changes the original arrangement persistently.
- **Turntable-style stop (future):** an intentional capture/replay effect with tempo drop, signal boundary/crossfade and safe state; not a generic continuous pitch slider.
- **MIDI-triggered gate (optional):** only when host routing actually supports MIDI to an audio effect, otherwise internal pattern works without it.

If timing or MIDI integration is missing, **disable/hide** the unsupported feature rather than ship a fake knob.

## A12. Golden-era reverb and delay — in-depth historical analysis and engineering specification

**Product requirement:** Make **REVERB** and **DELAY** two independently usable, fully featured DSP engines—not one generic `Space` algorithm with an echo option. Both must run as controllable **parallel sends inside Sample Mix** with independent sends, filters, return level, return ducking, bypass, mono/stereo placement and solo/mute audition. They can operate simultaneously. The existing **SPACE** macro remains a convenience macro, but it must not conceal or overwrite user-set expert parameters. Provide easily visible dedicated **REVERB** and **ECHO** quick controls on the main panel, in addition to advanced editors.

### A12.1. What “90s boom-bap space” actually means

- In many dry, sample-driven East Coast beats, audible large reverb is **not** the main texture. Space is already printed in the source records; the producer may additionally use a little close-room reflection, a short/dark plate, a mono effect, or a deliberate phrase-ending echo. The plugin's default must **preserve the original record's room** rather than automatically washing out every chop.
- Treat **the late 1980s and 1990s studio tools as sonic reference families**, not as evidence that any particular named hip-hop producer used a particular processor on a particular song. Examples documented in period manuals/reviews: Yamaha SPX90 (room, plate, early reflections, stereo echo, gated and reverse gate); Alesis MIDIverb II (reverb, gated/reverse reverb and tap/echo programs); Lexicon PCM70 (room/plate-style reverbs, gated effects and multi-delay); Lexicon 480L (hall, room, plate, ambience, twin delays). Roland RE-201 predates the 1990s but remained a relevant tape-echo sound and provides a historically grounded multi-head/spring reference.
- **Vintage does not always mean gritty or 12-bit.** MIDIverb II was 16-bit, and a period digital plate can be comparatively clean, bright, metallic or strongly modulated. Offer *Dark Rack*, *Smooth Studio*, and *Dirty Converter* colours rather than falsely imposing 12-bit quantisation on every mode.
- **Musical placement:** reverb's *early reflections* make a chop seem to occupy a room; its *late tail* changes perceived depth; delay creates rhythmic call-and-response between phrases. A low-level 1/8-note vocal echo can be more characteristic than a huge hall across the whole stereo sample bus.
- **Source limitation:** processing a stereo bus containing a piano, horn and vocal cannot independently add reverb to only the horn. For focused treatment, feed a sub-bus or use DAW sends; controls labelled *Chop Detection* can only trigger an envelope from general transients, never claim source separation.

### A12.2. Reverb algorithms — six genuinely distinct modes

| Mode | Sonic role / 1990s reference direction | Audition starting recipe (not a historical measured setting) |
|---|---|---|
| **Crate Room** | Dry small studio, close early reflections, tight decay; first-choice for piano and Rhodes | Decay 0.30–0.70 s; pre-delay 0–15 ms; low wet 4–10%; return HPF 180–300 Hz, LPF 5–9 kHz |
| **Rack Plate** | Dense, recognisably algorithmic 80s/90s studio plate; sits under vocals, strings, horn stabs | Decay 0.65–1.50 s; pre-delay 15–35 ms; wet 5–12%; return HPF 200–350 Hz, LPF 4–9 kHz |
| **Early Reflection / Ambience** | Position the chop just behind the drums without a pronounced tail; SPX90/480L-style *category* | Reflection window 15–90 ms; decay under 0.5 s; near-zero audible tail; mono-safe defaults |
| **Dark Chamber** | Coloured compact chamber and rounded short bloom | Decay 0.7–1.8 s; damping at 3–7 kHz; pre-delay 10–30 ms; subdued level |
| **Gated / Nonlinear** | Period digital gated-reverb envelope, obvious and deliberately artificial; short punctuating effects | Reverb excitation followed by controllable gate/hold, 0.15–0.55 s overall, 5–15 ms edge smoothing |
| **Spring / Echo Chamber** | Resonant/dispersive spring colour that can be paired with multi-head echo; more dub-flavoured than everyday East Coast boom bap | Wet 3–10%; mono or narrow stereo; modest metallic ring and low-mid reduction |

**Reverse/bloom mode:** also provide a **Reverse/Bloom** variant in the reverb engine. A triggered, rising energy envelope approximates reverse gate/bloom in a *causal streaming* effect, but it does **not** reconstruct a true time-reversed future signal. A true pre-echo that precedes the onset requires audio lookahead, offline rendering, or explicit capture/buffering with reported latency. Label the distinction clearly; do not advertise a true reverse-across-future-chops effect without implementing it.

**Reverb DSP architecture:**

1. Separate **early-reflection tap network** from the **late-tail** generator. For Room/Ambience, vary discrete reflection distances, density, diffusion and stereo decorrelation. For Plate/Chamber, use a multi-line **feedback delay network (FDN)** with orthogonal or unitary mixing, allpass diffusion, frequency-dependent decay and gently modulated delay lines. A basic stock JUCE reverb preset with alternative labels is **not sufficient** for these modes.
2. Map the **Decay / RT60** control to actual decay at representative frequencies; add independent low/high damping so low-frequency tails do not outlast the beat. Ensure every mode has a measurably distinct impulse response, reflection-density growth, modulation profile and decay spectrum.
3. For the spring-inspired engine, use an authored dispersive/allpass network with a limited number of metallic modal resonances and an energy-bounded decay; avoid claiming measurement-based emulation of a specific patented unit unless reference captures and measurements exist.
4. Implement separate **Send**, **Predelay (0–200 ms)**, **Size / early-late balance**, **Decay (~0.15–4 s with creative extension)**, **Diffusion**, **Damping**, **Return HPF (20–1000 Hz)**, **Return LPF (1.5–18 kHz)**, **Mod Rate/Depth**, **Mono/Stereo Width**, **Return Saturation**, **Ducking**, **Return Gain** and **Solo Return**. Controls must reflect exact algorithmic values, not empty UI parameters.
5. The **reverb's wet return should high-pass independently of the dry bus**, usually around 180–400 Hz for typical sample-and-bass arrangements; avoid over-filtering a sample's musical body. Preserve the central dry signal by default, especially with old narrow/mono source records.
6. Include converter/era texture as a **switchable wet-return character**, *Clean*, *Rack 90*, *Dirty 80*, rather than indistinct 'lofi' marketing. Period-inspired models may use intentional band limitation, quantisation and carefully controlled modulation; the 1990s preset should not always be dirtier than the 1980s preset.
7. **Ducking occurs after the reverb generator**, on its output return, to let a tail naturally persist while it is temporarily attenuated. Optionally trigger ducking from input or properly routed external sidechain; threshold, attack, hold and release are independent. Default 0.5–3 dB audible return attenuation on dense chopped material, not aggressive pumping.
8. Provide early/late-only audition modes; ensure no DC accumulation, no metallic self-oscillation under maximum supported settings and no clicks on size/algorithm changes (transition crossfade or safe-state transition).

### A12.3. Delay algorithms — six distinct operating modes

| Mode | Main use | Audition starting recipe |
|---|---|---|
| **Tape Head** | Dark, saturated, slightly unstable echo with continuously evolving repeats | 1/8 or 1/4 beat; feedback 12–35%; LPF 3–7 kHz; tiny linked wobble |
| **Multi-Head Echo** | Single / two / three-head patterns, inspired by the general RE-201 mechanism | Head combinations with relative intervals; feedback 10–35%; modest spread; spring reverb optionally on separate return |
| **Rack Digital** | Clearer, discrete 80s/90s PCM-style repeats, optionally progressively darker | 1/8, 1/4 or dotted 1/8; feedback 10–25%; clean-to-grainy digital colour |
| **Slap / Double** | 60–145 ms one or two taps for a heavier vocal, horn or keys stab without washing it out | Time 70–120 ms; feedback 0–12%; narrow and quiet |
| **Stereo / Ping-Pong** | Alternating rhythmic repeats; creative width, never destabilise centre automatically | Independent L/R subdivision or ping-pong; 1/8 or dotted 1/8; feedback 15–35% |
| **Dub Feedback** | Instrumental phrase endings, filter sweeps and decaying saturated repeats | 1/4 or dotted 1/8; feedback 25–55%; strong filters; optional momentary throw and safe self-oscillation guard |

Include an optional **Multi-Tap Rack** program for two-/three-tap sequences and short thickening patterns. Historical inspiration is relevant (PCM70, MIDIverb II, SPX90), but make **Sample Mix** an original implementation with original presets and names.

**Delay controls and DSP:**

- **Time:** free 1–2000 ms; host sync including 1/32, 1/16, dotted/triplet 1/16 and 1/8, 1/4, dotted 1/4, 1/2 and 1 bar where within supported maximum. Note values derive from the host BPM (`quarter-note ms = 60000 / BPM`). If host BPM is absent, fall back to visible user BPM—not a silently assumed tempo. Display effective milliseconds and musical note division together.
- **Feedback:** 0–75% routine range plus optional 75–95% *creative* range with explicit *Safety* and *Kill Tails* action; internally guarantee bounded energy. In feedback networks, ensure spectral radius remains <1 at regular settings, filters remain stable and a controlled soft saturation / emergency energy limiter prevents destructive output even if automated rapidly. Do **not** claim faithful infinite-oscillation hardware behaviour while simultaneously guaranteeing no runaway output.
- **Tape character:** process each repeat through record/playback-style filtering, soft saturation and independently bounded wow/flutter; multi-head modes read one write buffer at different relative head positions. Model inertia of tape-speed change when time is altered, yielding optional Doppler glide. Offer **Crossfade Time Change** for clickless pitch-preserving transitions. These two behaviours must be clearly selectable and tested.
- **Digital character:** clean repeat, bandwidth-limited repeat, and an optional carefully controlled era converter/grain texture. Unlike a tape loop, changing rack delay time need not pitch-bend unless the selected mode explicitly does so.
- **Return shaping:** 12/24 dB/oct HPF and LPF or two-pole equivalents, feedback tone per repeat, adjustable saturation, input drive and wet return tone. Put **feedback filtering inside the loop** so repeat N is progressively darker; distinguish from the post-return EQ that colours all repeats equally.
- **Transient/phrase throw:** *Echo Throw* momentarily raises the input **send into the delay** without increasing dry level or suddenly multiplying the feedback. Trigger by host automation, supported MIDI, or deliberate UI interaction; an optional transient-threshold gate should be honestly labelled a general transient detector, not an isolated vocal-chop detector.
- **Timing:** Sync, Left/Right offset, Stereo Width, Ping-Pong, Ducking, Freeze/Infinite (optional with explicit stop and safety), Return Gain, Tail Bypass/Kill. Crossfade instantaneous mode changes; preserve echo tails through transport stop only if a selected *Tails Continue* mode explicitly permits it. Stop/restart policy must be deterministic for offline bounces.
- **High-frequency/repeat control:** defaults must not put a 300 Hz rumble into every echo. Start wet HPF around 180–350 Hz, LPF around 3–8 kHz; adjust per instrument and bass role.

### A12.4. Interaction with drums and rhythm

- Sample Mix has a **stereo sample bus input**. It does not inherently know where Drum Mix's kick and snare are. Optional external sidechain ducking works only when the DAW actually routes it; show *EXT SC CONNECTED / NO EXT SC* accurately.
- Prefer **dry, forward sample transients** with **effect returns behind the drums**. Duck reverb and echo returns from the source envelope or external kick sidechain, independently of Sample Mix's main-bus compressor. Do not double-duck accidentally.
- Provide **Pre-/Post-Rhythm Gate send routing** to decide whether gate chops still have reverb/delay tails. A post-gate send generates tails only from surviving hits; a pre-gate send can fill rhythmic holes. Show the actual routing.
- If reverb feeds delay or delay feeds reverb, restrict routing to explicit **serial choices** (`REVERB -> DELAY`, `DELAY -> REVERB`) with controlled sends and no hidden zero-delay feedback. Default parallel processing; no arbitrary free-running feedback matrix in V1.
- Mono compatibility test is mandatory: stereo space should not produce huge anti-phase returns that disappear in mono. Add return-only width control, mono effects option and a mono-check button; do not damage the dry centre just to create a large stereo impression.

### A12.5. Sonic starting-point recipes (audition, not historical claims)

| Use case | Reverb | Delay | Suggested space approach |
|---|---|---|---|
| Dusty soul loop | Crate Room, 0.4 s, wet 5% | Off | Mostly original-record ambience |
| Rhodes / electric piano | Small room, 0.65 s, wet 7% | Tape 1/8 low feedback, 3–5% wet | Modest depth, darkness only on repeat |
| Horn stab | Early reflections 50 ms, wet 7% | 90 ms slap, wet 5% | Thick but still percussive |
| Vocal chop | Rack Plate 0.9 s, 20 ms pre, wet 6% | Dark 1/8 or 1/4, feedback ~20%, wet 8% | Duck both returns under consonants |
| Piano stab | Room 0.35 s, wet 5% | Single 1/4 throw on last chop | Do not mask kick/snare |
| Dark cinematic break | Chamber 1.2 s, HPF wet 300 Hz | Multi-head echo 1/8, 12% return | A creative accent, not default on every sample |
| Late-night vinyl | Ambience 0.25 s, mono return | Rare soft slap 80 ms | Keep it intimate, narrow and dry |
| Hook transition | Gated/Reverse Bloom 0.4–0.8 s | Dub throw with feedback ~40% and filtered decay | Automate only at phrase endings |

All settings are *engineering starting points*, never measured artist/hardware presets. Mix percentages must be calibrated with a defined internal wet/dry law and verified for perceived level consistency.

### A12.6. Reverb/Delay performance, reliability and fidelity acceptance

1. Generate impulse responses for every reverb and assert distinct measured **RT60**, early-reflection timing, frequency-dependent decay and stereo correlation. Test output energy decays to a bounded range for every supported mode.
2. Inject impulse trains at different BPMs and verify delay repeat times in samples (correct within interpolation tolerance) at 44.1/48/88.2/96/192 kHz; stress very small host blocks and arbitrary block boundaries.
3. Ensure **reverb OFF** and **delay OFF** produce no unintended audible output or ongoing CPU use beyond lightweight fixed overhead; *Tail* vs *Hard Kill* bypass must be deliberate and distinguishable.
4. Check extreme feedback, time-automation, host-BPM jumps, parameter preset switching, silence, DC offset and denormal inputs for NaNs/Inf, runaway growth, sharp pops, clipping spikes and dropped channels.
5. Test source-duck vs external-sidechain duck, including missing sidechain, dropouts and stop/start. Do not silence delay tails because the detector itself lost a sidechain signal.
6. Null-test dry bypass and check that parallel return summing/latency correction does not colour the dry source or introduce a comb filter. With wet at zero, the wet-engine processing must not change the output signal.
7. Validate musical usefulness on mono piano chops, stereo Rhodes, horns, vocal phrases, full-band samples with bass and two-bar loops played against Drum Mix. Evaluate effect tails during gaps and snare hits, level-matched.
8. Implement a Mac-first low-CPU DSP design: preallocate all FDN lines, tap buffers and interpolators; no allocation or mutex in the audio callback; parameter smoothing; detect denormals; document actual CPU cost at 48 kHz, 128-sample blocks on Apple Silicon. Provide a quality switch only where there is a real measured benefit.

**Licensing/truthfulness:** Build original algorithms and original UI. Do not redistribute copied impulse responses, preset dumps, proprietary model code, factory graphics, artist trademarks as endorsement, or claim to be an exact emulation of any named unit without validated measurements and appropriate rights.

**Period reference sources:** [Yamaha SPX90 review (1986)](https://www.muzines.co.uk/articles/yamaha-spx90/1392); [Yamaha SPX90 review (1991)](https://muzines.benhall.co.uk/articles/hands-on-yamaha-spx90/7549); [Alesis MIDIverb II review (1987)](https://www.muzines.benhall.co.uk/articles/alesis-midiverb-ii/2475); [MIDIverb II manual (factory program groups)](https://synthfool.com/docs/Alesis/MidiVerb2_Manual.pdf); [Lexicon PCM70 review (1986)](https://www.muzines.benhall.co.uk/articles/lexicon-pcm70/11504); [Lexicon 480L reference](https://help.uaudio.com/hc/en-us/articles/33194625601044-Lexicon-480L-Digital-Reverb-and-Effects-Manual); [Roland RE-201 history](https://www.roland.com/au/products/rc_re-201_space_echo/); [Valhalla DSP vintage algorithm discussion](https://valhalladsp.com/2023/02/10/valhallavintageverb-the-modes/).

## A13. Arrangement / tonal interaction with Drum Mix

Sample Mix and Drum Mix are separate processors on separate buses:

```
Melodic chops / loops / sampled instruments ----> SAMPLE MIX ----> Music Bus --\
                                                                           --> Main Mix
Kick + snare + hats / drum break -------------> DRUM MIX  ----> Drum Bus ----/
Bass instrument ----------------------------------------------------------/
```

A suggested work sequence: establish Drum Mix groove and kick weight; select Sample Mix **Bass Role**; adjust sample tone so melody remains readable around the drum body; optionally send a kick-trigger to Sample Mix's sidechain for 0.5–2 dB of selective ducking; keep bass and stereo centre coherent; check the *combined* mix at level-matched playback. Provide a **“With Drums” checklist** and a short integrated quick-start document; do not have the plugin falsely imply access to Drum Mix's audio unless a host-routed sidechain is present.

## A14. Processing pipeline and order

Suggested V1 layout (all processing reorder controls use small, predictable and validated routing graphs):

```
Stereo INPUT / trim / DC guard
      |
      +---> DRY delay / routing / phase alignment --------------------------+
      |                                                                    |
      v                                                                    |
Bass role / rumble HPF / pre tone EQ                                       |
      |
Sampler conversion and output filter [separately bypassable]
      |
Analogue colour (tape / transformer / tube / console)
      |
Wow / flutter with guarded delay and coherent L/R modulation
      |
Dynamic EQ + optional external-SC low-band / broadband duck
      |
Gentle bus glue compressor
      |
Rhythm gate / filter motion [optional]
      |
Reverb send + Delay send [two separate wet parallel engines, optional serial]
      |
Post tone / stereo M-S / mono bass
      |
Vinyl texture mix [pre/post selectable, sensible transport behaviour]
      |
Safety soft clip OFF by default / final meter / output trim
      |
      +-------------------------------> latency-aligned wet/dry mix -------> OUT
```

For special workflows, permit **SAMPLER before/after FILTER**, **TAPE before/after COMPRESSION**, **VINYL NOISE before/after EFFECTS**, and **separate REVERB/DELAY sends with parallel default or guarded serial mode**. Do not build an arbitrary drag-and-drop routing matrix until the simpler modes are stable. Clearly show the effective order in the UI.

## A15. Eight primary performance macros

| Macro | Meaning | Internal mapping (must be real DSP) | Default |
|---|---|---|---|
| **DUST** | Authentic sampled/dusty texture | sampler bandwidth, quantisation, slight alias/output filter; does **not** secretly force audible crackle | 20/100 |
| **WARMTH** | Harmonic density | tape/transformer drive and gentle compensation | 25/100 |
| **FILTER** | Vintage soft top end | LPF + tilt, with source-aware non-destructive range | 20/100 |
| **BODY** | Musical low-mid presence | broad EQ + saturation low-mid focus, constrained by Bass Role | 30/100 |
| **WOBBLE** | Speed instability | linked wow and flutter, with safe depth | 0/100 |
| **SPACE** | Vintage depth, without washing out chops | reverb return send/level and ambience, with clearly visible independent Echo control | 10/100 |
| **WIDTH** | Stereo focus | M/S side scaling + low mono logic | 50/100 (unity width) |
| **POCKET** | Dynamic movement around drums | gentle glue / optional SC depth, with clear SC status | 15/100 |

**Add persistent Reverb + Echo mini-strips** directly beneath the primary macros: `REVERB [type] [send/wet] [decay] [duck] [bypass]` and `ECHO [type] [send/wet] [time division] [feedback] [throw] [bypass]`. These remain visible on the main page, independent of the Space macro, so a user can dial in a 90s room and delay in seconds.

**Important:** A 0–100 macro is not automatically linear; implement well-designed perceptual/log/soft-knee mapping, hard bounds, gain compensation and tooltips. **Never override manual advanced values invisibly.** Use an explicit “macro offset” layer or linked controls with a visible reset/override state.

## A16. How to measure rather than just “eyeball” the sound

A practical **Analyze** function should measure:

- LUFS short-term or gated comparison when enough material exists; windowed RMS for short clips.
- True peak or conservatively overestimated intersample-peak risk, plus sample peak.
- Spectral centroid, adjustable-band energy (sub / bass / low-mid / presence / high / air) and a *source-relative* frequency balance; avoid one fixed genre target.
- Transient vs sustained energy envelope; crest factor.
- Stereo correlation, M/S balance, energy below the mono crossover.
- Optional host-sidechain envelope and attenuation distribution.
- Percent clipped, out-of-range sample detection, DC estimate and mono fold-down delta.

Analyze should **suggest non-destructive recommendations**, not silently write values or claim to recognize instruments reliably. Provide **Before / After / Delta** views. Analysis should be thread-safe, low-CPU and not put FFT allocation on the audio thread; use preallocated FIFO and a background/UI analysis worker with safe read-only snapshot semantics where feasible. Do not make DSP dependent on screen visibility.

## A17. Presets need musical intent, not 50 random knob sets

Provide **at least 38 factory presets**, properly differentiated and level-matched:

1. **Classic Warm Chop** — moderate tape/transformer density, slightly softened highs; separate bass.
2. **Dusty 12-Bit** — period-style converter grain, mild post filter, no gimmick noise.
3. **Filtered Soul** — broad midrange emphasis, musical low-cut, rounded top.
4. **Smoky Rhodes** — warm lower mids, low-rate flutter, short stereo room.
5. **Jazz Basement** — restricted highs, light surface texture, subtly narrowed centre.
6. **Horn Stab Bite** — preserve attack, manage harsh presence, tight room.
7. **Piano Chop Knock** — controlled hammer spikes, defined midrange, slight tape.
8. **String Crate** — restrained wide movement, gentle low-mid cleanup.
9. **Vocal Flip** — de-ess/dynamic presence control, tempo echo, minimal pitch instability.
10. **Cassette Night** — bandwidth, hiss/warble (controlled and opt-in).
11. **Old Rack Sampler** — S950-inspired bandwidth and filter response.
12. **SP-Style Resample** — SP-inspired quantisation/alias and output filtering.
13. **Warm MPC Style** — less overt grit; converter character and musical tone.
14. **Sample With Bass** — low-end retained, mono bass, optional kick duck.
15. **Sample Without Bass** — confident HPF and midrange placement.
16. **Clean Golden Era** — punchy, controlled, with near-modern clarity.
17. **Late-Night Narrow Mono** — deliberate mono-ish centre and dry vintage tone.
18. **Tape Echo Chop** — rhythmically filtered, saturated delay returns.
19. **Dry 90s Crate Room** — 0.4 s room, high-passed return, restrained wet level, no echo.
20. **Rack Plate Vocal** — compact/dense 90s digital plate with 1/8 echo and ducked tails.
21. **Horn Slap** — 70–110 ms slap, tight early reflections, narrow centre.
22. **Dusty Digital Ambience** — short, slightly grainy rack room without obvious hall wash.
23. **Gated Stab** — nonlinear/gated digital effect on transitions, tight envelope.
24. **Multi-Head Night Session** — filtered three-head tape-style echo, gentle wow and sparse wet level.
25. **Chopped Dub Throw** — dark 1/4 delay with automated-safe feedback throw, very short room.
26. **Reverse Bloom Transition** — short swell/gated reverb on phrase ending; accurately label causal bloom vs true reverse.

27. **90s Filtered Bass Trick** — duplicate-lowpass bass lane from real low notes in a sampled loop; music lane remains distinct.
28. **Sparse 1993 Mix** — forward midrange, tiny or no reverb, very restrained early-reflection colour, clean enough for hard drums.
29. **Basement Amp Chop** — guitar-amp style sample grit, narrow cabinet midrange, mostly dry.
30. **ASR MultiFX Chorus** — subtle chorus + a short room for Rhodes or keys; no modern super-wide lush wash.
31. **Rack Pitch-Shift Echo** — faint octave-down echo repeats for a single music stab; keep dry source intact.
32. **Crate Record-Speed** — source-speed-inspired 12-bit bandwidth and pitch-color approximation (explicit label, not fake pitch-preserving repitch).
33. **1993 Plate Accent** — small plate, filtered return, occasional intentional accented chops.
34. **Prime-Time-Style Slap** — narrow short digital slap, slight return colour, dry sample unaffected.
35. **E-Mu-Style Lowpass Focus** — controlled low-pass with warm midrange; original per-output filter category without false exact clone claim.
36. **Dry Drum-Friendly Soul** — high-pass to make separate bass room, no reverb, subtle desk/tape tone, high snare clearance.
37. **Source Patina Keeper** — retain existing dusty source ambience and tail, slight record wear if already present, no gratuitous generated hiss.
38. **Phasey Keys Rack** — restrained phase motion on electric keys, mono-check and lower-mid control.

Avoid preset names that imply endorsements by particular producers. Each preset must specify **assumptions** about source, bass role, wet level, noise state, expected use, and what to adjust first.

## A18. Common failure modes to design against

| Failure | Root cause | Required mitigation |
|---|---|---|
| Thin, lifeless loop | excessive high-pass | Bass Role modes and visualized cutoff |
| Washed-out sample | too much reverb/echo | low wet defaults, ducked return and short tails |
| Key drift | too much wow/flutter | conservative default, optional pitch stability and modulation indicator |
| Muddy bass mix | broad low-mid boosts | source-aware body bounds, dynamic low-band option |
| Mono cancellation | independent L/R delays/wobble | linked modulation and correlation warnings |
| Piercing horns | harmonics around upper mids | dynamic EQ / saturation focus / presence control |
| Glitchy “chops” | naive gate or reader jumps | smoothed envelopes and buffer crossfades |
| Loudness bias | drive raises loudness | consistent A/B loudness matching |
| Fake old sampler | just bitcrushing | differentiated SRC/quantizer/filter/playback stages |
| Laggy GUI | audio-thread work or overdraw | lock-free meter snapshots and cached vector graphics |
| Offline differs from live | random unseeded state / host transport | deterministic seeds and playback rules |
| Unusable host insert | wrong architecture/bundle/signing | real macOS arm64 VST3 install/test |

---

## A19. Historical deep dive — WHAT 1990s boom-bap producers actually did

**Why this matters:** A 1990s hip-hop sample bus did not acquire its character from a single generic lo-fi processor. The sound often combined a record with its own room and noise, *purposeful short sampling and repitching*, editing/retriggering, small converters and filters, creative bass extraction, and a particular desk/tape/mix. Some records are dry and aggressively forward; other records are hazy and spatial. Sample Mix must reproduce *causes* and usable workflows, not only stereotypes such as vinyl crackle, wobble, or one deep low-pass.

### A19.1. Evidence-first equipment and technique matrix

| Historical reference | Documented observation | Sample Mix requirement | Confidence / limitations |
|---|---|---|---|
| **DJ Premier / Gang Starr, early 1990s** | Explained that the **Akai S950** handles sampling while the **MPC60** triggers/programs it; the MPC was not necessarily the converter colouring the sampled music | Separate **S950-like sound path** from **MPC-like sequencing/feel**. On stereo audio, provide time/gate effects, but no false claim of reproducing MPC MIDI timing | First-person interview reported by Sound On Sound (2007), plus academic study. Do not conflate machines |
| **Pete Rock / early 1990s sample production** | Widely documented **E-mu SP-1200** work and *low-pass filtering samples to reveal or build a bassline*; experiments on the S900/S950 were discussed | Give **FILTERED BASS LAYER** a prominent, independently mixed parallel lane, with tuning/phase and masking cautions | Pete Rock and Large Professor interviews. This extracts filtered low frequencies, *not* a separated bass instrument |
| **Large Professor / early 1990s** | Described learning sample filtering from Pete Rock, taking top frequencies away to expose the bass part | A dedicated low-pass **sample-bass trick** with selectivity, HPF/sub cleaning and sidechain duck | First-person public radio interview, 2015 |
| **DJ Muggs / Cypress Hill, 1993** | Used **SP-1200**, sampling 33-rpm records at 45 rpm and pitching back down; processed some samples through **guitar amplifiers**; worked with separate SP outputs, analogue desks and two-inch tape | Add source-clock **record-speed workflow**, a **small-amp / re-amp** coloration mode, and optionally pre-desk source colour | Documented production/engineering interviews in Sound on Sound (2018) |
| **RZA / early Wu-Tang** | Used **Ensoniq ASR-10** and manipulated sample tempo/pitch according to musical feel | Add an **ASR-era effects family**, plus optional *true capture-and-repitch* design, clearly differentiated from streaming modulation | First-person interview coverage; ASR-10's internal effects documented in 1993 review |
| **A Tribe Called Quest / Bob Power** | Early sample-heavy recordings required precise transfer to multitrack; studio EQ and filtering clarified parts. Power later reflected that leaving some record texture can improve the whole track | Introduce **Source Patina** with noise-aware preservation; frequency-focused EQ; do not automatically strip all noise | First-person mixing-engineer interview, Mixonline |
| **J Dilla / 1990s** | Sources describe SP-12/SP-1200 then MPC machines and pronounced *independent rhythmic offsets*, with influential late-90s groove differences | Keep a future **MIDI/trigger sidecar** specification or bounded capture sequencer. Avoid marketing a continuous stereo insert as recreating unquantised per-pad swing | J Dilla interview and Pitchfork historical analysis; late-1990s examples are period-relevant, but his 2006 album is not evidence of 1990s gear |
| **DJ Muggs / Joe Nicolo, 1993 mix effects** | At least one 1993 landmark track used occasional **EMT 140 plate**, **Yamaha REV-7** and **Lexicon Prime Time II delay**, used sparingly | Add **Sparse 1993 Aux** preset mode with short/narrow reverb, single-tap delay and deliberate end-of-phrase throws; no automatic giant space | Direct engineer recollection, song-specific; **not evidence every boom-bap record used those units** |
| **Yamaha SPX90** | Period manuals show Early Reflections, Reverb, Gated/Reverse Gate, stereo Echo, Pitch, Chorus, Flange, Auto-pan, Freeze | Add *Rack MultiFX 90* effects with independent sonic mechanisms and compact one-program-at-a-time “hardware” mode | Verified device capability, **not** evidence it was on every specific rap recording |
| **Ensoniq ASR-10 built-in effects** | 1993 review describes internal DP/4-derived family: reverb, delay, chorus, compression/expansion at both instrument and bank levels | Add **ASR-style multiFX** family and optional pre/post sampler locations | Documented device behaviour, model is *inspired*, not a bit-exact code recreation |
| **Studio consoles / analogue multitrack** | Early 90s recordings often used multitrack transfers, desk EQ, analogue mix paths and sometimes tape | Add 2 or 3 restrained **channel / tape colour** variants, sensible gain staging, HF smoothing, emphasis on low-mid cut instead of unlimited bass boosting | Broad style documentation plus an individual 1993 record; no universal single desk model |

**Research links:**
- [Sound on Sound: Cypress Hill / Insane in the Brain, production and mix (1993 recording)](https://www.soundonsound.com/techniques/classic-tracks-cypress-hill-insane-brain)
- [Sound on Sound DJ Premier account summarized with original citation](https://truerecs.com/guides/dj-premier-gear)
- [Reverb: Pete Rock and the SP-1200, 1998 documentary](https://applink.reverb.com/uk/news/video-the-enduring-appeal-of-the-e-mu-sp-1200)
- [Large Professor interview — filtering from Pete Rock](https://www.weaa.org/2015-08-20/large-professor-part-2-i-really-live-through-this-music)
- [Pete Rock interview — filtered sample bass and SP routing](https://theboombapaddicts.blogspot.com/2009/11/dope-pete-rock-interview.html?m=0)
- [RZA and ASR-10 recording process](https://musictech.com/news/music/rza-on-wu-tang-clan-production-style/)
- [Music Technology, 1993 — ASR-10 technical review](https://www.muzines.benhall.co.uk/articles/ensoniq-asr-10/2397?theme=1)
- [Mix: A Tribe Called Quest / Can I Kick It? / Bob Power interview](https://www.mixonline.com/recording/classic-tracks/classic-tracks-tribe-called-quest-can-i-kick-it-429686)
- [Pitchfork — J Dilla's late-1990s rhythmic innovations](https://pitchfork.com/features/article/the-obscure-j-dilla-beat-tape-that-changed-music-forever/)
- [Yamaha SPX90 first-party archive and 1986 review](https://www.yamaha.com/en/about/experience/innovation-road/collection/detail/8006/), [period specification](https://www.muzines.co.uk/articles/yamaha-spx90/1392)

### A19.2. Major new feature — filtered bassline created from a sample

**Historical intent:** A chord, guitar, orchestral or soul loop sometimes contains a bassline that can be brought forward simply by filtering and resampling; contemporary producers may instead split a record into a melodic high-pass layer and a filtered low-pass layer. This is a *frequency-based layering technique*, not source separation.

**Signal model:** `original input -> LPF (bass lane) -> optional upper-bass cleanup -> nonlinear colour -> envelope + trim -> low-mid crossover/phase tool -> independently mixed bass lane`. A complementary **music lane** can high-pass the sample above a controlled crossover, then mix the lanes back together. Provide **Original + Bass** and **Split Bands** routing options. Always offer null-safe bypass of the entire stage.

**Inputs / controls:** `LPF cutoff 50–500 Hz`, `LPF slope 12/24/36/48 dB/oct`, `resonance` bounded, `bass body 70–180 Hz`, `sub rumble HPF 15–45 Hz`, `saturation`, `mono bass`, `envelope attack/release`, `bass lane gain -inf to +12 dB`, `phase invert`, `time alignment`, `mix`, optional `kick sidechain attenuation`. Use phase-coherent crossovers for Split Bands (or clearly disclose latency/phase consequences). In Original + Bass, **summation will change response**; make gain and phase behaviour observable, and guard against 3–6 dB uncontrolled boosts.

**Do not promise:** isolating a real bass guitar from other low-frequency instruments, recovering clean bass if drum kicks dominate the source, or deriving the source's MIDI notes. For full-band loops with kicks in the record, offer **Manual Extract** and a warning: low-pass filtering will preserve low drum energy too.

**Factory usage:** `90s Filtered Bass Trick`: choose music/source loop; LPF approx 100–160 Hz, gentle added upper harmonics to hear it on small speakers; output gain adjusted by ear; maintain centre. `Separate Bassline` mode: mute extracted lane or use as a subdued sub layer and high-pass music lane. Bass generation from an *entire stereo drum+music bus* is usually undesirable; user should feed only the relevant sample group.

**Additional UI:** A two-lane panel with musical **MUSIC** and **BASS** horizontal gain strips, crossover graph, polarity indicator, solo buttons, phase meter and live low-frequency envelope. Tooltips must explain that this is spectral filtering, not stem separation.

### A19.3. Major new feature — source-speed, repitch and 1990s sample-time tricks

**Historically grounded process:** Play a 33⅓-rpm record at 45 rpm to shorten the sampling duration, then play the recorded material slower inside a 12-bit sampler. This changes harmonic content and plays back converter artefacts differently from a modern high-quality timestretch. DJ Muggs reported doing it. The input-to-playback speed ratio is `45 / (100/3)` = **1.35**. The approximate octave/cent displacement is `12 * log2(1.35)` ≈ **+5.19 semitones** when the record is captured faster, before slowing it back; implement actual rate relationships rather than asserting a 45/33 knob merely changes tone.

A real-time plugin **cannot retroactively sample a record at 45 rpm** from an ordinary already-rendered stereo file. There are two valid products:

- **V1 insert approximation**: intentional rate conversion / decimation and replay-filter coloration; selectable 33→45 **audition bias** where actual waveform speed is unchanged. Label `Speed-Colour (effect approximation)`; this cannot recreate all musical-time changes.
- **V2 Capture & Resample module**: record an internally bounded phrase of user-selected length (1/2, 1, 2, 4 or 8 bars or a time limit), resample at a ratio, apply converter and filtering at the right stage, then *play that phrase back* host-locked, with clear armed/captured/playing states. Support 45→33 inverse, constant true repitch (pitch follows speed and time), pitch-preserving timestretch as a separate optional algorithm, slice start/end, reverse and crossfade boundaries. Capture audio requires memory accounting, persistence decisions and licensing consideration for storing users' own copyrighted samples; do not include third-party copyrighted audio.

**Engineering testing:** feed synthetic harmonic sequences and an original bass/piano phrase; verify the pitch shift exactly follows the chosen speed ratio; verify rendered length, continuity at loop boundaries, sync after host seek, no rate-dependent buffer overruns. When capture is not yet built, **disable** rather than show a fake working button.

### A19.4. Major new feature — amp/re-amp / rough source colour

DJ Muggs described running selected samples through guitar amplifiers. This is a distinct source-colour path and should not be approximated with nothing more than `tanh()` or tape saturation.

Implement **AMP CRATE** as a selectable **parallel or insert** processor with separate `Drive`, `Pre HPF`, `Pre Presence`, `Amp Voice` (Small Solid-State / Driven Combo / Narrow Speaker), `Cabinet Filter`, `Output`, `Mix`, `Noise` (off by default) and `Oversampling`. DSP should combine a frequency-shaped nonlinear preamplifier, soft/clipped stages with frequency dependence, optional sag/envelope dynamics, minimum-phase or original licensed IR cabinet convolution / physically designed multi-pole cabinet filters. The default cab tone should be bandwidth restricted with upper-mid grit, **not** a high-gain guitar solo amp.

**Key use cases:** trumpet sample too smooth → slight harshness and midrange density; dark piano chop → speaker-like focus; one-shot stabs → substantial grit via parallel mix. Avoid applying 100% high-drive amp colour to an already dense full soul loop by default.

### A19.5. Major new feature — 1990s rack multi-effects and subtle modulation

The 1990s palette is not just reverb and tape delay. SPX90 and ASR-10-era processors included pitch shift, chorus, phaser, flange, tremolo, pan, early-reflections, reverse gate and limited freeze/sampling effects. These were often combined as individual rack programs or chain choices.

Implement an independently bypassable **RACK 90** block with seven choices (complete algorithms, not aliases):

1. **Micro Detune/Double:** two delay taps with independently controlled pitch offsets (suggested start ±3–8 cents), timing 8–35 ms, small stereo depth, mono-compatible level; for horns and strings. A true pitch-shifter needs appropriate DSP; delay modulation alone is *chorus*, not static pitch shift.
2. **Short Chorus:** moving delay-line pair, frequency-shaped modulation, reduced highs, 0–12% wet typical; manage stereo correlation.
3. **Small Phaser:** configurable stable allpass stages and low feedback; subtle motion on Rhodes/piano phrases.
4. **90s Flange:** fractional modulated short delay with guarded signed feedback, smooth parameter control, optional tempo rate.
5. **Rhythmic Tremolo/Auto-pan:** amplitude modulation 1/2–1/16 beat with host-transport alignment, phase and stereo balance; preserve mono if desired.
6. **Pitch Echo:** pitch shifting only the repeats (not the dry sample), e.g. -12 or +7 semitones per echo; feedback filters and overload control.
7. **Lo-Fi Freeze / Gate:** bounded hold/buffer freeze and SPX-like gated ambience; **not** labelled a full creative sampler. Implement buffer clicks management and a clear Freeze button.

**Placement choices:** pre-sampler, post-sampler, pre-reverb, or wet-return only. When effects run pre-sampler, their bandwidth and pitch modulation are also degraded by the sampler. On wet-only routing, dry tone remains intact. Add **Hardware Slot** mode: restrict the RACK 90 block to one selected program at a time, as a period-inspired workflow constraint; normal modern mode permits independent reverb/delay in parallel elsewhere.

**Avoid falsified history:** these effects were available in the era; **do not assert** every classic producer used each one, or that a generic 90s rack program was on the original recording.

### A19.6. Stronger default musicality — era-appropriate space, NOT permanent washy effects

**Specific documented example:** For a major 1993 recording, Joe Nicolo and DJ Muggs described an EMT 140 plate or Yamaha REV-7 reverb, with Lexicon Prime Time II for delay, **used sparingly**. This strongly supports a **dry-first** preset family, not reverb at 20% and three echoes across every sample bus.

Introduce **SPACE BEHAVIOUR** selector in the reverb/delay panel:

| Mode | Suggested default | Behaviour |
|---|---|---|
| **Dry Room 1993** | Small-room or early reflection, around 0.25–0.55 s, return under 5–8%, low-passed at 5–8 kHz | Subtle room placement; no obvious diffuse tail |
| **Plate Accent** | 0.6–1.1 s small plate, predelay 10–25 ms, return around 4–9%, filter below 200–300 Hz | Only enough to make a chop feel seated |
| **Rack Slap** | One tap approx 70–130 ms, very low feedback, high-pass/low-pass repeats | Thickens a selected phrase, not constant wash |
| **Prime-Time-Style Echo** | Modulated/slightly bandwidth-restricted digital delay, 1/8 or 1/4 tempo if wanted, feedback 10–30% | Distinct from tape; preserve dry snare/chop |
| **Dub Throw** | Delay send 0% most of the time; ramp only for ending phrases, feedback 20–45%; filters | Creative special effect, not mandatory East Coast default |
| **Rack Nonlinear Stab** | Short gated or reverse-style rise, 100–350 ms | Accent only selected events, not the complete continuous bus |

**Send automation:** support parameter automation on the effect *send*, per-return ducking, and optional local end-of-bar `THROW` button for performance. Do not build a phrase-intelligence algorithm that falsely predicts an upcoming sample ending from nonexistent lookahead; MIDI or UI trigger should be the explicit source when needed.

**Caveat on classic engineering descriptions:** Bob Power described delaying studio synchronization references by around 100 ms for feel adjustment while committing samplers to tape. That was a *tracking/synchronization technique*, **not** evidence that a 100-ms audible echo was added to the finished sample. Do not confuse the two.

### A19.7. 1990s mix colour and sonic priorities

Prioritise, in order: (1) source sample and chop boundaries; (2) repitch/filtered bass and musical phrase; (3) separation from drum/bass; (4) sampler bandwidth and nonlinear output path; (5) gentle desk/tape/speaker colour; (6) minimal room/echo; (7) deliberate special effects. Many famous records gain much of their dynamics from **the recorded loop itself**. Do not compress every sample flat simply because the plugin is labelled boom bap.

**New CONSOLE era choices:** `Warm Desk`, `Forward Midrange`, `Narrow Tape Bus`. Each has a calibrated drive stage, one tasteful broad EQ tilt, optional output transformer-like saturation and selectable oversampling. Do not claim emulation of a specific Neve/SSL/Trident/EMT unit without actual measured calibration. For **Forward Midrange**, permit subtractive cleaning around 250–500 Hz to reveal low end before any bass boost; follow the album engineers' reported practice rather than forcing a generic +6 dB at 80 Hz.

**Preserve sampled ambience:** Add `Patina Preserve` control that keeps source noise/room/small tails when the Rhythm Gate closes: `Tight Cut` versus `Tail Pass` envelope options. A continuous stereo input cannot separate the room from the musical source, so this is an envelope/routing choice, not a magical restoration algorithm. A short multi-tap pattern can be smoother than aggressive silence gates.

### A19.8. Updated signal flow and CPU prioritisation

```
STEREO INPUT (sample bus) + optionally external kick SIDECHAIN
  |
  +-- dry latency-aligned monitor/reference -------------------------------+
  |
  +-- SOURCE SHAPER (HPF / EQ / prefilter)                                  |
  |     |                                                                  |
  |     +--- OPTIONAL filtered sample BASS lane -> phase -> gain --------+  |
  |     |                                                              |  |
  |     +--- MAIN MUSIC lane -> vintage sample sound -> AMP CRATE -------|--+
  |                                    |                               |  |
  |                          console/tape colour                       |  |
  |                                    |                               |  |
  |                           RACK 90 modulation                       |  |
  |                                    |                               |  |
  |                      gentle sample-bus dynamics --------------------+  |
  |                                    |                                  |
  +-------------------------- RHYTHM GATE / CHOP                            |
                                       |                                    |
                    +------------------+------------------+                 |
                    |                                     |                 |
                 REVERB SEND                          ECHO SEND             |
                    |                                     |                 |
              ROOM/PLATE/GATE                       RACK/TAPE/MULTITAP      |
                    |                                     |                 |
                RETURN EQ                             RETURN EQ            |
                    |                                     |                 |
               RETURN DUCK                            RETURN DUCK          |
                    +------------------+------------------+                 |
                                       |                                    |
                                  FINAL TONE                                |
                                       |                                    |
                           wet/dry + phase + level match <------------------+
                                       |
                               OUTPUT / METERS
```

**Reality check:** The low-pass branch is *filtered full-band audio*; reverb sends cannot know which instrument is playing. The graph indicates flexible choices, not a requirement to evaluate every algorithm for each input. Bypass disabled stages entirely where possible. On M1 Ultra at 44.1/48 kHz 64–128 frames, measure processing cost of `V1 Essential`, `90s FX`, `HQ` rather than invent fixed CPU numbers. New reverb and RACK90 engines require preallocated buffers, transport-safe effects, coefficient smoothing, no allocations in the audio callback, M1 macOS testing and stable saved state.

### A19.9. Historical authenticity acceptance matrix

Build **source-backed musical scenarios**, not one global metric called "boom bap amount":

1. **Hard sparse 1993 beat:** dry forward sample, minimal FX, filtered low-mid cleanup; verify the most audible change is harmonic/bandwidth tone and the drums retain separation.
2. **Filtered bassline technique:** a synthetic source with a real low bass note plus layered higher chords; confirm filtered lane retains the bass partials and reduces the upper spectrum. Feed same tone with kick energy and prove the plugin does not falsely isolate bass.
3. **SP-style capture:** test 33⅓/45 speed ratio math, playback pitch, converter, output filter and loop boundary; do not pass with only generic bit reduction.
4. **ASR-style FX:** chorus, pitch-echo, small room and gating must exhibit objectively different modulation/delay/impulse traces; effect parameter changes measurable and audible.
5. **Guitar-amp sample colour:** verify cabinet filtering and harmonics differ from tape/transformer at matched loudness. No audible DC or unstable resonance.
6. **1993 room/plate/delay:** with effects off there is bitwise or latency-aligned transparent dry signal; at sparse presets, measurable short late tail but preserved midrange and no bass smear.
7. **Vintage vs modern modes:** zero audible record crackle unless user explicitly adds it; no forced cassette hiss on a clean record sample; compressor gain reduction conservative.
8. **Mac acceptance:** build and load native arm64 VST3 in Studio One; test automation, M1 Ultra CPU, preset recall, Retina scaling, 64/128 buffer sizes, host tempo changes and offline bounce repeatability.

### A19.10. How to describe the plugin without false claims

Use language such as `inspired by period sampler behaviour`, `rack-era ambience`, `filtered-sample bass technique`, `record-speed resampling workflow`, `analogue console-style character`. Do **not** advertise `exactly used by DJ Premier`, `authentic EMT 140 impulse response`, `true SP-1200 clone`, `AI separates bass from a complete stereo loop`, or `sample reshuffle via a standard realtime effect` unless a specific technical and legal basis exists. Hardware product names belong in internal research/reference metadata, not as implied endorsed factory preset brands. The engineering team should state whether each mode is: **historical mechanism reference / original DSP implementation / verified hardware-calibrated emulation**.

---

## MAGNETIC DYNAMICS — HARDWARE-INSPIRED CHARACTER ENGINE (REQUIRED ADDITION)

**Goal.** Add a selectable **Magnetic Dynamics** processor inspired by the **Tegeler Magnetismus 2** as a first-class module, not merely a tape-saturation preset or an extra `tanh` curve. It must recreate the hardware's *functional interaction* while being clear that sonic identity cannot be guaranteed absent hardware profiling.

### Verified hardware behaviour to model

1. **VCA compressor first**: Threshold, Ratio (from unity up to Limit), a **10-position coupled Timing** switch, and **Makeup Gain**. Published Timing endpoints span approximately **7 ms attack / 11 ms release** to **1.3 seconds attack / 4.5 seconds release**; the **eight intermediate pairs are not specified by the manufacturer's current product description** and must not be invented as hardware-accurate.
2. **Makeup Gain is also a drive control** into the following transient stage. Treat compression makeup and transient-stage operating level as causally linked in Hardware-style mode; show the gain-stage meter there.
3. **The Flux stage rounds transients rather than simply amplifying or attenuating sustain.** Three Flux modes alter the time window of the transient shaping: **Eisen (widest)**, **Kobalt (intermediate)**, **Nickel (narrowest)**. Flux **Intensity = 0** genuinely disables the shaping stage.
4. **An output transformer follows the transient stage.** It provides level-dependent colour/density, with an Output level control. The hardware does **not** have three Flux-mode transformers or a physical tape transport; tape wow, flutter, hiss, head bump and tape speed belong to the separate Tape engine, not this model.
5. **Two useful meters**: gain-reduction LEDs for the VCA; VU-style internal level meter for the transient operating point. Manufacturer guidance: aim loudest peaks around the internal 0 mark to affect mainly transients; stronger drive may affect the body and become aggressive. This meter is a **calibrated software reference**, not a claim of exact hardware dBu mapping.
6. **Useful without compression**: VCA off/unity + Flux and transformer on. Also useful with Flux off and just the compressor. Full bypass, stage-level bypass, and exact latency-matched parallel mix are required.

### DSP design, actual implementation requirements

- Processor graph: `Input -> linked VCA dynamics -> Makeup/Flux input drive -> time-windowed, level-dependent transient-rounding nonlinear stage -> transformer-inspired output saturation -> Output -> compensated dry/wet`.
- VCA: linked stereo detector with documented peak/RMS mode, soft/hard knee as needed, bounded ratio including Limit, accurate attack/release detector smoothing; 10 switchable **paired** Timing presets in hardware-style mode. Expose optional separate Attack/Release values in **Extended** mode without presenting them as original hardware controls. Timestamp/sample-rate independent interpolation; update coefficients without clicks.
- Transient rounder: combine short/long envelope detectors and derivative/flux estimation with a **stateful, signal-level-dependent nonlinear transfer law**. Process transient excursions differently from sustained harmonics using a finite, mode-dependent temporal window. Make envelope sensitivity, spectral response and nonlinear knee audibly distinct from a plain transient gain shaper or static soft clip. Prevent DC/overshoot and stabilize under dense polyphonic input. Flux-mode windows must be ordered `Eisen > Kobalt > Nickel`, but **do not claim measured window durations** until verified against the hardware.
- Transformer-inspired output: drive-dependent saturation and harmonic generation, memory/envelope-dependent modulation where beneficial, appropriate bandwidth and phase response, controlled LF intermodulation, energy conservation/level compensation and low-frequency handling. It is **one output stage**, never three Flux-selected physical transformers. Test drive/output interactions.
- Preserve the characteristic **tape-like rounding without inventing tape-machine functions**. Optional separate Tape engine remains independently selectable. This must still sound distinctive with all existing Tape/Sampler stages off.
- Oversample nonlinear stages at 2× or 4× selectable; avoid aliasing while retaining legitimate bass harmonics. Use DC blocking, denormal/NaN guards, smooth bypass and preallocated state. Keep processing realtime safe on Apple Silicon.
- Stereo: linked compression and default coherent L/R Flux processing to avoid stereo image drift; optionally adjust link in Extended mode with a correlation warning. Maintain stable and host-reported latency, aligned global wet/dry, deterministic offline renders.
- Gain staging: mark explicit `Input`, `VCA GR`, `After Makeup`, `Flux VU`, `Transformer Drive` and `Output`. When increasing Makeup Gain to drive Flux, let users reduce final Output and audition matched loudness; never auto-undo intentional coloration.

### Parameters and Mac-first UI

Place an elegantly styled **MAGNETIC DYNAMICS** page in the existing premium **Midnight Copper Studio** interface (not a photo of Tegeler hardware): brushed-charcoal panel, warm amber VU, copper knobs, precise segmented GR display, clearly labelled signal-path LEDs. Show the three stages in order, with animated but accurate input-to-output gain indicators and live envelope-contrast graph.

| Control | Requirement |
|---|---|
| Mode | Off / Magnetic Dynamics / Extended |
| VCA Enable | Independent on/off |
| Threshold | Full automatable compressor threshold |
| Ratio | Unity to Limit, showing actual numeric ratio or Limiting |
| Timing | 10 stepped coupled attack/release positions; label precise numbers **only after verification**; use `Fast 1`…`Slow 10` otherwise |
| Makeup / Flux Drive | One deliberately linked gain control in Hardware-style mode; optional explicit stage input trim in Extended |
| Flux Mode | Eisen / Kobalt / Nickel, with explanatory wide/medium/narrow transient-window captions |
| Intensity | 0–100%, where 0 is demonstrably neutral for the Flux stage |
| Transformer | On/Off plus optional Extended drive/calibration (do not claim hardware has a transformer bypass switch) |
| Output | Output stage level and harmonic drive interaction; provide additional final safety trim if necessary |
| Mix | 0–100% phase/latency-aligned dry/wet, a **software extension** not claimed as a hardware panel control |
| Metering | Live VCA GR LED + calibrated software Flux VU and separate final peak |

Use host-automatable stable parameter IDs such as `mag.enabled`, `mag.ratio`, `mag.timing_index`, `mag.flux_mode`, `mag.intensity`, `mag.makeup_gain`, `mag.output`, `mag.mix`. Save all states. A small help icon explains the complete signal flow and the fact that it is **not itself tape emulation**.

### Model-identification and testing plan

If the developer has access to a real Magnetismus 2 (local analog I/O or a legitimately accessible hardware test service), create **permissioned reference captures** at calibrated levels and all three Flux modes with: impulses/drum one-shots, multilevel sine sweeps, 2-tone IMD probes, sustained tones, step bursts, stereo L/R and full loops. Measure envelope recovery, spectrum/THD-vs-level, transient peak shape, timing, gain/stereo tracking and noise floor. Fit DSP parameters against *both* measurements and subjective level-matched listening. Respect test-source licensing. **No exact-gear emulation claim without this stage.**

Automated acceptance: mode independence and bypass nulls; `Intensity=0` changes no Flux audio; the 3 Flux settings yield measurably distinct time-window response; VCA off vs on; transformer low/higher drive harmonic difference; 10 timing indices are stable; predictable level vs makeup/output; distortion/aliasing, stereo correlation, no clicks with automation; latency-aligned 0/50/100% wet; replayable preset state; Mac arm64 host validation. Listen to level-matched low/medium/high dynamic source material. Reject a one-knob saturation approximation as incomplete.

### Sample Mix-specific behaviour and presets

- **Default position:** after sampler/filter/primary colour, on the **dry musical path before the parallel Reverb/Delay sends/returns**. This prevents long reverb tails and feedback repeats from being unintentionally crushed or saturated. Permit a clearly labelled `POST SPACE` creative option only with safety limits, correct routing and feedback tests.
- **Gentle vinyl/soul loop:** 0–2 dB GR, lower Intensity, Eisen wide-window audition, level matched. These are musical starting points, not factory-hardware measurements; compare sustained Rhodes/piano chords for unwanted pumping or pitch artifacts.
- **Sample chop density:** Kobalt or Nickel audition for short horn/piano/vocal stabs; control high-mid hardness, maintain note attack intelligibility and avoid smearing sample-trigger timing.
- **Sustained sample safety:** stereo-linked detection, bounded gain recovery, optional high-pass detector, protect low-note and vocal tails; a short transient processor may have little audible effect on mostly sustained pads, which is acceptable and must be reported honestly.
- **Sample preset additions:** `Magnetic Soul Glue`, `Magnetic Chopped Stabs`, `Flux-Only Vinyl`, `Magnetic Sample Crunch`. Add on top of existing **38** presets (minimum **42**); retain Bass Role, route order, reverb/delay bypass/send state and calibrated levels in each preset.
- Do not combine Flux processing, Tape saturation, SP resampling and vinyl wear behind a single hidden `WARMTH` macro. Each retains explicit enable/gain staging so the sonic contribution can be A/B tested separately.

### Source accuracy and naming

- Manufacturer product and verified signal path: https://www.tegeler.com/en-US/MAG2
- Manufacturer explanation of tape-like sound **without tape**, and **one output transformer**: https://www.tegeler.com/en-US/News/Details/189
- This is a **Magnetismus 2-inspired processing model**, not a verified component-level clone. Never represent algorithms, dial mappings, time constants beyond manufacturer-disclosed endpoints, impulse responses or transformer behaviour as exact without reference-unit measurements. Do not use Tegeler artwork, trade dress or logo; release UI should use the original descriptive name **Magnetic Dynamics** and mention inspiration only in appropriate technical documentation, subject to normal trademark review.

---

# PART B — MASTER BUILD PROMPT FOR CLAUDE CODE / CURSOR / CODEX

> **Copy everything from “BEGIN MASTER PROMPT” to “END MASTER PROMPT” into a coding agent with local project/build access.** The agent must write actual source code, compile on macOS, run tests, and report evidence. The document's Part A is the audio/DSP product specification and remains binding. If the agent can read the complete file, supply this file directly alongside Part B. Do not let the agent replace implementation with a generic plan.

## BEGIN MASTER PROMPT

You are a senior **C++ real-time DSP engineer**, plugin architect and premium macOS audio-product UI designer. **Build a working plugin called “Sample Mix.”** It is a **boom-bap melodic sample/chops bus stereo VST3 effect** and a cohesive visual companion to **Drum Mix**. Follow the complete attached **Sample Mix** analysis (Part A) as the sonic specification.

### MISSION / DEFINITION OF DONE

Deliver a real `.vst3` macOS bundle that loads **natively on Apple Silicon (arm64)** in **Studio One 7 on the M1 Ultra**, processes an actual stereo sample bus, has smooth and musically meaningful DSP controls, professional and beautiful Retina-ready GUI, accurate latency, stable automation and presets, reliable A/B, offline rendering, runnable tests and installation docs. **This is a build request. Do not stop at a design or mock-up.**

### PLATFORM PRIORITIES

1. **macOS Apple Silicon arm64 is non-negotiable V1**. Inspect the Mac and its macOS, Xcode/Apple Clang, CMake and Studio One environment. Do not claim tests unless actually run.
2. **C++20 + JUCE 9 stable pinned tag**, CMake project. Verify the exact JUCE tag and toolchain compatibility; never reference a nonexistent API. No Node, browser runtime, network or ML-model download in the plugin UI or audio path.
3. Use JUCE CMake `juce_add_plugin` with `FORMATS VST3` (optionally AU after VST3 works). Product display name `Sample Mix`. Bundle ID chosen by project owner; don't pretend an unowned domain is owned. Stable plugin manufacturer and identity settings across versions.
4. Native `arm64` first. After V1 success, optional Universal 2 (arm64/x86_64) and optional macOS AU. **Windows 11 x64 is phase-later** and must not compromise Mac stability or UI.
5. Require runtime operation fully offline; external sidechain optional where supported, main stereo I/O mandatory. Support mono input where reasonable by well-defined channel adaptation; never crash if a bus is absent.
6. Use a modular DSP core and a common design system so both Drum Mix and Sample Mix can share theming and UI components **without sharing drum-specific DSP assumptions**.

### IMPORTANT AUDIO TRUTH / PRODUCT SCOPE

This is an effect on a *continuous stereo sample bus*. Do not promise authentic sample-slice rearrangement, arbitrary permanent tape-speed changes or clean removal of specific instruments without a genuine capture/slicer/separation engine. Expose streaming **Rhythm Gate / Chop Effects** separately from future **Capture & Chop**. Realtime pitch modulation via delay is valid; permanent rate change needs bounded capture/replay or offline conversion. No placebo controls; every visible parameter must alter real DSP.

**New mandatory hardware-inspired module:** implement **Magnetic Dynamics**, a distinct, optional three-stage model inspired by the Tegeler Magnetismus 2. Complete every control, DSP and acceptance item in the `MAGNETIC DYNAMICS` section above; do not substitute a static saturation preset or state that it is an exact hardware clone without profiling.

### FULL ENGINE REQUIREMENTS

#### Module 1 — Input, signal safety and dual-path routing

- Stereo L/R main input and output, optional external stereo sidechain input (host-dependent) with safe fallback and visible status.
- Input trim approx -24 to +24 dB, output trim -24 to +24 dB, correct meter calibration, silence handling, DC rejection in nonlinear paths.
- True bypass (transparent as practical, including reported latency) and latency-aligned dry/wet.
- Sample-rate support 44.1, 48, 88.2, 96 kHz; test 192 kHz where practical. Host block size including 1, 16, 32, 64, 128, 256, 512, 1024, 2048 frames.
- No allocations, mutex waits, file I/O, logging, GUI messages or exceptions escaping inside realtime `processBlock`.

#### Module 2 — Bass Role / filter / character EQ

- Selectable **Separate Bass**, **Sample Contains Bass**, **Full/Reference**.
- HPF cutoff, slope; broad low and presence shelves/peaks; low-mid dynamic control optional; variable LPF with bounded resonance; tilt and subtle vintage rolloff.
- Proper coefficient updates and smoothing for filter sweeps. Hz and dB displays reflect actual values. Preserve enough range to handle bass-inclusive loops, not just aggressively filtered chops.
- Show Bass Role state in the main UI at all times.

#### Module 3 — Period-inspired sampler / rate converter

- Authentic conceptual separation of source antialias filter, rate conversion, 12-bit quantisation, configurable nonlinear companding, reconstruction/output filtering, intentional sampler aliasing and clean interpolation.
- Modes: Clean Vintage, SP-inspired, MPC60-inspired, S950-inspired; individual DSP characteristics must be measurable, not the same bitcrusher preset with different names.
- Controls: Model, Input, Effective Rate/Bandwidth, Bit/Texture Depth, Alias, Filter, Resonance (safe), Mix, Output. Proper state save and automation.
- Use preallocated buffers and correctly designed resampling/filtering. If a full model is incomplete, label a stage experimental and do not claim perfect hardware emulation.
- Separate intentional converter aliasing from the unwanted aliases of nonlinear oversampling stages.

#### Module 4 — Tape / transformer / tube / console

- At least 3 meaningfully different nonlinear curves with different harmonic spectra and dynamic behaviour. Prefer band-dependent drive and tone shaping to a generic `tanh` clone.
- Individual gain staging with input/output calibration; option for **Tape**, **Transformer**, **Tube**, **Console** and **Off**.
- Enable optional 2x/4x oversampling on nonlinear stages, aligned wet/dry paths, DC blocking and denormal handling.
- Tape model: mild nonlinear compression, subtle pre/post emphasis, adjustable HF softening, optional head-bump with low-frequency guard. Pitch wobble is separate.
- Default saturation does not flatten piano attacks or produce audible low-frequency pumping.

#### Module 4B — Magnetic Dynamics (VCA + Flux + Output Transformer)

Implement the *full MAGNETIC DYNAMICS design contract* and required Sample Mix routing above. Core: VCA Ratio/Threshold/ten paired Timing positions, Makeup stage as Flux Drive, three ordered Eisen/Kobalt/Nickel transient windows, continuously adjustable Intensity with truly neutral zero, one transformer-inspired output stage, independent toggles, operating-point VU and GR LED meters, compensated wet/dry, real original GUI, realtime-safe DSP and macOS host validation. Default **post-source colour / pre-parallel Space wet returns**. `POST SPACE` is an explicitly risky advanced routing alternative; do not introduce a feedback path. Preserve independent tape/vinyl/sampler engines.

#### Module 5 — Wow, flutter and record damage

- Independent Wow Rate/Depth and Flutter Rate/Depth; low-depth linked L/R by default, separate wide-creative control optional.
- Implement smooth fractional delay modulation with high-quality interpolation, no clicks at delay wrap/transport changes, preallocated safe buffer sizes and testable perceived pitch modulation.
- Original DSP-generated vinyl crackle, dust, filtered surface noise, tape hiss, mechanical hum option, dropouts and wear. Fine controls for density, level and source-follow/duck; factory defaults mostly off.
- Switch **Noise Pre / Post**; seed/transport policy ensures stable predictable offline renders; no audio files that require copyright clearance.
- Rate/depth in proper units with warning at extreme pitch instability.

#### Module 6 — Gentle bus dynamics / Pocket

- Stereo-linked soft-knee compressor; ratio 1.2:1–4:1, adjustable attack/release/threshold/makeup, bypass and wet/dry.
- Optional sidechain duck **External** and **Tempo Envelope** are distinct labeled modes; no synthetic claim of detecting kick if there is no external kick signal.
- Dynamic EQ mode can duck sample lows when kick sidechain hits, rather than pumping all frequencies; adjustable low cutoff band, depth (0–6 dB), detector response and crossover/filters.
- GUI: current sidechain routing status, peak attenuation and gain-reduction trace.
- Smooth all macro/automation changes without clicks; no hidden static duck that consumes bass in every preset.

#### Module 7 — Stereo focus

- MS width 0–200% with clear 100% unity position, true mono button, adjustable coherent low mono below ~70–180 Hz, channel balance, correlator, warnings.
- Distinguish true mono from merely narrow stereo; maintain output gain sensibly as width changes.
- Protect centre fundamentals and vocal readability; reversible controls and mono fold-down audit.

#### Module 8 — TWO complete 1990s-inspired engines: REVERB and DELAY (high-priority feature)

- **Implement the full Part A12 contract; do not simplify it to one stock reverb plus a generic delay.** At minimum, independent reverb algorithms: Crate Room, Rack Plate, Early Reflections/Ambience, Dark Chamber, Gated/Nonlinear, Spring-inspired and Reverse/Bloom. At minimum, delay algorithms: Tape Head, Multi-Head, Rack Digital, Slap/Double, Ping-Pong, Dub Feedback and Multi-Tap Rack.
- **Reverb:** distinct impulse responses and decay characteristics, early-reflection tapper + late FDN where appropriate, spectral damping, diffusion, mono/stereo modes, independent pre-delay, return filters, modulation, duck and optional wet colour.
- **Delay:** independent preallocated circular buffer and multichannel tap readers, host-tempo sync and free time, fractional interpolation, clickless safe time changes, optional tape-speed Doppler glide, feedback-loop low-pass/high-pass and saturation, external/input ducking, momentary *Throw*, safety-bound feedback and clearly specified transport/tail behaviour.
- **Routing:** independently bypassable wet sends by default, optional `Reverb -> Delay` or `Delay -> Reverb` guarded serial mode, pre/post rhythm gate send, independent send/return levels, solo-return audition and no accidental digital feedback loop. All algorithm names should describe processing rather than claim endorsement by a hardware manufacturer.
- **Visible UI:** dedicated REVERB and ECHO compact strips on main page plus separate `REVERB` and `DELAY` advanced views under the `SPACE` tab. Include visually useful envelope/impulse shapes, coloured delay taps, BPM/ms readout, feedback/duck meters and live signal-flow indication.
- **Authenticity:** distinguish 90s rack digital reverb from dirtier 80s rack colours and tape-echo behaviour; preserve a dry forward boom-bap sample and make big/experimental tails opt-in. No sample-layer source separation claims.
- **Quality gates:** effect off/wet zero transparency, distinct IR responses, exact host sync, no clicks on time automation, feedback stability under extreme inputs, deterministic offline export and meaningful audible differences between modes. Low CPU on M1 Ultra without allocations or mutex on realtime thread.

#### Module 8B — VERIFIED 1990s PRODUCTION ADDITIONS (high priority, integrate A19)

Treat **Part A19 as a binding implementation contract**, not merely background history. Specifically implement:

- **Filtered Sample Bass:** independent low-pass sample-derived bass branch with two-lane MUSIC/BASS audition, phase/crossover control, optional kick sidechain and honest limitations. Add deterministic filtered-bass tests and a safe default.
- **Amp Crate:** a genuinely different preamp + cabinet-filter tonal engine, selectable between narrow/small driven amp voices, parallel wet/dry, measurable harmonics and cab transfer response; do not make it a renamed tube stage.
- **RACK 90:** real micro-detune, short chorus, phaser, flange, auto-pan/tremolo, pitch-echo, bounded freeze/gate algorithms; one-program hardware-style slot as well as flexible modern routing. Priority is **genuine DSP and useful sound**, not 20 decorative presets. Advanced modulation controls may be phased, but features cannot be marked complete until implemented.
- **Space Behaviour:** dry-first/short-room 1993 category, plated accent, rack slap, prime-time-like digital feedback with true send automation and triggerable echo throws. Reverb/delay mode choice is user-configurable; don't hardcode wet effect on every preset.
- **Source speed:** include faithfully labelled *rate/converter colour approximation* in V1; design and build V2 **Capture & Resample** only if requested and feasible. Do not claim an ordinary live stereo effect performs arbitrary sample rearrangement or speed reconstruction.
- **Source patina and desk EQ:** sensible low-mid subtraction, original ambience preservation, console/tape colour and matching output levels; avoid unsupported universal hardware claims.
- **Mac UI:** add premium two-lane bass-crossover page, AMP CRATE cabinet view, RACK 90 patch display and dry-first space presets, retaining **Midnight Copper Studio** theme. Every visible control must function, animate meaningfully, and have keyboard/trackpad access.

**Shipping rule:** These additions belong in the project plan and completion checklist. Implement in quality-driven milestones (see initial tasks) and do not declare a complete plugin while required modules are mocked. Explicitly separate V1 (streaming insert) from V2 capture/repitch workflow.

#### Module 9 — Rhythm Gate

- Host-synced 16-step amplitude/filter gate with 8/16/32 step options as appropriate. Per-step toggles/depth, steps, division, amount, gate envelope, swing and transport restart/continue rules.
- Pattern operation on arbitrary stereo audio with fades at edges, no false claim of repitch/chop reorder. Optional 1-bar/2-bar pattern presets. Editing must function with mouse, trackpad and keyboard.
- **Future extension API:** `CaptureBuffer`, `SliceDetector`, `HostSyncScheduler`—scaffolding only if it does not clutter V1; do not ship unimplemented “Capture” buttons.

#### Module 10 — Level matching, analysis, output

- RMS/peak/LUFS-like metering in musically meaningful windows, per-band spectral balance, stereo correlation, short gain history and output clipping indicators.
- A/B snapshots and a real loudness-match audition mode that compares comparable measurements, adjusts smoothly and avoids endless moving gain.
- Global dry/wet and high-quality bypass; optional final soft clip disabled by default. Avoid hard limiting all samples by default.
- Analyze performs bounded non-destructive suggestions and does not infer separated stems; Apply is a distinct user action. Algorithm should be deterministic and explain which measured values led to suggestions.

### CUSTOM MAC-FIRST GUI — MUST LOOK PREMIUM

Provide a prominent **MAGNETIC DYNAMICS** advanced hardware-style panel with original design language, warm VU operating-level meter, compressor GR LEDs, three-stage signal-flow strip, stepped Timing switch and Flux/Intensity controls. Add a compact magnetic enable/Intensity status control on the main performance screen. Each control must bind to real DSP, support keyboard/trackpad and stay Retina-sharp.

**Art direction:** “**Midnight Copper Studio / Record Lab**,” visually consistent with companion Drum Mix but purpose-built for samples. Dark matte charcoal / graphite panels, subtle warm brushed-metal texture, muted copper and honey-amber accent, restrained cream labels, tiny touches of oxide-teal for audio graphs. Avoid gaudy skeuomorphism, copied plugin artwork, generic JUCE stock widgets, cheap fake perspective and tiny illegible controls. Modern mastering hardware meets carefully designed vintage record studio.

**Window:** default around **1320 x 820 logical points**, resizable, minimum around **1000 x 650** if practical; HiDPI/Retina-safe vector rendering at 2x, adjustable interface scale, responsive panel layout, fine trackpad pointer control. Test against Studio One's floating plugin windows on macOS.

**Top header:** elegant `SAMPLE MIX` wordmark, small `SAMPLE BUS PROCESSOR` subtitle, host BPM and sidechain status, Input/Output metering, preset name + modified marker, A/B, Undo/Redo, Bypass and help. Header labels must be legible on Mac 13–32 inch monitors and monitor scale changes.

**Hero visual (“Crate View”):** visually impressive yet useful **live dual-trace sample analysis**: input/output waveform energy envelopes and subtly lit spectrum overlay, with warm copper post-processing trace and muted silver input trace. Add low-end spectrum strip, stereo correlation meter and grain/colour reduction indicators. Offer frozen snapshot and Before/After modes. GUI refresh ~20–40 Hz, no audio-thread painting, no CPU-heavy redraw when editor hidden. This should be visually polished and not a fake idle animation.

**Main Performance page:** eight custom large, generous rotary knobs arranged in two balanced groups:

`DUST   WARMTH   FILTER   BODY`  `WOBBLE   SPACE   WIDTH   POCKET`

Every knob gets calibrated visual arc, copper value indicator, double-click reset, fine-adjust gesture (Shift), editable numeric value, real unit in advanced view, keyboard accessibility, mouse/trackpad support, tooltip, clear bypass status, automation hook, and **meaningful audible response**. Use perfectly consistent sizes, baselines, spacing and active states. Do not reuse a PNG knob that blurs on Retina.

**Bass Role card:** prominent 3-way `SEPARATE BASS | SAMPLE HAS BASS | FULL` control plus dynamic annotated HPF range and optional Kick Sidechain activity, so it is impossible to accidentally apply bass-removal mode without noticing.

**Advanced tabs:** `TONE | SAMPLER | ANALOGUE | VINYL | DYNAMICS | STEREO | SPACE | RHYTHM | ANALYZE`. Inside `SPACE`, provide separate highly polished `REVERB | DELAY | ROUTING` subviews, with live access to independent wet paths. Use uncluttered module panels with compact graphs, not endless columns of tiny knobs. Each view has independent module bypass, input/output trim where needed, musical descriptions, exact numerical values and clear active processing state.

**Distinctive detailed graphics:**
- Tone: interactive filter/EQ plot with draggable nodes and live before/after spectrum; Hz, Q, dB tooltips.
- Sampler: effective sample-rate / 12-bit quantisation visualization and a small reconstruction-filter plot; these reflect actual DSP state.
- Analog: subtle animated transfer curve/harmonic meter, effective stage order.
- Vinyl: wow/flutter time trace and meaningful noise/damage event display, linked stereo indicator.
- Dynamics: live GR curve and kick sidechain envelope, explicit `NO SIDECHAIN` condition.
- Stereo: goniometer or simplified vectorscope/correlation/low-mono crossover display.
- Space: `REVERB | DELAY | ROUTING` subviews; independent decay-envelope/early-reflection graph, selectable era character, illustrated multi-head tape delay with moving illuminated tap markers, synced BPM/ms timing, per-repeat tone curve, duck/feedback meters and clear topology. A mini effect-sends strip remains on the main page. The graphics must be driven by actual DSP state, not decorative loops.
- Rhythm: clean 16-step editor with per-step levels, sync and smooth envelope visualization.
- Analyze: clear objective readings and source-relative suggested edits, never mysterious “AI magic.”

**Visual design system:** reusable JUCE `LookAndFeel`, `RotaryKnob`, `MacroKnob`, `FilterGraph`, `CrateView`, `SpectrumMeter`, `Goniometer`, `Stepper`, `ModulePanel`, `PresetBrowser`, `A_BBar`, `Tooltips`, `KeyboardFocusRing`, `MiniMeter`, `TransportStatus`. Use properly licensed bundled UI fonts or macOS-safe system fonts; never distribute unlicensed font files. Contrast at least WCAG AA-like for essential text where feasible; not everything can be colour-only. Make hover, selected, bypass and disabled states unambiguous.

**Interaction:** smooth not flashy; all sliders editable via text and keyboard; high precision values on small movements; mouse wheel changes controls only when focused/hovered intentionally; tab navigation; tooltips explain source-dependent caveats. Remember window size and tab in UI state. No perceptible pops or gain jumps from opening a tab or recalling a preset. Aesthetic quality is an explicit acceptance gate; take and inspect actual GUI screenshots on Mac, compare at 1x/2x scaling and iterate.

### PRESET CONTRACT

Ship the **38 factory presets** listed in Part A **plus four new Magnetic Dynamics presets (minimum 42 total)** (not 38 aliases of the same processing). Each has unique saved parameter state, an introductory description, Bass Role assumptions, route order, source recommendations, and signal levels conservative enough to avoid output clipping on typical input. Add filterable tags (`Soul`, `Jazz`, `Piano`, `Vocal`, `12-Bit`, `Tape`, `Mono`, `Bass-Retain`, `Bass-Clear`, `Modern`, `Texture`). Provide User Presets, Save As, Rename, Reset, Favourite, Undo/Redo where feasible, and backward-compatible state-version handling. Host automation IDs must never change casually.

### DSP ENGINEERING CONTRACT

- `prepareToPlay`: allocate max needed per-channel work buffers, oversampling state, reverb/delay buffers, FFT FIFO, sidechain detectors and lookahead; `releaseResources` safe. No `new` or `std::vector::resize` in the callback.
- Stereo bus architecture: define input/output/sidechain layouts explicitly. Handle mono->stereo according to validated host behavior. Denormal handling and NaN/Inf sanitization must be included without masking errors in tests.
- CPU budgets: document *measured* performance on M1 Ultra; target reliable playback at common buffer sizes with the full chain enabled, not a fictional percentage. Include separate quality modes (Eco / Normal / HQ) and a bounded sample rate policy.
- Oversampling: filter and delay compensation; avoid changing reported latency unpredictably during real-time automation. If a parameter switch changes latency, coordinate via supported host restart or keep fixed worst-case delay where practical; no pop on transition.
- Offline deterministic behavior, random seeds, transport reposition and repeatable preset loading; no random states that produce different bounces unintentionally.
- Separation of concerns: DSP algorithms in testable modules with no JUCE GUI dependencies; serialized user state plus independent non-audio UI state.
- C++ code needs clear namespaces, own headers/sources, no ODR violations, tests of memory lifetime and exception safety outside audio callback.
- Parameter smoothing scales must be musical and in seconds, not number-of-blocks. Automation can be block or sample granular as feasible; document limitations.
- Compare dry/wet phase and latency using impulses/sine sweeps; crossovers must not alter bypass unexpectedly.
- Ensure correct VST3 and AU state handling including DAW reopen. Every processing module bypass must truly bypass and be included in serialized state.

### PROJECT STRUCTURE

```
SampleMix/
  CMakeLists.txt
  README.md
  docs/
    ARCHITECTURE.md
    DSP_REFERENCE.md
    PRODUCT_SPEC.md
    PRESETS.md
    TEST_PLAN.md
    MAC_BUILD_AND_INSTALL.md
    USER_GUIDE.md
  src/
    PluginProcessor.h/.cpp
    PluginEditor.h/.cpp
    ParameterLayout.h/.cpp
    StateAndPresets.h/.cpp
    DSP/
      AudioEngine.h/.cpp
      InputOutput.h/.cpp
      ToneFilters.h/.cpp
      BassRole.h/.cpp
      SamplerColor.h/.cpp
      Resampler.h/.cpp
      Quantizer.h/.cpp
      AnalogColor.h/.cpp
      WowFlutter.h/.cpp
      VinylTexture.h/.cpp
      Dynamics.h/.cpp
      StereoImage.h/.cpp
      ReverbEngine.h/.cpp
      EarlyReflections.h/.cpp
      ReverbFDN.h/.cpp
      ReverbSpring.h/.cpp
      ReverbNonlinear.h/.cpp
      DelayEngine.h/.cpp
      TapeMultiHead.h/.cpp
      DelayFeedbackTone.h/.cpp
      EffectsRouting.h/.cpp
      DuckingEnvelope.h/.cpp
      RhythmGate.h/.cpp
      LevelMatching.h/.cpp
      AudioAnalysis.h/.cpp
      DelayCompensation.h/.cpp
    GUI/
      DesignSystem.h/.cpp
      LookAndFeel.h/.cpp
      MacroKnob.h/.cpp
      CrateView.h/.cpp
      EqGraph.h/.cpp
      ModulePanel.h/.cpp
      Metering.h/.cpp
      PresetBrowser.h/.cpp
      Tabs.h/.cpp
  tests/
    UnitDSPTests.cpp
    SignalTests.cpp
    AutomationStateTests.cpp
    RenderComparisonTests.cpp
    RealTimeSafetyTests.cpp
  scripts/
    build_macos_arm64.sh
    install_user_vst3.sh
    validate_mac.sh
  assets/
    [only original/licensed non-font assets]
```

You may refine names/structure, but retain modular, unit-testable DSP and a coherent GUI design system. Do not add unimplemented files merely to inflate apparent completion.

### 1990s RESEARCH GATES BEFORE CODING

1. Classify each historical reference as direct first-person statement, contemporary equipment capability, or proposed engineering technique. Never claim 100% authentic emulation based solely on a marketing article.
2. Implement an ear-first reference bench using self-created, rights-cleared sample patterns (not ripped commercial releases). Compare separate modules at matched RMS/LUFS where meaningful and preserve source tone.
3. Mark plugin sections `Required V1`, `Optional Phase 2`, or `V2 Capture`; do not show inactive controls as shipped features.
4. Confirm the macOS / arm64 toolchain and Studio One 7 host compatibility, and perform GUI screenshot review on a Retina display before accepting the UI.

### INITIAL TASKS — EXECUTE IN ORDER

**Mandatory milestone addition:** after the basic sampler/filter/tone and compression paths, implement the distinct three-stage Magnetic Dynamics module *before calling the product complete*. Do not defer its original hardware-inspired visual interface, timing modes, metering, routing and calibration tests to an unspecified V2.

**Phase 0: Environment and plan.** Inspect actual Apple Mac, Xcode/Clang, CMake, JUCE stable 9 release/tag and existing Studio One. Review the companion Drum Mix visual specification if available. Prepare a brief gap/risks list and initial implementation order. **Then implement.**

**Phase 1: Golden signal path.** Create native arm64 `.vst3`; load with Steinberg test host and Studio One if installed; implement bypass, dry/wet, gain, parameters, reliable state, fixed-size tests. Verify plugin bundle identity and correct stereo sound.

**Phase 2: The core sound.** Implement Bass Role, musical filter/EQ, tape/transformer colour, controlled 12-bit-inspired sampler paths, gentle dynamics and a handful of well-differentiated presets. Listen/render objective test files. This phase alone must already produce believable dark/warm boom-bap samples.

**Phase 3: Movement and utility.** Add wobble, separate vinyl noise, stereo management, optional low-band sidechain, the full 1990s REVERB and DELAY engines from Part A12, then rhythm gate. Make features stable rather than superficially broad.

**Phase 4: Premium GUI.** Implement full custom Retina GUI and all advanced tabs with live meaningful displays, stable control, A/B, preset browser and undo; inspect screenshots and fix scale/contrast/interaction issues. Basic polished GUI should exist earlier, but this phase finishes it. Integrate musical help labels and Bass Role warnings.

**Phase 5: Quality / Mac release.** Automated DSP regression, offline host renders, plugin scanning/restarts, fixed/reported latency, sample rate and block size tests, RAM/CPU profiling, architecture and state checks. Test installation in `~/Library/Audio/Plug-Ins/VST3`, use Steinberg VST3 validator/TestHost. Validate Studio One 7 on Apple Silicon with real stereo samples and companion Drum Mix on a separate drum bus. Document current Mac code-sign/notarisation requirements if distributing. Build universal/AU/Windows later.

### TEST MATRIX — ACCEPTANCE GATES

**Audio correctness**

1. **Identity:** Effect off + matched gain returns dry signal (accounting for reported latency) to a suitably low null error; no unrequested colour/noise.
2. **No NaNs/Inf/DC blowup:** silence, impulses, extreme parameter states, hot inputs and rapidly automated changes.
3. **Filter curves:** quantify cutoff/slope/frequency response at 44.1/48/96 kHz; ensure resonant peak bounded and stable.
4. **Bass modes:** demonstrate distinct processing for a bass-containing loop vs bass-cleared loop. Test against artificial two-tone-plus-kick signal.
5. **Sampler profiles:** spectrum of quantised sine/music differs meaningfully by profile; tests confirm effective rate, bit depth, quantisation noise and alias behaviour. Do not present measurement as verified hardware matching if it is not.
6. **Nonlinear oversampling:** compare generated fold-back distortion with OS off/on for controlled sinusoids and multitone; ensure intended sampler alias remains accessible and not inadvertently removed.
7. **Wow/flutter:** measure low-rate/faster instantaneous frequency variation on test sine, bounded delay, glitch-free modulations.
8. **Compressor:** threshold/ratio/knee and attack/release are measurable; GR recoverable and stereo-linked as selected.
9. **Sidechain:** verified effect when host routes it; silence sidechain must not produce accidental duck; low-band only changes are localized appropriately.
10. **Stereo:** mono button and M/S width predictable, low mono phase-safe, correlation meter reports known test states, mono fold-down checked.
11. **90s REVERB and DELAY engines:** all algorithms render independently and simultaneously, impulse measurements distinguish modes/decay; feedback cannot self-oscillate uncontrollably under normal settings; delay follows host tempo at each supported sample rate; tap and return filters work; wet zero is transparent; change of time/algorithm does not click. Compare parallel/serial routing; verify echo throws, tail bypass, external/source duck, and reverb feedback/energy bounds. See full Part A12 acceptance contract.
12. **Noise:** Off = silent added-noise path; timed events controlled, no giant impulses when opening preset; deterministic offline policy.
13. **Rhythm:** step editing follows musical transport, subdivisions and resets without pops; bypass restores original timing/continuity.
14. **Preset and state:** full parameter values, active tab/window state and versioning where applicable survive save/reload. Compare re-render for deterministic states.
15. **Parameter automation:** scrub all macro and advanced controls while playing; no zipper noise, host-automation ID duplication or stale editor state.
16. **CPU/memory:** profile 44.1/48/96 kHz at buffers 64/128/512 on M1 Ultra; document actual per-instance cost; repeated editor open/close and host playback stop/start memory stable.
17. **Mac Retina UI:** default/min/max window screenshot review, 1x/2x scaling, accessibility of text/knobs, preset browser, host compatibility and correct Mac modifier keys.
18. **Real music tests:** soul loop with bass, Rhodes without bass, sustained strings, sharp horn chop, vocal phrase and sample with embedded drums. Compare in isolation and with Drum Mix + separate bass.

### FINAL DELIVERABLES

- Built native **macOS arm64 `Sample Mix.vst3` bundle** in a documented output folder; installed/tested in the user's per-user VST3 folder when permitted.
- Full compile-ready source and pinned dependencies, CMake build instructions, 26 functional presets, professional native GUI, user guide and one-page quick start.
- Test results and host evidence: actual commands, warnings/failures, benchmark methodology, validated host and Mac version; **never manufacture success**.
- Release checklist for signing/notarizing if the owner wants redistribution; optional AU/Universal/Windows milestones clearly marked future.
- A concise limitations table that distinguishes delivered modules, experimental modules and deferred capture/repitch functionality.
- Final explanation of how each major sonic control changes an actual stereo music sample bus, especially with **Drum Mix** in the same DAW project.

**Absolute acceptance:** If the interface is a generic JUCE window or the only DSP is EQ plus `tanh`, the product is *not complete*. If it only compiles on Windows, the product is *not complete*. If a “Chop” knob merely toggles a visual and cannot be heard, the product is *not complete*. Deliver functional Mac-first engineering with an elegant, credible interface and musically convincing sample processing.

## END MASTER PROMPT

---

# PART C — PRACTICAL MIXING SETTINGS & EXAMPLES

These are **starting recipes for audition**, not universally correct target curves. Levels, cutoff frequencies and gain-reduction values depend on the sample and the rest of the beat.

## C1. Sample bus with external bass and drums

- Select **Separate Bass**.
- Start HPF around 90–130 Hz, moderate 12 dB/oct; increase only if clearly necessary.
- Gently soften LPF to approximately 8–14 kHz if desired, not necessarily 3–5 kHz.
- Sampler colour mild-to-moderate, noise off; tape/transformer low.
- Compression 1.5:1–2:1, typically <2 dB average GR.
- If kick masks sample or vice versa: dynamic low-band kick sidechain 0.5–1.5 dB. Do not default to a strong full-band pump.
- Check combined bass/kick/sample mono compatibility.

## C2. Sample carries its own bassline

- Select **Sample Contains Bass**.
- High-pass gently around 25–45 Hz to remove rumble only.
- Low mono below approx 100–130 Hz if phase compatibility benefits and sound remains natural.
- Optional sidechain low-band duck around 60–140 Hz timed from kick, small depth.
- Avoid a preset that cuts 150 Hz and then tries to “restore” bass with distortion.

## C3. Warm Rhodes and jazzy electric keys

- Bass Role depends on arrangement.
- Gentle 200–400 Hz trim if cloudy, 1–3 kHz subtly shaped for key attack.
- Tape warmer; wow 0–10%; flutter minimal; very short room if dry.
- Narrow width slightly if the keys take too much space; chorus-like stereo wobble only as a deliberate effect.

## C4. Bright piano chop or horn stab

- Moderate high-pass; protect natural attack.
- Dynamic 2–5 kHz band controls spikes before adding saturation.
- Transformer/console slight rather than heavy tape and high loss.
- Short room/plate; no long echo tail that covers snares.

## C5. Dusty loop / cassette texture

- SP-/rack-inspired sampler stage, gentle LPF, controlled alias, little tape compression.
- Surface noise very low, crackle rare; wow subtle.
- Distinguish grit from mere hiss: tone must change even with Noise OFF.
- Level match after added saturation to test character fairly.

## C6. Dark minimal vocal chop

- Mild high-pass based on register, de-ess/presence dynamic band if needed.
- Sampler grain restrained enough to preserve consonants.
- Optional sync echo 1/8 or 1/4, high-pass repeats and low-pass gradually; duck echo return.
- Keep middle channel relatively stable; width on echo rather than always on the dry vocal.

## C7. Full melodic sample with original drums baked in

- Start with Full/Reference, not destructive bass-clear.
- Avoid heavy compression as the source is likely already compressed.
- Evaluate whether source drums clash with Drum Mix; dynamic EQ may manage broad masking, but **cannot separate and delete baked-in drums**.
- If actual removal is required, preprocess externally with a dedicated separation tool; V1 Sample Mix does not promise this.

## C8. Two-processor mixing workflow

```
Drum Mix: kick weight, snare presence, transient body and glue
Sample Mix: bass role, loop colour, movement, dynamics and pocket
Separate Bass: tuning, transient and envelope
Master Mix: tonal and loudness integration only after bus balance
```

Use the pair as complementary processors, not as duplicate lo-fi layers on every bus. If Drum Mix already provides strong crunch, Sample Mix can be warmer and cleaner; if drums are relatively clean, the sample can carry more obvious period-sampler grit.

## C9. 1990s effects quick settings for sample bus

- **Dry boom-bap default:** Short room `0.35–0.55 s`, `5% wet`, reverb HPF `250 Hz`, LPF `7 kHz`, no delay. Start here only if the record source is too dry.
- **Vocal/horn chop with echo:** Dark rack plate `0.7–1.1 s`, 15–30 ms predelay and `5–8% wet`; rack digital or tape 1/8-note echo with 15–25% feedback and `4–8% wet`. Duck return by 1–3 dB during phrases.
- **SPX-style gated stab:** Nonlinear/gated room `0.2–0.45 s`, fast edge, high-passed return; apply to highlighted chops rather than the whole loop.
- **Tape multi-head atmosphere:** Multi-head echo, 1/8 and 1/4-style relative taps, 15–30% feedback, gentle tape saturation, linked wow < subtle threshold, and return width narrower than dry if mono matters.
- **End-of-bar dub throw:** Automate delay **send** for the last vocal/piano phrase, 1/4 beat, 30–50% filtered feedback, taper output; preserve the original dry bus. This is a deliberately creative option, not a compulsory 90s hip-hop default.

---

# PART D — RESEARCH AND REFERENCES

The design intentionally distinguishes **reported equipment specifications**, **documented software capabilities** and **engineering proposals**. The frequency ranges and preset values above are recommendations to trial—not authoritative values taken from any one classic record.

### Classic sampling / boom-bap production

1. **Native Instruments — What is boom bap?** Sample-driven golden-era background and workflows.  
   https://www.native-instruments.com/blogs/blog/what-is-boom-bap
2. **Rossum Electro-Music — 12-Bit Bliss (SP-1200)**. Historical 12-bit linear / 26.04 kHz specification and alias/filter character.  
   https://www.rossum-electro.com/pages/education-sp-1200
3. **MPC60 software manual**. Nonlinear 12-bit / 40 kHz sampled sound specification.  
   https://www.mpc-tutor.com/files/mpc-manual/MPC60_manual_v310.pdf
4. **Ableton Live 12 Manual — Audio Clips, Tempo, and Warping**. Direct repitch, pitch/time separation and tradeoffs.  
   https://www.ableton.com/en/live-manual/12/audio-clips-tempo-and-warping/
5. **Ableton — Warping in Simpler**. CPU/artefact tradeoffs and playback behaviours.  
   https://help.ableton.com/hc/en-us/articles/209072629-Warping-in-Simpler

### Existing plugin techniques / competitive design reference (do not copy UX, graphics or code)

6. **iZotope — Vinyl**. Record wear, dust, mechanical noise and warp as separate attributes.  
   https://www.izotope.com/products/vinyl
7. **XLN Audio — RC-20 Retro Color v2 update**. Multi-module colour, delay feedback processing, oversampling, and loudness match.  
   https://support.xlnaudio.com/hc/en-us/articles/40377279553949-Update-RC-20-Retro-Color-v2
8. **Goodhertz — Wow Control manual**. Distinct pitch-modulation control and tempo-sync approaches.  
   https://goodhertz.com/wow-ctrl/manual/?v=3.7
9. **FabFilter — Saturn 2**. Per-band nonlinear colour, M/S, crossovers, oversampling and modulation.  
   https://www.fabfilter.com/products/saturn-2-multiband-distortion-saturation-plug-in

### Engineering / Mac build and distribution

10. **JUCE — Official CMake AudioPlugin example**. Recommended CMake plugin setup.  
    https://github.com/juce-framework/JUCE/blob/master/examples/CMake/AudioPlugin/CMakeLists.txt
11. **JUCE — CMake API**. Plugin formats including macOS AU, and build setup.  
    https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md
12. **JUCE — Package your app or plugin**. macOS VST3 and AU installation paths.  
    https://juce.com/tutorials/tutorial_app_plugin_packaging/
13. **Steinberg VST3 Developer Portal — API / threading**. Important audio-callback and host threading rules.  
    https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/API%2BDocumentation/Index.html
14. **Steinberg — VST3 Plugin Test Host**. Host validation pathway.  
    https://steinbergmedia.github.io/vst3_dev_portal/pages/What%2Bis%2Bthe%2BVST%2B3%2BSDK/Plug-in%2BTest%2BHost.html
15. **Apple Developer — Notarizing software**. Plugin distribution requirements.  
    https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution
16. **JUCE releases**. Pin and verify the actual suitable JUCE 9 tag before building.  
    https://github.com/juce-framework/JUCE/releases

### Historical reverb, rack effects and delay references

17. **Yamaha SPX90 — 1986 and 1991 reviews**. Period descriptions of Room, Plate, Early Reflections, Gate/Reversed Gate, and Stereo Echo algorithms.  
    https://www.muzines.co.uk/articles/yamaha-spx90/1392  
    https://muzines.benhall.co.uk/articles/hands-on-yamaha-spx90/7549
18. **Alesis MIDIverb II — 1987 review and manual**. Period 16-bit rack processing, programmed reverbs, gated/reverse effects and echo/multi-tap programs.  
    https://www.muzines.benhall.co.uk/articles/alesis-midiverb-ii/2475  
    https://synthfool.com/docs/Alesis/MidiVerb2_Manual.pdf
19. **Lexicon PCM70 — February 1986 review**. Reverb, gated programs, echo and multi-delay with MIDI interactions.  
    https://www.muzines.benhall.co.uk/articles/lexicon-pcm70/11504
20. **Lexicon 480L — UA manual**. Released in 1986; Room/Plate/Ambience/Hall and Twin Delays.  
    https://help.uaudio.com/hc/en-us/articles/33194625601044-Lexicon-480L-Digital-Reverb-and-Effects-Manual
21. **Roland RE-201 — Roland reference**. Multi-head tape delay, variable tape speed and integrated spring reverb, with original hardware predating 1990s.  
    https://www.roland.com/au/products/rc_re-201_space_echo/
22. **Valhalla DSP — VintageVerb algorithms**. Modern DSP reference explaining early/late reverb, algorithm-dependent density, period-inspired converter artifacts and non-linear/gated effects. Use for engineering understanding; do not copy proprietary algorithms.  
    https://valhalladsp.com/2023/02/10/valhallavintageverb-the-modes/

### Verified 1990s production histories and methods (added in revision)

23. **Sound On Sound — Classic Tracks: Cypress Hill, *Insane in the Brain* (1993 recording).** DJ Muggs on SP-1200 speed/alias character and guitar amps; Joe Nicolo on console/multitrack, low-mid EQ, EMT 140 / Yamaha REV-7 / Prime Time II used sparingly.  
    https://www.soundonsound.com/techniques/classic-tracks-cypress-hill-insane-brain
24. **Mix — Classic Tracks: A Tribe Called Quest, *Can I Kick It?*.** Bob Power describing multitrack and sample EQ/filtering; note the 100-ms synchronization delay was tracking alignment, not audible delay effect.  
    https://www.mixonline.com/recording/classic-tracks/classic-tracks-tribe-called-quest-can-i-kick-it-429686
25. **Pete Rock, period SP-1200 workflow / filtering (producer interview and documentary reference).**  
    https://applink.reverb.com/uk/news/video-the-enduring-appeal-of-the-e-mu-sp-1200  
    https://theboombapaddicts.blogspot.com/2009/11/dope-pete-rock-interview.html?m=0
26. **Large Professor first-person interview: bass extraction by low-pass filtering, learned from Pete Rock.**  
    https://www.weaa.org/2015-08-20/large-professor-part-2-i-really-live-through-this-music
27. **Sound On Sound DJ Premier 2007 interview details, gear citation summary.** Sample in S950, trigger via MPC60.  
    https://truerecs.com/guides/dj-premier-gear
28. **MusicTech / Tape Op RZA retrospective.** Ensoniq ASR-10 workflows, pitch and song arrangement.  
    https://musictech.com/news/music/rza-on-wu-tang-clan-production-style/
29. **Music Technology January 1993 ASR-10 review.** Built-in DP/4-derived effects, reverb/delay/chorus dynamics.  
    https://www.muzines.benhall.co.uk/articles/ensoniq-asr-10/2397?theme=1
30. **Pitchfork / J Dilla 1990s rhythm history.** MIDI/pad-level swing and independent offsets, not an audio-bus effect.  
    https://pitchfork.com/features/article/the-obscure-j-dilla-beat-tape-that-changed-music-forever/
31. **Yamaha official SPX90 archive and 1986 technical review.** Rack programme taxonomy, early reflections and stereo echo.  
    https://www.yamaha.com/en/about/experience/innovation-road/collection/detail/8006/  
    https://www.muzines.co.uk/articles/yamaha-spx90/1392

### Final product differentiator

**Drum Mix = punch, weight and kit cohesion. Sample Mix = musical character, filtered-record bass layering, true sampler-inspired sound, re-amp grit, ASR/rack-era modulation, dynamic placement, dry-first 90s reverb and delay, and texture.** A premium, Mac-native paired workflow can yield authentic-feeling sample-based hip-hop without confusing record noise with musical warmth or claiming that a stereo effect can separate and rearrange unknown instruments.


---

# ANNEX C — BASS MIX: COMPLETE ORIGINAL SPECIFICATION

**Preserved source:** `Bass_Mix_1990s_Boom_Bap_Bass_VST3_Development_Prompt.md`  
**SHA-256 of original UTF-8 text:** `106023f1fe8694c3f0d9403064770a33ebcae31a6eea0608923a063bd63f29e3`  
**Source text begins below, unchanged.**

# BASS MIX
## 1990s Boom-Bap Bass — Historical Research, Sonic Design, Mac-First VST3 Product Specification, DSP Plan and Build Prompt

**Date:** 11 November 2026  
**Product:** **Bass Mix**  
**Family:** **Drum Mix** (drum bus) + **Sample Mix** (melodic sample/chops bus) + **Bass Mix** (bass track/bus)  
**Primary deliverable:** A **working stereo/mono VST3 AUDIO EFFECT** that transforms an *existing* bass recording, sampled bassline, instrument or synth into convincing 1990s boom-bap bass.  
**Primary platform:** Native macOS Apple Silicon (arm64), including M1 Ultra Mac Studio, tested in **Studio One 7**.  
**Secondary:** macOS Universal 2, optional AU, then Windows 11 x64.  
**Implementation:** C++20, CMake, Xcode/Apple Clang, JUCE **9.0.5** pinned and verified; JUCE-compatible native, Retina-ready, GPU-independent UI.  
**Style:** Premium dark-graphite, muted brushed metal, warm copper, restrained cream typography; coordinated with Drum Mix and Sample Mix.  
**Important product split:** An effect does not create a missing bass melody from silence. A **separate MIDI bass instrument** using shared DSP may follow in Phase 2; it must use a different plugin category and real MIDI note-generation/playback handling, not pretend that an audio effect can infer an intended bassline. This proposal covers the full roadmap but prioritises the effect that works on your existing bass track.

---

# 1. EXECUTIVE PRODUCT BRIEF

**Product promise:** Make 21st-century bass sounds, dry DI bass guitar, vintage sampled bass, upright bass, minimal synth bass and sampled loops feel like **deep, warm, rounded, musical, slightly dusty 1990s hip-hop low end**—without merely adding sub-bass, obliterating the transient, or masking the kick.

**The sound is not a single processing recipe.** Historically, classic boom-bap bass often arose from (1) *filtering* a bassline out of an old record, (2) *resampling and pitching* a sample through early digital hardware, (3) *playing* live upright or electric bass, (4) using a relatively simple synth or sampled note, and (5) mixing that bass against heavy kicks with fewer competing musical elements. Tape/console harmonics, recorded-source noise and analog filters could become part of the result. Modern sub-dominant 808 trap bass is **not** the default target.

**V1 must offer distinct musical voicings** rather than one '90s' setting:

- **Filtered Vinyl** — thick and rounded extracted-from-record bass.
- **Jazz Upright** — natural low-mid wood, rounded finger attack, controlled bloom.
- **Soul Electric** — smooth, slightly compressed electric bass with audible fingers/string and amp.
- **Grimy Sampler** — deliberately constrained 12-bit-style bandwidth, sampled low-mid heft.
- **Dusty Underground** — dark, moderately dirty low end under hard drums.
- **Smooth Golden Era** — open but warm bass, restrained saturation, organic dynamics.
- **Minimal Sine/Synth** — single-line low notes with controlled octave harmonics, not a modern huge 808.

## 1.1 What 'bass bass' should mean sonically

1. **A fundamental that feels solid rather than bloated.** Bass has musical notes and evolving envelopes; a continuous 50 Hz boost is not an authentic production approach.
2. **Second and third harmonics** that communicate pitch on smaller speakers and help it remain present under samples and vocals.
3. **A rounded or softened note attack** relative to a modern hard synth, while retaining enough rhythm to dance with kick/snare.
4. **A short-to-medium musical decay** determined by the source and the groove. Many bass notes should stop before they swamp the following kick; sustained bass is appropriate when deliberately arranged.
5. **Focused midbass**, frequently more perceptually important than very deep sub: ear-recognisable tone around the low mids and some upper harmonics.
6. **Mostly mono, phase-stable fundamentals**, with stereo character restricted to the upper part of the bass when intentionally enabled.
7. **Characteristic grit used judiciously**: SP-inspired resampling, rounded analog preamp/tape drive, vintage low-pass tone, not mandatory extreme bitcrushing.
8. **Positive relationships with the kick** via level, arrangement, frequency distribution and only optional moderate sidechain ducking.

These are perceptual goals and context-dependent starting points, not universal properties of every 1990s hip-hop record.

---

# 2. HISTORICAL RESEARCH — WHAT PRODUCERS ACTUALLY DID

## 2.1 Filtered vinyl bass: the essential production trick

Pete Rock described *both* using filtered basslines from records and making his own basslines. Large Professor identified Pete Rock's filtering trick as a major influential technique that allowed producers to 'get the bass out of a record'. Hank Shocklee described exploiting the SP-1200's filtered output to isolate much of a sample's bass. These are unusually good primary/first-person references for the proposed sound, and they make a **musical low-pass/filter engine the product's most important distinguishing feature**.

**Engineering translation:**

- Build a 2-pole/4-pole low-pass filter with drive, cutoff, resonance, envelope movement, input-gain calibration and selectable 12/24 dB/oct slope.
- Supply a distinctive **Record Bass** profile with low-pass warmth, moderate resonant bump, high-frequency attenuation, optional mono conversion and a careful output trim.
- Where appropriate, support a period-inspired 12-bit sampler stage and tape/preamp colour *before* or *after* the filter.
- Do not claim that low-pass filtering cleanly extracts just bass from an arbitrary full song. Kicks, pianos, and other low-frequency instruments overlap and will remain.
- Add a per-preset explanation: 'Works best when input is already a bassline, or when the loop contains a distinct low-register bass phrase.'

**Historical sources:**
- Pete Rock interview: https://theboombapaddicts.blogspot.com/2009/11/dope-pete-rock-interview.html
- Large Professor: https://www.weaa.org/2015-08-20/large-professor-part-2-i-really-live-through-this-music
- Hank Shocklee on the SP-1200 technique (Reverb reporting): https://applink.reverb.com/uk/news/video-the-enduring-appeal-of-the-e-mu-sp-1200

## 2.2 A Tribe Called Quest / Bob Power: musical bottom, not indiscriminate sub

Bob Power said the low end was a clear sonic focus of **The Low End Theory**; the team built basslines in imaginative ways from existing records. The album also features Ron Carter's real upright bass on **'Verses from the Abstract'**. Bass can therefore be *sampled, recombined, or played*, and the plugin must not make all input sound like one synthesized sine wave.

**Engineering translation:**

- Preserve pitch, note starts, natural pluck and performance dynamics for upright/electric sources.
- Separate **warmth** (broad harmonic/dynamic character) from **sub level** (actual low-frequency energy).
- Include two distinct compressor modes: **Smooth Levelling** and **Character/Attack**.
- For upright, use lower harmonic density, selective control of 150–350 Hz boom, gentle note levelling and optional band-limited ambience above the sub range.
- For a filtered sample, permit greater high-frequency attenuation and stronger midbass colour.

Sources:
- Bob Power interview: https://daily.redbullmusicacademy.com/2014/07/bob-power-interview/
- Low End Theory oral history: https://ambrosiaforheads.com/2016/09/a-tribe-called-quest-low-end-theory-making-the-album-interview/
- Ron Carter discussion: https://www.kqed.org/arts/10137113/ron-carter-and-the-low-end-theory

## 2.3 SP-1200 character is *more* than bit depth

Rossum's authoritative SP-1200 documentation states **12-bit linear** / **26.04 kHz**, with pitch-rate behavior, distinct analog filtering and aliasing/imaging artifacts. A plug-in that inserts a bitcrusher alone cannot faithfully reproduce these interactions.

**Engineering translation:**

- Separate a **Sampler Texture** engine: reconstruction/pre-filter, bit-depth quantization, resampling, controlled alias/imaging, optional analog-output filtering and level calibration.
- Offer **Filtered Output** and **Raw Output** character variants where useful. This is an *inspired* model unless compared against actual hardware recordings.
- Avoid fake standalone 'sampler pitch' in a live insert: slowing playback without accumulating latency or reading from a captured buffer is impossible for continuous audio in the same way as a sampler. A proper **capture/repitch module** is a future explicit feature.
- Use period-style artifacts in the sampler module while oversampling the unrelated analog-saturation modules to suppress unwanted modern digital aliasing.

Source: https://www.rossum-electro.com/products/sp-1200

## 2.4 1990s bass was *not* one instrument

Depending on producer and source material, the line came from jazz upright, funk/soul electric bass, filtered records, sample one-shots, or a simpler synth. A modern example from Native Instruments demonstrates bass one-shots with compression and sampler character; Sound On Sound's bass-mixing guidance addresses electric, acoustic and synth bass separately.

**Engineering translation:** provide input **Source Type** profiles:

| Source profile | Default treatment | Preserve | Watch out for |
|---|---|---|---|
| Filtered record | Dynamic/broad filter, sampler/console character | Source phrasing, harmonic root | source noise, embedded kick, phase |
| Electric DI bass | Tube/transformer-like colour, amp/cab option, compression | Finger transient, string buzz | overdriven 1–3 kHz growl |
| Upright bass | Natural pluck, level control, optional very subtle body | Wood resonance and timing | excessive 200–350 Hz resonance |
| Sampled bass one-shot | Sampler conversion, low-pass tone, note shaping | Melodic timing | crackling quantization at low signal |
| Analog/sub synth bass | Mild harmonics, sub restraint, envelope shaping | Tonal stability and smooth fundamentals | low-frequency DC/phase, fake note doubling |
| Rendered bass bus | Broad shaping, conservative dynamics | Existing blend and phase relationships | pretending to separate notes or sources |

## 2.5 What the plugin should *not* market as authentic

- A giant distorted, long-gliding modern trap 808 as the default for 1991–1995 East Coast boom-bap.
- A mandatory 25–40 Hz boost to create 'old-school depth' regardless of the note's fundamental.
- A single 'vintage' knob that adds generic white noise, a severe low-pass and `tanh` saturation with no model-specific behavior.
- Random vinyl crackle on all bass notes, especially when it would add unwanted low-frequency clicks to a mix.
- A fake 'auto kick alignment' feature without access to the kick signal.
- Claims of exact SP-1200, S950, console, transformer or named artist emulation without calibration against measured reference hardware.
- Automatic note-generation from arbitrary polyphonic sample buses. Pitch detection cannot reliably infer a bassline hidden in a whole recording.

---

# 3. DEEP AUDIO ANALYSIS: PHYSICS, HARMONICS AND MIXING

## 3.1 Fundamentals and why low end gets crowded

Reference fundamentals: E1 ≈ **41.2 Hz** (low E on a standard four-string electric bass); B0 ≈ **30.9 Hz** (five-string low B). Typical kick impact may occupy a similar region to a bass note. The exact spectrum varies by source and tuning, and its harmonic structure is often more important than the pure fundamental.

| Range | Perceptual role | Typical plugin task | Possible failure |
|---|---|---|---|
| ~20–35 Hz | Rumble/lowest extended fundamentals | Optional high-pass or protective sub trim | Cutting a legitimate low-B note |
| ~35–70 Hz | Deep note fundamental / kick crossover | Stabilise note level, careful EQ | A giant monotone sub hump |
| ~70–120 Hz | Fundamental/second harmonic, perceived weight | Musical balance, kick carve | Boom, headroom waste |
| ~120–250 Hz | Warmth, body, many upper bass harmonics | Gentle broad shaping, tape-like presence | Mud / sampled-record overlap |
| ~250–500 Hz | Character / wood / growl / boxiness | Dynamic EQ or subtle saturation | Thinness if broadly removed |
| ~500 Hz–1.5 kHz | Finger/pluck/pitch audibility on phones | Frequency-selective harmonics | Mud or nasal tone |
| >1.5 kHz | Attack, fret/click, amp noise | Optional low-pass and de-noise | Unnatural pristine attack or excessive grit |

**Do not design fixed boost points as the whole product.** Tone changes based on harmonic note and relationship to kick. An A1, for example, should not be forced to the same resonant treatment as E1.

## 3.2 'Bigger bass' through harmonics rather than enormous sub

A harmonic generator can add octave/high-order tonal content (2f0, 3f0, ...) so that bass is intelligible on headphones or compact speakers lacking fundamental output. The increased audibility should be measured with **level-matched output** and should not substantially increase low-frequency peak demands.

**Implementation strategy:**

1. Split into **Foundation Band** (~20–120 Hz, source-dependent) and **Character Band** (~120 Hz–3 kHz), with coherent recombination.
2. For harmonic enhancement, filter the chosen low/mid input, process through level-conditioned soft nonlinearities, apply **post-saturation HPF/bandpass** to the enhancement path, and recombine at controlled level.
3. Offer **Tube Round**, **Transformer Thick**, **Tape Dense**, **Console Push**, plus a subtle **Even Harmonics** mode, each with different transfer/asymmetry, frequency shaping and dynamics.
4. Calibrate RMS and peak gain and compensate automatically; provide a max-harmonic-energy safety setting.
5. Sweep 30 Hz–1 kHz tones to check harmonic curves, IMD and aliasing. High-quality oversampling for nonlinear analog-style models.
6. On stereo signals, process mids/low frequencies coherently rather than decorrelating bass channels.

**Do not create a synthetic sub oscillator by frequency-dividing arbitrary polyphonic samples.** An optional tracked sub generator needs clear monophonic, stable-pitch detection, confidence gating, onset/silence logic, note-stability hysteresis, phase handling and manual disable. It should be **off by default** in V1.

Sound On Sound explains harmonic enhancement and the role of midrange for small-speaker bass translation: https://www.soundonsound.com/techniques/mixing-bass

## 3.3 Attack, envelope and decay

- **Attack:** A rounded bass note often has a controlled initial edge, but the kick-driven groove still depends on timing. Keep some pluck articulation.
- **Body:** The core of the note should be consistent; if the source is quiet, parallel harmonics/level compression can lift it.
- **Decay:** Bassline clarity often improves when note tails are controlled rather than infinitely sustained.
- **Release:** Avoid clicks on fast gating, note changes and bypass. Favor musical transitions.

Build a **Bass Envelope** stage with three macro controls:

1. **Pluck** — 0–100, increases/decreases attack energy above a programmable crossover while minimally affecting the fundamental.
2. **Body** — level-dependent parallel low-mid density and RMS levelling, not just EQ boost.
3. **Tight** — shortens long low-frequency tails with a frequency-selective release shaper and anti-chatter hysteresis; does not rewrite musical note endings or pitch.

Offer transient-sensitive control as a moderate enhancement; it will be less precise on long legato basslines or fully mixed loops. Expose an **Input Type** hint so detectors can use appropriate attack/release time constants.

## 3.4 Compression that respects the pitch

The compressor must work on slowly oscillating bass notes without adding excessive cycle-by-cycle distortion. Offer a **Smooth Leveller** as the default (RMS-like detection, soft knee, careful attack/release) and **Punch/Character** as a second option.

**Suggested starting points, not historical measured presets:**

| Parameter | Gentle jazzy bass | Heavier electric/sampled bass |
|---|---:|---:|
| Ratio | 2:1–3:1 | 3:1–5:1 |
| Attack | 15–40 ms | 10–30 ms |
| Release | 90–240 ms | 70–180 ms |
| Gain reduction on typical peaks | 1–3 dB | 2–5 dB |
| Detector | RMS-leaning | blended RMS/peak |
| Parallel | 0–20% | 10–35% |

Implement actual smoothed detector envelopes, stereo-linked behavior, lookahead only where justified, knee and makeup calculations, sample-accurate parameter changes, gain-reduction meter, and CPU/latency budget.

Add a **low-band stabiliser** (dynamic EQ or multiband compression) for note-to-note variations without overcompressing the audible pluck. User decides crossover and threshold. No arbitrary AI note balancing without reliable analysis. Ensure all-dry sum/phase, exact bypass and latency reporting.

Reference: https://www.soundonsound.com/techniques/mixing-bass

## 3.5 Kick vs bass — a primary design feature

Bass that sounds massive in isolation can collapse the moment a kick enters. The key is division of low-frequency space, **not universal sidechain pumping**.

Provide three mutually exclusive **Kick Relationship** modes:

**A. Natural (default):** no external ducking; use EQ and arrangement. Historical-style when the bassline already leaves rhythmic space for the kick.

**B. Duck Low Band:** external kick sidechain triggers ~0–4 dB reduction in a user-selectable low-frequency band (e.g., 40–120 Hz), with ~1–20 ms attack and ~60–250 ms release as starting ranges. Preserve most bass character/upper harmonics. Threshold, detector filtering, max GR, hold, and a clear meter are mandatory.

**C. Dynamic Frequency Carve:** sidechain triggers a broad dynamic bell/shelf at a selectable frequency, with adjustable Q and safe attenuation limits (e.g., -0 to -6 dB) rather than moving the whole bass level.

**Sidechain plumbing:** Accept an *optional* external stereo/mono sidechain from the kick using JUCE additional input bus and VST3-compatible bus layout. Explicitly test in Studio One 7. If no external kick exists, **do not claim to know precisely when the kick hits**; show 'No kick sidechain' and fall back to Natural, optionally an internal level detector labelled 'Internal' rather than 'Kick'.

**Optional future:** For communicating Drum Mix and Bass Mix (cross-instance or shared bus), do not create hidden fragile communication in V1. External DAW sidechain routing is deterministic and sufficient.

Sources:
- iZotope on masking and dynamic EQ: https://www.izotope.com/en/learn/what-is-frequency-masking
- iZotope sidechained low-band: https://www.izotope.com/community/blog/choosing-the-right-compressor
- Sound On Sound mixing bass: https://www.soundonsound.com/techniques/mixing-bass

## 3.6 Mono, phase and stereo

Bass is usually most reliable when its bottom is mono or phase-coherent. Offer **Mono Foundation** with adjustable frequency (e.g., 60–180 Hz) and a high-band **Width** knob that never forces stereo at low frequencies.

Implement mid/side filtering so the side channel's low end is reduced. Ensure no dramatic bass level change when collapsed to mono; test correlation and sum/difference. Do not unconditionally hard-mono an entire bass bus when it contains useful upper stereo information.

Avoid chorus, reverb and stereo echo in the foundation band. If an ambience option exists, filter its return aggressively above the bass fundamental and let it remain off by default.

## 3.7 Saturation ordering matters

Different routings should be tested:

- **Filter → Sampler → Tube/Transformer → Compressor → Output** for vintage warmed sample.
- **DI EQ → Amp/Cab → Leveller → Tape** for live electric bass.
- **Sub trim → Harmonic enhancement → Tonal low-pass → Limiter** for minimal synth.
- **Input → Resonant filter → Compression → Parallel mid harmonics** for record-derived bass.

A **two-way switch** is enough for V1: Character **before** or **after** compression. Advanced customizable drag/drop ordering is useful later but can complicate preset compatibility, latency and UI.

---

# 4. DSP ENGINE SPECIFICATION

## 4.1 Input, calibration and meters

- Audio input: mono→mono and stereo→stereo; safe handling of host stereo bus layout, bypass and silent input.
- Input trim: -24 to +24 dB; level-dependent stages operate relative to chosen input calibration.
- Automatic analysis of true peak, RMS/short-window energy, dynamic range/crest factor, stereo correlation and broad band-energy ratio. Display **descriptive measurements**, not subjective musical truth.
- Smoothed meters and robust denormal/NaN/inf protection.
- Internal headroom where appropriate; no clipping except where intentional and explicitly level-controlled.
- Output trim -24 to +18 dB, true-peak monitoring, optional oversampled protective soft clip (off or unobtrusive by default).
- Global bypass must be click-free, preserve latency/automation behavior and avoid applying hidden coloration at '0'.
- Level-match A/B estimates processed and dry loudness on a suitable rolling window. On sparse material, RMS windows can be misleading: warn/offer manual adjust rather than making aggressive gain jumps.

## 4.2 Character EQ and resonant low-pass

Implement a dedicated **Low-Register Tone EQ**:

- Rumble HPF: 15–65 Hz, 6/12/18/24 dB/oct; default 22–30 Hz according to source.
- Fundamental shelf: 35–120 Hz, ±9 dB, with broad Q; default near neutral.
- Body bell: 90–350 Hz, ±9 dB, Q 0.3–2.0.
- Mud bell: 180–650 Hz, ±9 dB, Q 0.3–3.0.
- Definition/character bell: 500 Hz–2.5 kHz, ±9 dB.
- High roll-off: 500 Hz–16 kHz with selectable smooth slopes (12/24 dB/oct), safe resonance, optional drive.
- Filter modulation: **Envelope Follow** with variable sensitivity and smoothing; stable with host automation.

**Musical feature:** The **Record Filter** should be its own colourful mode, not equal to a basic LPF set to 200 Hz. Introduce the source's pre-filter drive, resonant transfer, output compensation and optional slow modulation. Never hard-wire exaggerated self-oscillation. A 70–300 Hz high-resonance sweep can overpower the mix—enforce limits.

**Filter implementations:** stable TPT SVF for animated sections, a well-characterized ladder-inspired nonlinear low-pass for colour (model-informed rather than named copy), coefficient interpolation, DC-blocking and anti-zipper smoothing. Validate numerical stability at 44.1–192 kHz sample rates.

## 4.3 Harmonic Colour engine

Four calibrated modes:

1. **Tube Round:** asymmetrical but restrained wave shaping (even/odd harmonics), optional sag-like envelope dependence.
2. **Transformer Thick:** frequency-dependent saturation and modest low-mid density; avoid phase/excessive bass boost.
3. **Tape Dense:** hysteresis-inspired dynamics approximation or stable saturator with tunable soft knee, low-frequency head bump as separate controllable EQ, and gentle top roll-off. Don't claim physical tape hysteresis without modelling it.
4. **Console Push:** gentle near-symmetric drive, subtle band shaping, low noise. Unlike Tape, prioritize transients.

Controls: **Drive** (0–100), **Bias/Asymmetry**, **Tone** (±), **Low Protection** (0–100), **Mix** (0–100), plus explicit **Oversampling** Off/2×/4×/8× (quality/latency/CPU policy). Add filter on the harmonic return so it helps audibility without adding endless sub-harmonics.

Do not derive all four modes from the same waveshaper with only different pre-gain. Use nonlinearities with measured distinct harmonic/IMD responses and level calibration.

## 4.4 Sampler Colour engine

Models:

- **Clean/Off**.
- **SP-Inspired Filtered** — 12-bit-style quantisation, ~26.04 kHz reference rate, output LPF; configurable artifact amount.
- **SP-Inspired Raw** — more conversion edge; no guaranteed exact emulation.
- **S950-Inspired Warm** — variable-bandwidth sampling feel plus low-pass; do not assign unsupported exact clock/analog specifications without source verification.
- **Neutral Vintage Digital** — 12-bit/16-bit controllable conversion, carefully managed noise/dither.

Controls: **Age/Amount**, **Bandwidth**, **Drive**, **Output Filter**, **Aliasing Colour**, **Mix**. Distinguish sample-and-hold/downsampling, quantization, pre-filter, output filter and resampling. No sharp quantizer discontinuities at silence if dither/noise smoothing is enabled; let users turn off added noise.

**Important:** Stages must be coherent on mixed mono/stereo bass, with independent `wet` blend and accurate latency alignment. DSP must not invent 'pitch change' without actually doing capture or resampling.

## 4.5 Envelope and dynamics engine

- **Pluck** ±100 perceptual shift; selective initial transient shaping with detection window 2–100 ms.
- **Body** 0–100, controlled parallel level, not a gain-only macro.
- **Tight** 0–100, release-envelope shaping 50–600 ms depending on detection and source.
- Compressor threshold -48 to +12 dBFS, ratio 1–8:1, attack 1–100 ms, release 30–1000 ms + Auto, soft knee, wet/dry mix and GR monitoring.
- RMS detector/window optional, feed-forward first; no audible distortion from attack/release artifacts on test low sine waves at typical defaults.
- Low-band stabilizer with tunable crossover 50–250 Hz, ratio 1–8, dynamics meter. Plan parallel phase routing carefully.

## 4.6 Kick-space external sidechain

- Sidechain buses (mono or stereo as host allows); safe disabled/no-sidechain state.
- Frequency detector band e.g. HPF 25–100 Hz and LPF 80–250 Hz, settable.
- **Low Duck** and **Dynamic Carve**, selectable; independent attack/release, hold, max reduction, threshold and hard bypass.
- Trigger indications separated from actual audio; GUI must not show fictitious kick events when sidechain absent.
- Avoid release movement that follows every bass audio cycle. Event timings based on detector envelope and smoothing.
- Test kick simultaneously with held E1, A1, C2, changing kick timbre, syncopated and displaced hits.

## 4.7 Clean sub, deep bass and optional sub generator

V1 **Low Foundation**: controlled low-shelf/low-band limiter, HPF, mono-safe filtering and harmonic enhancement. Do **not** add a pure 30 Hz wave for 'boom-bap'.

V2 **Tracked Sub**: only for monophonic bass sources that meet a confidence threshold. Pitch tracker using autocorrelation/YIN-like method or robust alternative; attack-gated onsets, harmonic check, silence gate, octave-error mitigation, pitch smoothing, legato handling, note-boundary reset, phase-aware oscillator blending and diagnostic uncertainty flag. This feature must default off. Test polyphonic/dirty loops: confidently decline to track instead of producing wrong sub notes. Alternatively, achieve superior reliability through a dedicated MIDI instrument.

## 4.8 Optional amp and cabinet module

A bass guitar-derived source can benefit from cabinet filtering and light drive; synth and filtered-record sources should bypass amp by default.

**Modes:** DI Warm, Small Vintage Amp, Tape DI, Thick Cab. **Parameters:** preamp drive, low cut, cabinet colour, wet/dry, mic/DI blend as spectral models rather than claiming exact impulse responses from copyrighted hardware. If using real IRs, document licences and include only rights-cleared impulse responses. Maintain bottom-end phase and avoid excessively narrow resonance.

## 4.9 Noise, vinyl and ambience policy

Authentic captured samples already contain recording noise. **Do not default to added crackle or hiss** on a bass channel. Low-frequency clicks consume headroom and can resemble kicks. Provide a hidden/advanced **Source Dust** with band-limited texture, optional, almost inaudible by default, seeded deterministic automation if required.

No full-band reverb/delay as a core bass effect—Sample Mix already handles those. If present, a restrained **Upper Harmonic Room** sends only above ~200–350 Hz, returns with a steep HPF, and defaults off.

---

# 5. USER EXPERIENCE: PREMIUM MAC-FIRST UI

## 5.1 Visual design system

Brand the trio coherently as **Midnight Copper Studio**:

- Background: deep graphite / near-black `#14171B`, raised panels `#20242A`, restrained borders `#363C43`.
- Copper accent: warm metallic `#C78C55` with brighter hovered states and minimal glow; avoid all-orange controls.
- Primary type: cream/off-white `#E9E5DB`; secondary warm grey `#989EA5`.
- Green/cyan used sparingly to show valid signal/sidechain, amber for clipping warnings, not random decorative colour.
- Physical inspiration: vintage high-end studio hardware **translated into a modern clear Mac interface**, not photorealistic fake gear or 100 tiny skeuomorphic screws.
- Retina vector knobs, 60 Hz animation only where useful, high contrast, 125–200% UI scaling, keyboard navigation, cursor-readable numeric entry, right-click reset, shift-fine adjustments, tooltips, undo/redo for presets where feasible.
- Smooth resize: e.g. initial 1200×720, min 1000×650; main controls remain accessible on normal laptop screens. Adapt to host HiDPI scaling, do not depend on the Mac's GPU rendering API.

## 5.2 Front page concept

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ BASS MIX   Golden Era Low End       [Preset ▼]  [Input Type ▼]    A/B  BYPASS│
├──────────────────────────────────────────────────────────────────────────────┤
│    INPUT        SPECTRAL FOUNDATION / HARMONIC DISPLAY           OUTPUT      │
│   ▥▥▥▥       [20]——[50]——[100]——[250]——[1k]——[5k]          ▥▥▥▥      │
│              Real-time low-frequency visual / note energy / GR             │
├──────────────────────────────────────────────────────────────────────────────┤
│   WEIGHT         WARMTH          THUMP           TIGHT          GRIT          │
│     ◉              ◉              ◉               ◉             ◉          │
│                                                                              │
│    BODY           PLUCK          FILTER          KICK SPACE      BLEND        │
│     ◉              ◉              ◉               ◉             ◉          │
├──────────────────────────────────────────────────────────────────────────────┤
│  [TONE]    [SAMPLER]   [HARMONICS]   [DYNAMICS]  [KICK / SIDECHAIN]  [SETUP]  │
│  SP Filtered / Smooth Leveller / Kick Natural      INPUT dB  GR dB  OUT dB  │
└──────────────────────────────────────────────────────────────────────────────┘
```

Primary macro controls (all functional, clear neutral positions):

| Macro | Behaviour, not mere label |
|---|---|
| **Weight** | Musical low-band body with level guardrails and mono-low protection |
| **Warmth** | Harmonic + low-mid contour, not simply more sub |
| **Thump** | Controlled onsets / dynamic punch in the bass fundamental band |
| **Tight** | Selectively shortens bass sustain/tail; envelope-safe |
| **Grit** | Sampler/analog character amount, independently gain-compensated |
| **Body** | 100–350 Hz density with parallel levelling |
| **Pluck** | Attack/finger definition, independent from low sine component |
| **Filter** | Record-source LPF cut-off and resonant character, with audible sweep |
| **Kick Space** | Low duck/dynamic carve amount; disabled if no sidechain |
| **Blend** | Overall wet/dry, sample-aligned and level-safe |

On every control, implement true parameter attachment and interpolation. No animated fake controls, generic UI placeholders or inactive selectors.

## 5.3 Visualization

- Main **Sub/Harmonic Spectrum:** low-resolution low-latency FFT with octave/frequency tick marks, pre/post selectable; clearly mark 30–120 Hz and 120–500 Hz zones.
- **Rolling bass level envelope:** source and processed view with a separate attack/body graph. Not a fake oscillator illustration.
- **GR trace:** 1–5 seconds of gain reduction, adjustable smoothing. In sidechain mode annotate actual kick detector hits.
- **Mono correlation meter:** help detect lost/subtracted bass upon mono summing.
- **Kick conflict monitor:** when sidechain connected, overlay bass vs kick energy distributions in the selected low band; **descriptive correlation**, not an inaccurate AI perfect-stem visual.
- **Sub-check icon:** indicator for excessive energy below user-selected threshold and accumulated peaks, with tooltip 'excessive relative to current calibrated input', not genre-absolute claims.
- GPU/CPU rate cap and background throttling: visuals never block the audio thread.

## 5.4 Preset handling

- Browser with categories: **FILTERED**, **JAZZ**, **SOUL**, **GRIT**, **SYNTH**, **MIX**, **SPECIAL**.
- Audition one click, preview descriptions, starred favorites, A/B, next/prev, preset loading with smoothing, user save/import/export, session recall.
- **Source-aware preset warnings:** Do not claim Upright Jazz will synthesise upright bass from a pure sine; it colours actual source audio.
- Each preset has an approximate input calibration hint. Presets must default to safe output and be level checked.

## 5.5 At least 30 factory presets

1. 1991 Filtered Record Bass
2. Pete-Style Filtered Low End (inspired, not emulation/endorsement)
3. Deep Soul Vinyl
4. 45-to-33 Sample Weight (tonal approximation; no fake time change)
5. Dusty 12-bit Bass
6. SP-Style Filtered Output
7. SP-Style Raw Bass
8. S950-Inspired Warm Filter
9. Golden Era Mono Foundation
10. Jazz Upright Soft Pluck
11. Jazz Upright Heavy Wood
12. Jazz Club Low End
13. Smooth Electric Fingers
14. Round Flatwound Bass
15. Dirty Electric DI
16. Vintage Small Cab
17. Tube DI Roundness
18. Transformer Low-Mid Lift
19. Tape Thick & Gentle
20. Tape Saturated Crate
21. Hard Underground Bass
22. Dark Basement Groove
23. Minimal Sine Support
24. Soft Triangle Sub
25. Vintage Mono Synth
26. Subtle Analog Growl
27. Low-End Kick Pocket
28. Clean Kick Carve
29. Long Note Stabilizer
30. Short Punch Bass
31. Phone Speaker Harmonics
32. Smooth Jazz Breaks
33. Late-90s Warm Sample
34. Raw Sampler Dirt
35. Transparent Bass Glue
36. Source Rescue: Mud Control

**Guideline:** No preset copies artist recordings, named hardware trademarks in a way suggesting endorsement, or copyrighted sample audio.

---

# 6. ARCHITECTURE AND PERFORMANCE

## 6.1 Signal chain

```
MONO/STEREO BASS IN
    │
    ▼
Input gain + calibrate + rumble HPF
    │
    ▼
Bass Tone / Resonant Record Filter
    │
    ▼
Sampler Colour (optional / wet-dry)
    │
    ▼
Bass Envelope (pluck/body/tight)
    │
    ▼
Analog Harmonics + Amp/Cab (optional)
    │
    ▼
Smooth Leveller / Low-Band Stabilizer
    │
    ▼
Kick-Space Low Duck / Dynamic EQ  ◄──── External Kick Sidechain Bus
    │
    ▼
Mono Foundation / Upper-Band Width
    │
    ▼
Final tone + output guard + dry/wet + output trim
    │
    ▼
MONO/STEREO BASS OUT
```

For a high-quality analog/sampler stage, support moving colour relative to compression through a small number of tested topologies. All dry/wet branches must align latency and avoid comb filtering. When processing only a low band, the main dry path must be phase coherent with its crossover sibling.

## 6.2 C++ modules (suggested repository)

```
BassMix/
  CMakeLists.txt
  README.md
  LICENSES.md
  docs/
    ProductSpecification.md
    DSPArchitecture.md
    HistoricalSources.md
    PresetVoicings.md
    BuildAndValidation.md
    KnownLimits.md
  Source/
    PluginProcessor.h/.cpp
    PluginEditor.h/.cpp
    Parameters.h/.cpp
    dsp/
      InputGain.h
      DCBlocker.h
      BassToneEQ.h
      RecordFilter.h
      SamplerColour.h
      HarmonicEngine.h
      BassEnvelope.h
      BassLeveller.h
      LowBandStabilizer.h
      KickSpace.h
      MonoFoundation.h
      AmpCabColour.h
      OversamplingEngine.h
      MeterAnalyser.h
      LatencyAlignedMix.h
      QualityState.h
    ui/
      Theme.h
      MainView.h
      MacroKnob.h
      SpectrumView.h
      KickSpaceView.h
      DynamicsView.h
      PresetBrowser.h
      ResizeLayout.h
      Accessibility.h
  Resources/
    Presets/
    SVG/
  Tests/
    DspUnitTests.cpp
    FilterTests.cpp
    SaturationTests.cpp
    CompressorTests.cpp
    SidechainTests.cpp
    StateRecallTests.cpp
    HostSimulationTests.cpp
    OfflineGoldenTests.cpp
  Scripts/
    build_macos.sh
    run_tests.sh
    validate_vst3.sh
    install_local.sh
    package_macos.sh
```

## 6.3 Realtime and Mac requirements

- Compile native **arm64**; don't depend on Rosetta in primary testing.
- JUCE 9.0.5 as of research date: pin exact tag/hash and verify after cloning; do not follow moving main silently.
- Primary deliverable: `.vst3` for macOS. Test default path `~/Library/Audio/Plug-Ins/VST3/` and system path `/Library/Audio/Plug-Ins/VST3/` as appropriate.
- Support mono and stereo inputs/outputs, external kick sidechain, sample rates 44.1/48/88.2/96/192 kHz, variable buffer 16/32/64/128/512/1024/2048, zero-sample and transport/reset cases.
- `processBlock()` must not allocate memory, sleep, perform filesystem/network access, block on locks, call GUI methods, or create new components.
- C++ parameter snapshot / smoothed-value pattern with lock-free bridge to UI; audio never waits for painting.
- Set `getLatencySamples()` correctly and update host on quality/oversampling changes using supported UI/control threading; no unannounced latency.
- Delay compensators for oversampled and lookahead branches; test polarity/phase and nulls.
- Deal with denormals and runaway self-oscillation; add failsafe on NaN/inf.
- Preserve compatible preset state and parameter IDs; deterministic restore after closing/reopening Studio One project.
- Package unsigned local build with clearly documented macOS quarantine/Developer ID requirements; for distribution provide proper signing/notarisation once certificates exist. Never disable macOS system security as installation guidance.
- Prioritize smooth Apple Silicon CPU; quality modes with explicit CPU/latency estimates rather than promising arbitrary percentages.
- Avoid proprietary third-party impulse responses or recordings without licences.

Current JUCE announcement: https://forum.juce.com/t/juce-9-0-5-released-meet-the-juce-team-at-adc/69809

## 6.4 Routing in Studio One

1. Put **Bass Mix VST3 effect** on the bass instrument/recorded bass channel or submix.
2. Route an isolated kick track to its optional **external sidechain** using the DAW's sidechain facility if available for that instantiated bus layout.
3. Keep low frequency mono or phase-coherent; use Drum Mix on the drums, Sample Mix on melody/chops.
4. Balance bass and kick primarily with faders and musical arrangement. Use `Kick Space` only when needed.
5. Reference-match at similar loudness. Verify on studio monitors, headphones and a smaller playback device.

## 6.5 Phase 2 — Bass Mix Instrument (separate VST3 plugin target)

If the user wants to **create a bassline without an existing bass track**, implement `Bass Mix Instrument` as a separate VST3 instrument sharing filter, sampler colour, amplifier and dynamics DSP modules. This avoids host-category confusion. It must accept MIDI note on/off, pitchbend, modwheel, sustain where relevant, velocity, voice stealing, mono/legato, glide, internal envelope, offline rendering and appropriate sample playback licence handling.

**Sound-generation engines:**

1. **Round Sine/Triangle**: simple mono oscillator with subtle harmonic enrichment, controllable envelope and voice pitch tracking.
2. **Warm Vintage Subtractive**: saw/pulse/triangle blend, 2/4-pole filter, envelope tracking, one/two oscillators but guard against low-frequency beating; optional sub oscillator.
3. **Electric Bass**: licensed multisampled or physically modelled pluck/finger bass, velocity layers, release samples where permitted. Not fake 'authentic live bass' with one sine oscillator.
4. **Upright Jazz Bass**: licensed multisampled or well-validated plucked-string model, finger position/tone and performance variation; honor key/velocity and sample transitions.
5. **Sampler One-Shot**: user-imported bass WAV/AIFF; repitch changes speed/duration as appropriate, loop/crossfade support and anti-click release.
6. **Filtered Record Bass**: if input is an imported recording, this is user-authorized content; let users low-pass and extract/retrigger loop/one-shot notes. Do not provide copyrighted record samples.

**Optional groove:** beat-synced 1–2 bar step sequencer or MIDI pattern lane with velocity and swing; never pretend the audio-effect plugin can turn incoming silence into a meaningful bassline. Distinguish this optional instrument scope from V1 FX acceptance criteria. Both plug-ins may share brand/UI and preset data, but plugin IDs and host categories must differ.

---

# 7. DEVELOPMENT PLAN — WORKING SOFTWARE FIRST

## Phase 0 — Repository, host compatibility and design system

**Acceptance:** Build & run a minimal genuine VST3 effect natively on macOS arm64; instantiate in Studio One 7, accept mono and stereo input, save/reopen project, show polished scalable UI skeleton and working I/O trim. Baseline Steinberg validator + DSP headless test harness. Confirm exact JUCE 9.0.5 release, licensing and requirements.

## Phase 1 — Essential '90s sound

Implement EQ, Record Filter, main harmonic engine, Bass Envelope, clean HPF and transparent leveller. **Ship a sonic minimum viable effect** with meaningful Filtered Vinyl, Jazz Upright and Soul Electric presets. Level-match A/B. Validate musical usefulness on 6+ user-owned or rights-cleared examples.

## Phase 2 — Kick relationship

Implement host-exposed external kick bus, Low Duck, Dynamic Carve, kick detector UI, absent-sidechain fallback, automatic testing. Test actual Studio One routings and print documentation with screenshots from the actual running plugin, not invented mockups.

## Phase 3 — Vintage sampler and amplifier

Add realistic converter/rate behavior, filter outputs, optional amp/cab, saturation calibration, oversampling, all engine bypasses. Compare against legally captured reference hardware or honest descriptive targets; document uncertainty and limits.

## Phase 4 — Complete UI and presets

Finish vector GUI, spectrum/phase/GR monitors, 36 presets, granular controls, usability/accessibility and scalable Mac windows. No decorative-only features. Profiling to ensure GUI animation does not affect audio.

## Phase 5 — Reliability and distribution

Run automated regression, Steinberg `validator`, test hard automation and unusual sample rates/buffers, close/open project recall, offline render, mono/small-speaker translation and CPU stress. Sign/notarize if shipping to other Macs and appropriate credentials are available.

## Phase 6 — Optional Bass Mix Instrument

Only after VST3 effect is complete, implement a separate MIDI instrument plugin category with actual synthesis/sampler engine and its own acceptance tests. Do not use this as an excuse to postpone the requested bass effect.

---

# 8. DSP, UX AND PRODUCT ACCEPTANCE TESTS

## 8.1 Unit-level signal tests

**EQ**: frequency-response and gain error across 44.1/48/96/192 kHz, Q tolerance, stable near Nyquist, automation sweeps free of zipper pops.

**Filter**: impulse and chirp response; 12 vs 24 dB/oct behavior; resonance clamp; DC-offset tests; stable output with silence + parameter extremes.

**Saturation**: 30, 41.2, 55, 73.42, 82.4, 110, 220 Hz steady-state sines; FFT harmonic products, two-tone IMD test (e.g., 55/82.4 Hz), oversampling comparison, DC and output gain correlation. No unexplained massive sub creation.

**Sampler**: verify actual quantizer steps, anti-alias filtering, intended aliasing, filtered vs raw output, rate conversion across host sample rates, blend/null and silence behavior. Avoid claiming hardware match without measurement.

**Dynamics**: attack/release time from measured envelope; 1/2/4/8 ratio transfer tests; transient pass; avoid compression induced obvious 40–100 Hz waveform distortion at default settings; stable on hard input jumps and sample-rate changes.

**Sidechain**: test with/without sidechain; 1–4 dB configurable kick-triggered low dip; no false detector activity without kick, envelope/timing test with BPM-varied pulse train; both kick-heavy and sustained-bass sources.

**M/S**: stereo summing to mono, independent side-channel low-cut, phase/correlation readouts and no LF cancellation in reasonable input configurations.

**Wet/dry**: quality modes, nonzero plugin latency, phase-aligned null in both full-dry and bypass, no flamming and no sample offsets.

**Input state**: NaN/inf, discontinuities, random automation, silence, denormals, 16-sample buffers, zero buffer, rapid preset switch and output mute.

## 8.2 Musical integration scenarios

1. **Upright bass + hard drums:** preserve woody attack, moderate 200–350 Hz bloom, bass remains audible but not overwhelming.
2. **Sampled funk bass + kick:** low-frequency overlap controlled with minimal 1–3 dB kick duck, no entire bass phrase pumping.
3. **Modern sterile soft synth:** add warm low harmonics and vintage filtering; do not turn into distorted trap 808.
4. **Already dirty SP-style bass:** bypass unnecessary added grit; output stays controlled.
5. **Electric DI:** amp/harmonic/leveller improves body without losing note/finger definition.
6. **Very low notes:** E1 and B0 maintain note fundamentals; default HPF does not aggressively delete them.
7. **Midrange portable speaker:** audible pitch through harmonics; no assumption that the device reproduces 40 Hz.
8. **Mono downmix:** low end doesn't vanish or rise drastically from phase shifts.
9. **Bass loop with kick embedded:** label limitations; avoid claiming clean kick extraction or perfect isolation.
10. **Drum Mix + Sample Mix + Bass Mix:** three independent inserts mix cohesively, with consistent output calibration and no duplicated hidden stereo widening in the bass.

## 8.3 Objective QA deliverables

- Actual `.vst3` binary created on Mac arm64.
- Build instructions, full source project, exact dependency lock.
- Automated DSP tests, repeatable command lines, audio fixtures generated or legally licensed.
- Validator logs with fail/pass details; no concealed errors.
- Host screenshots of installed, functioning plugin.
- Preset list with tested input category and expected range.
- Reproducible before/after audio examples with approximate level match; do not rely on 'after is louder'.
- CPU/latency figures measured on the target Mac, sample rates and buffer sizes, not guessed targets.
- Known limitations and deferred features clearly reported.
- Signing/notarisation status accurately documented (not asserted if not done).

---

# 9. COPY-AND-PASTE MASTER BUILD PROMPT FOR CLAUDE CODE / CURSOR / CODEX

> The following is the implementation request. Execute it in the working source repository. Do not merely generate a plan.

```text
PROJECT: BASS MIX — MAC-FIRST 1990s BOOM-BAP BASS VST3 EFFECT

MISSION
Build a production-grade, fully usable native Apple Silicon macOS VST3 audio effect named "Bass Mix". This is the third companion to Drum Mix (drum bus) and Sample Mix (melodic samples). Its purpose is to transform an EXISTING bass track or bass bus into rich, round, warm, deep, punchy, slightly dusty 1990s boom-bap bass. Its strongest identity is FILTERED-VINYL BASS and ORGANIC BASS TONE, with professional kick interaction.

RESEARCH / SPEC
Treat the adjacent document sections 1–8 as the authoritative product/DSP specification. Implement period-inspired sonic mechanisms, not just labels. Historical references are in section 10. Do not invent a claim of exact hardware/artist emulation.

PLATFORM AND DEPENDENCIES
- FIRST: macOS arm64 Apple Silicon, target Mac Studio M1 Ultra, Studio One 7 VST3.
- C++20, CMake, Apple Clang/Xcode, JUCE 9.0.5 pinned to an exact released tag or hash.
- SECOND: Universal 2 macOS, optional AU, Windows 11 last.
- VST3 AUDIO EFFECT; accepting mono/stereo AUDIO input, mono/stereo output and OPTIONAL external kick sidechain input bus. No default MIDI requirement.
- Plugin name Bass Mix. Unique stable manufacturer/plugin IDs, versioned state, appropriate vendor metadata. Verify no collisions with the other products.
- Native vector JUCE UI with Retina resizing. Match Midnight Copper Studio: deep graphite, copper, off-white, polished clear typography, smooth knobs, gorgeous visual feedback. No fake decorative 'controls'.

ABSOLUTELY IMPORTANT PRODUCT BOUNDARY
- The audio-effect version DOES NOT invent a bassline or play bass notes without source audio.
- Don't advertise stem separation, automatic bass extraction from a complete mix, pitch correction of polyphonic audio, or exact SP-1200 modelling without measured validation.
- Create an optional follow-up Bass Mix Instrument project only AFTER the effect works; that is a separately classified MIDI instrument sharing the DSP modules, not the primary deliverable.

WORKFLOW: BUILD WORKING CODE IN PHASES
1. Inspect repository/environment; pin dependencies. Build minimal VST3 effect, install on Mac, and test actual Studio One or available host. If actual Studio One cannot be launched, report limitation and use JUCE host + Steinberg validator; don't fabricate tests.
2. Implement complete parameter architecture, audio thread safety, mono/stereo, silence, bypass, host automation, preset state, input/output gain and responsive quality UI.
3. Implement musical Tone EQ with rumble HPF, broad bass shelving, low-mid shaping, 12/24 dB resonant record LPF and smooth modulation.
4. Implement four genuinely different harmonic engines: Tube Round, Transformer Thick, Tape Dense, Console Push. Independent overtones, spectral contour, smooth input gain calibration, optional oversampling, well behaved on deep notes.
5. Implement Bass Envelope with Pluck/Body/Tight; design note-tail control and sustain to avoid pumping or clicks. Create a Smooth Leveller compressor and low-band stabiliser.
6. Implement OPTIONAL VST3 external kick sidechain, Low Duck and Dynamic Frequency Carve, detector filtering, clear status and graphical gain reduction. Ensure no phantom kick detection without host routing.
7. Implement sampler-converter profiles with true bitdepth/rate/filter characteristics, intentionally separate aliasing from analog-style saturator aliasing; verify behavior with generated test signals.
8. Implement mono-safe low foundation, upper harmonic width only, phase checks, input/output/GR/spectrum meters and safe post-processing.
9. Design a premium UI with front page big macro knobs Weight, Warmth, Thump, Tight, Grit, Body, Pluck, Filter, Kick Space, Blend; advanced Tone / Sampler / Harmonics / Dynamics / Kick / Setup pages. Each knob must affect DSP and support DAW automation and state recall.
10. Add and audition at least 36 meaningful presets as defined in the document. Test sensible output levels across upright, electric, sampled and synth bass sources. Include unprocessed A/B with useful level matching.
11. Run automated tests with generated tones, bass excerpts that are owned or licensed, hard parameter automation, short/long buffers, common sample rates, silence, bypass, stereo→mono checks, reconnect and host offline render.
12. Build/install actual .vst3, run Steinberg validator, create README, install script, test report and project source. For outside distribution, sign/notarize only with valid credentials; don't claim it has been completed if not.

SIGNAL FLOW
Input trim/HPF -> tone+Record Filter -> Sampler Colour -> Bass Envelope -> Analog Harmonics/Amp -> Bass Compression/Low-Band Stabilize -> Kick-Space Dynamic EQ -> Mono Foundation/Output trim -> Latency-matched global Blend/Bypass.
Provide a controllable before/after-compressor coloration choice; design correct latency/phase compensation.

QUALITY/REALTIME RULES
- No allocation, file I/O, sockets, blocking locks, logging or UI calls in processBlock.
- Coefficient smoothing and tested filters; no denormals, NaNs or unbounded self-oscillation.
- Set host latency correctly for oversampling/any lookahead; align parallel paths.
- Enforce user-controllable finite output and avoid accidental subsonic signal generation.
- Compare with dry at equal subjective level. Do not claim 'punchier' when output is only louder.
- Use actual FFT/signal measurements in spectrum and compressor meters, not decorative animation.
- Support scalable, sharp, polished UI, readable at normal Mac Studio One plugin sizes.

SOURCE-SPECIFIC MODES
- Filtered Record: LPF warmth and sample texture.
- Upright: natural wood/pluck, moderate low-mid control, minimal colour.
- Electric: tube/transformer or cabinet body, dynamics and finger note detail.
- Sample Bass: sampler character, controlled decay, consistent low harmonics.
- Synth/Sine: strong note fundamentals, restrained harmonic lift, careful DC/cycle stability.
- Bass Bus: conservative broad processing without claims of independent instrument control.

TESTS/ACCEPTANCE
- Native Apple Silicon macOS VST3 loads (validated, and Studio One if available).
- No crackles while parameter sweeping, preset loading, start/stop or when automation changes sample rate or buffer.
- Bass remains audible in mono and on small speakers; E1 / B0 low fundamentals are not deleted by default.
- Kick-space external sidechain ducks only when provided and configured; low-band carve retains midrange notes.
- Spectrum and GR visualizations correspond to actual audio.
- 36 presets, functional A/B, state restore, input/output gain, safety and latency reporting.
- Run and record all test results honestly. Build source and binary, not a static mock-up.

DELIVERABLES
1. Buildable source repo with CMake / pinned JUCE and all resources.
2. Actual arm64 macOS Bass Mix.vst3 artifact, local installation instructions and optional install script.
3. Finished premium Retina UI in plugin host and screenshots of its real implementation.
4. Factory preset bank and documentation.
5. DSP test results, VST3 validator logs, performance numbers actually measured and known limitations.

START NOW
Inspect the current repository and local Mac build environment. Implement actual working Phase 0 and Phase 1 before writing more plans. Keep a short decision log, proceed through phases when dependencies are present, and produce a clear report of the achieved tests/builds and any remaining environment blockers. If unable to run Mac tools, still implement portable C++/JUCE source and tests, clearly identify what requires validation on the Mac, and never pretend a working Mac binary was built.
```

---

# 10. RESEARCH REFERENCES AND TRACEABILITY

These sources establish the production history and inform specific engineering decisions. Their historical claims and suggested modern production techniques are distinguished above. A development agent should read them and verify any manufacturer-specific technical claims before coding a purported 'exact hardware model'.

1. **Pete Rock interview** — filtered basslines vs playing own basslines; SP-1200 routing: https://theboombapaddicts.blogspot.com/2009/11/dope-pete-rock-interview.html
2. **Large Professor interview** — origin and impact of filtering bass from records: https://www.weaa.org/2015-08-20/large-professor-part-2-i-really-live-through-this-music
3. **Bob Power interview (RBMA)** — A Tribe Called Quest bass-driven sonic goals: https://daily.redbullmusicacademy.com/2014/07/bob-power-interview/
4. **Low End Theory oral history** — engineer and collaborators discussing sampling/live upright: https://ambrosiaforheads.com/2016/09/a-tribe-called-quest-low-end-theory-making-the-album-interview/
5. **Ron Carter / Tribe (KQED)** — actual upright bass collaboration: https://www.kqed.org/arts/10137113/ron-carter-and-the-low-end-theory
6. **Rossum Electro-Music official SP-1200** — 12-bit, 26.04 kHz, output filters, pitch artifacts: https://www.rossum-electro.com/products/sp-1200
7. **Reverb SP-1200 history** — Hank Shocklee on filtered bass workaround: https://applink.reverb.com/uk/news/video-the-enduring-appeal-of-the-e-mu-sp-1200
8. **Native Instruments boom-bap guide** — modern sampled bass one-shot walkthrough: https://www.native-instruments.com/blogs/blog/what-is-boom-bap
9. **Sweetwater '90s boom bap** — broad historical equipment chain and application: https://www.sweetwater.com/insync/90s-east-coast-hip-hop-beats-in-the-home-studio/
10. **Sound On Sound Mixing Bass** — spectrum, harmonics, compression, note dynamics, low-band behavior, kick overlap: https://www.soundonsound.com/techniques/mixing-bass
11. **iZotope frequency masking** — sidechain and dynamic EQ on bass/kick conflict: https://www.izotope.com/en/learn/what-is-frequency-masking
12. **iZotope compressor sidechain** — dynamic low-band ducking while leaving harmonics: https://www.izotope.com/community/blog/choosing-the-right-compressor
13. **JUCE 9.0.5 announcement, 2 Nov 2026** — release and security improvements: https://forum.juce.com/t/juce-9-0-5-released-meet-the-juce-team-at-adc/69809
14. **JUCE audio bus layouts** — host main and sidechain buses: https://juce.com/tutorials/tutorial_audio_bus_layouts/
15. **Steinberg VST3 validator** — official compatibility validation: https://steinbergmedia.github.io/vst3_dev_portal/pages/What%2Bis%2Bthe%2BVST%2B3%2BSDK/Validator.html

**Final design recommendation:** Build **Bass Mix as a premium 1990s bass *processor*** first. The strongest distinctive functionality is a period-informed **Record Filter + harmonic density + bass-envelope control + kick-space sidechain**, with Apple Silicon-native UI and proper mono low-end handling. If the goal extends to making bass notes from silence, extend the shared codebase with a properly distinct **Bass Mix Instrument** VST3 in Phase 2, with synthesised, multisampled, or user-imported bass sounds and true MIDI playing capability.
