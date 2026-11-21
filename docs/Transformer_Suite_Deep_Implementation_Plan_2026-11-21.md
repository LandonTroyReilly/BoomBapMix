# Transformer and illustrated audio-effect suite

## Detailed research and implementation specification · 21 November 2026

**Deliverable:** a new stereo audio-effect plugin named **Transformer**, an illustrated redesign of **every effect plugin** in the suite, an in-plugin **Download update** action backed by the suite's GitHub Releases, and retirement of instrument plugins from future suite installers. This is a build specification for a coding agent, not a claim that the products have already been implemented or that the TK Audio circuit has been reverse engineered.

**Repository status:** the suite repository was not supplied or mounted. The connected GitHub account did not expose an identifiable suite repository. Consequently, file paths below describe the **target structure**, not findings about the current source tree. The agent must complete the inventory in §2 before changing build targets. Earlier project briefs establish C++/JUCE/VST3 as a likely stack, macOS Apple Silicon and Windows x64 as intended platforms, and Studio One 7 and MPC Desktop as useful hosts; verify those choices against the repository. Earlier plans separately describe Sound Saturator, Boom Bap Mix and seven proposed Boom Bap plugins. These plans are context, not proof that each target exists today.

**Product boundary:** Transformer is a **new, separate effect plugin** with its own plugin ID and presets. A prior Sound Saturator plan contains a compact TK-inspired colour rack. Share algorithms where the actual code permits, but do not turn that partial module into a misleading claim of a full, distinct Transformer. The suite redesign and update indicator apply to every retained effect. Retire actual instrument build targets after inventory, with Bassline Builder for MPC and Sample-to-Synth as known candidates from the earlier brief.

### Outcomes and acceptance at a glance

| Outcome | Release evidence |
| --- | --- |
| Transformer behaves like the documented hardware signal path | All stages, routing, independent channels, M/S, blend and Class A switching pass signal tests; quantitative matching has a separate measured-hardware gate. |
| Every unit is hand illustrated | Exhaustive screenshot inventory at small/large sizes and common host scale factors; no visible stock component, dialog or plugin page escapes the design system. |
| Minimal controls remain engaging | One-knob and preset-led effects have a large, colourful performance surface and retain honest parameter automation, keyboard navigation and session recall. |
| Updates are discoverable | A newer, compatible, published suite release displays a versioned Download button that opens the correct signed installer in a browser; offline audio remains unaffected. |
| Instruments leave the suite | Instrument targets, packages, menus and installer inventory are gone; owned legacy binaries have a deliberate migration/removal path; existing effect IDs and projects remain compatible. |

## 1. What the TK Audio hardware actually documents

The primary references are [TK Audio's Transformer product page](https://www.tkaudio.se/product/transformer/), its [five-page owner manual](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-manual.pdf), the [published signal-flow drawing](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-flow-scaled.png), its [front-panel overview](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-overview.png), [recall sheet](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-recall.pdf), and the manufacturer's linked frequency and harmonic plots. The product page and manual describe behaviour, but do **not** disclose a complete circuit schematic, core material, transformer winding details, transistor bias network, gain law, exact blend topology, or calibrated transfer functions at every control setting. A digital clone cannot be established from marketing descriptions alone.

### Documented controls, ordering and implications

| Hardware item | Documented behaviour | Plugin implementation obligation |
| --- | --- | --- |
| **Channel In/Out** | Bypasses the channel, including its Class A section. | Channel bypass must bypass the *complete* channel path. Stereo and M/S switching must not accidentally leave Class A active. |
| **TX Drive In/Out + Drive** | First harmonic stage. Transformer stage adds about **1% low-frequency harmonic distortion** and up to about **2 dB around 30 Hz**. Turning the drive control decreases the bump and higher harmonics while low-frequency harmonics remain around 1%; level stays roughly constant. | Implement a drive-dependent **spectral/harmonic family**, not a single tanh with increasing distortion. Keep measured output level controlled as Drive moves. Characterise the direction and range of the real knob. |
| **Gain** | Comes after TX; up to **+20 dB** to drive following Sat and Ge. | Independent gain stage; driving Sat and Ge must change their spectra even when TX setting is held fixed. Verify behaviour when both later stages are off. |
| **Sat In/Out** | Passive saturation/clipping stage, predominantly odd harmonics by default; intensity follows drive. | Independent passive-stage model with an explicit in/out state. Do not equate it with the transformer algorithm. |
| **Even In/Out** | Adds even harmonics to the **Sat** circuit. | The Even switch affects Sat only; with Sat bypassed, toggling Even has no audible effect. |
| **Ge In/Out** | Third, active germanium stage, more even than odd harmonics, with a soft high end; drive-dependent. | Distinct asymmetric active-stage model with spectral softening and an independent in/out state. |
| **Output Trim** | Follows Sat and Ge, **−20 to 0 dB**, ahead of Blend. | Put trim before the wet/dry junction. Test that it scales the processed branch according to the reference behaviour. |
| **Blend** | Mixes harmonic-stage signal and dry signal. | Local harmonic-path blend only. The subsequent Class A must still colour a nominally dry blend setting if it is enabled. Dry-tap and gain influence at Blend 0 need bench verification. |
| **M/S** | Permits processing Mid and Side with different harmonic circuits, e.g. TX on Mid and Sat/Ge on Side. Class A is **after the M/S decoder** and is not independently applied to Mid versus Side. | A/B channel controls become Mid/Side when M/S is on; decode before Class A; Class A processes actual L/R outputs. |
| **Class A In/Out** | Separate transformer-coupled Class A output section after Blend and the M/S encode/decode arrangement; described as mid-character, punch and a smooth top. | A second nonlinear/linear stage distinct from the TX input stage. Exclude it from the local harmonic Blend. |
| **HF In/Out** | Subtle high-frequency boost of the Class A section, only when Class A is active. | HF with Class A off is ineffective; both switches restore correctly. Frequency/amount await capture. |
| **Physical operation** | Illuminated switches and **41-click** detented pots for recall. | Show 41 ticks, support optional stepped adjustment, and retain smooth parameter changes/click-free processing. Do not fake electrical accuracy from the detent count. |

Published *hardware* specifications: **20 kΩ input impedance**, **+26 dBu maximum output** (product page also states +26 dB for input whereas the PDF manual says +26 dBu), **89 dB S/N at 0 dBu depending on active stages**, and **115 dB dynamic range**. These are measurement/context targets, not automatically corresponding plugin settings: a digital plugin has no analogue input impedance, mains wiring, XLR grounding or fixed dBu-to-dBFS mapping. The two internal ground jumpers in the manual are **hardware service features**, so do not add fake ground switches to the plugin. See the manual's specifications page for the wording difference on input units.

The manufacturer provides separate plots for [TX frequency response](https://www.tkaudio.se/wp-content/uploads/2026/01/transformer-TX-drive-curve.png), [TX saturation](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-TX-dist-sweep.png), [Sat odd](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-sat-harmonics-odd.png), [Sat with Even](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-sat-harmonics-even.png), [Ge response](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-Ge-curve.png), [Ge harmonics](https://www.tkaudio.se/wp-content/uploads/2026/01/transformer-Ge-harmonics.png), [Ge clipping](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-Ge-clip.png) and [Class A response](https://www.tkaudio.se/wp-content/uploads/2026/01/transformer-class-A-curve.png). Save links and acquisition dates in research notes; treat values read off raster charts as approximate until calibrated hardware captures confirm them. The plots are references for numerical analysis, **not artwork to ship**.

**General physics versus product facts.** Transformer core flux grows with the integral of winding voltage; given a similar drive voltage, lower frequencies impose more flux. Jensen's transformer technical guidance explains why level and low frequency together tend to increase distortion. Paiva and colleagues demonstrate a real-time wave-digital transformer model with low-frequency nonlinearity; Holters and Zölzer develop a Jiles–Atherton circuit model. These are **candidate methods**, not information about TK Audio's undisclosed core, winding or exact circuits. Sources: [Jensen FAQ](https://www.jensen-transformers.com/faq/), [Paiva et al.](https://link.springer.com/article/10.1155/2011/347645), [Holters and Zölzer](https://www.dafx.de/paper-archive/details/S76rs5EkqeCL6m2FH0TDaQ).

## 2. First action in the real repository: build the inventory

Before writing DSP or installer code, record the repository URL, branch, current release tag, license, framework and pinned dependency revisions. Traverse CMake/Projucer/solution build targets, plugin registrations/UIDs, source and UI implementations, resources, presets, installer scripts, workflow files, GitHub Releases, and docs. Do not infer what currently ships from an older plan. Produce `docs/suite-inventory.md` and a machine-readable `products.json` or equivalent with the following fields per target:

| Field | Purpose |
| --- | --- |
| Product key, displayed name, kind | Distinguish audio effect, instrument, analyzer, generator/utility, and shared library; inspect actual plugin category, buses and MIDI flags. |
| VST3 class ID / JUCE plugin code / AU identifiers | Protect project recall. Never reuse a retired instrument ID for Transformer. |
| Current version and state schema version | Determine migration, upgrade and semantic-version comparison. |
| Entry build target and package component | Find what actually compiles, installs and appears in the DAW. |
| UI type and real controls | Classify full panel, one-knob, preset-led or visualization page. Check secondary dialogs, menus and hidden settings. |
| Existing preset names and storage paths | Preserve user data; identify obsolete instrument presets. |
| Platforms, architectures, installation scope | Choose correct release assets and safe removal rules. |
| Current release inclusion and documentation links | Prevent retired targets from surviving in manifests, old artefacts or catalogue pages. |

The 13 November planning document lists **Bassline Builder for MPC** and **Sample-to-Synth** as instruments, **Drum Punch** as a one-control effect, and **Magnetismus 2, Live Sample Match, Master Spectrum and Noise** as other insert concepts. Keep a generator classified by its *actual plugin bus/MIDI contract*; a noise-producing insert is not automatically an instrument. Audit Sound Saturator, Boom Bap Mix, Boom Bap Harmonics, Boom Bap Mastering/Scratch and any additional real targets before setting the final list.

**Inventory exit gate:** commit a reviewed target/UID/platform matrix and screenshots of every current editor and sub-dialog. This matrix defines what “every unit” means for §5. If the repo uses a framework other than JUCE, retain the same behavioural and visual specification, then adapt the implementation mappings.

## 3. Transformer: executable product contract

**Format and identity.** A new effect entry `Transformer` with its own immutable VST3 processor/controller IDs and, if shipped, AU identifiers. One mono input/output or stereo input/output pair, no instrument MIDI output, no note generator, no required sidechain. Native macOS arm64 first if that matches the repo; Windows x64 alongside the suite release. Qualify Studio One 7 and the actually installed MPC Desktop build. Check exact supported combinations during inventory. Factory presets are local data, available offline. Every active control is automatable and session-recallable.

**Hardware mode and software extras.** The main panel presents the documented physical controls in approximately their functional order. Separate *Advanced* drawer offers calibration dBFS↔dBu, clean input/output trims, quality/oversampling, optional stereo link, optional parameter stepping, fixed A/B comparison and diagnostic meters. Clearly mark those extras as digital conveniences, not TK hardware controls. Default to a safe, unity, no-hidden-colour starting preset. `Reference Topology` denotes the documented routing, while `Creative` presets may deliberately exaggerate it and are labeled accordingly.

### 3.1 Logical signal graph

For each channel `c` (physical A/B, or encoded Mid/Side):

```mermaid
flowchart TB
    I["Input L/R"] --> E["Optional M/S encode"]
    E --> D["Dry tap per channel"]
    E --> T["TX stage"]
    T --> G["Gain +20 dB max"]
    G --> S["Sat with optional Even"]
    S --> GE["Germanium"]
    GE --> TR["Trim −20 to 0 dB"]
    D --> B["Blend per channel"]
    TR --> B
    B --> DEC["M/S decode if used"]
    DEC --> CA["Class A with optional HF"]
    CA --> O["Digital output trim"]
```

The diagram is a **logical model inferred from the written operating description**. Validate the position of the dry tap, how Gain behaves with all later stages bypassed, the per-channel bypass semantics in M/S mode, and wet/dry phase using hardware tests and the manufacturer's signal-flow drawing. The product explicitly says Class A is after M/S decode and outside harmonic Blend; these two constraints are firm.

Use a unitary Mid/Side encoding for software headroom and perfect no-processing round trip: `M=(L+R)/sqrt(2)`, `S=(L−R)/sqrt(2)` and inverse `L=(M+S)/sqrt(2)`, `R=(M−S)/sqrt(2)`. A/B controls label themselves `MID`/`SIDE` in M/S mode. Coefficient choice is a *digital convention*; benchmark effective hardware level before matching a physical M/S setting. Ensure Side-only material, anti-phase material, dual mono, and mono inputs behave predictably. The output Class A follows decoding and acts on physical L/R, even in M/S mode.

For each channel, set `wet = Trim(Ge(Sat(Gain(TX(input)))))` with disabled stage as identity; `blendOut = (1-b)*dry + b*wet`, after aligning branch latencies. Class A receives decoded `blendOut`. This formula is an **implementation hypothesis** until bench tests establish the dry tap and gain laws. At `b=0`, the *harmonic section* should reduce to dry; Class A can still affect the output. Channel bypass must return an aligned clean signal through the whole channel. Avoid latency changes when a user toggles switches.

### 3.2 Stable parameter registry

| Group | Suggested stable IDs | Initial range / default | Automatable behaviour |
| --- | --- | --- | --- |
| Channel state | `xfm.a.enabled`, `xfm.b.enabled` | Boolean, on | Bypass complete channel incl. Class A in L/R mode; measure precise behaviour in M/S mode; implement a short signal crossfade. |
| Input iron | `xfm.a.tx.enabled`, `.tx.drive`, and B analogues | Boolean off; 0–1 normalized Drive | Fit to reference knob law. Display 41 physical detents; do not promise monotonically increasing distortion. |
| Gain | `xfm.a.gainDb`, B | 0…+20 dB, default 0 | Smooth in amplitude domain; increases drive to later nonlinear stages. |
| Passive | `xfm.a.sat.enabled`, `.sat.even`, B | Both off | Even toggle with Sat off must not alter sound. |
| Germanium | `xfm.a.ge.enabled`, B | Off | Independent stage and bypass. |
| Trim | `xfm.a.trimDb`, B | −20…0 dB, default 0 | Scales processed branch ahead of local Blend. |
| Blend | `xfm.a.blend`, B | 0…1, default 1 when colour engaged | Linear aligned mix; manufacturer curve and possible dry attenuation require measurement. |
| Class A | `xfm.a.classA.enabled`, `.classA.hf`, B | Both off | Class A outside local Blend; HF inert when Class A off. |
| Routing | `xfm.ms.enabled`, `xfm.link.enabled` | Off, linked UI on by default | M/S state is stored and smoothed at graph changes. Linking copies user gestures to two independent parameter IDs; preserve DAW automation precedence. |
| Digital extras | `xfm.inputDb`, `xfm.outputDb`, `xfm.quality`, `xfm.compareMode` | Unity, quality Studio | Extras visible in Advanced; changing quality requires safe buffer/latency handling. |

Names are **proposed identifiers**. Once shipped, never change IDs or reuse IDs for a different meaning. Save a schema version in serialized state, preserve unknown future fields when feasible, and migrate older presets by their IDs rather than GUI position. Expose correct human-readable value strings: dB, percent, On/Off, L/R versus Mid/Side. Continuous host automation has higher priority than visual detent snapping; a `41-step hardware gesture` option can snap UI edits while processing smoothly between changes.

### 3.3 Full DSP architecture, stage by stage

**Calibration and boundaries.** Establish a reproducible mapping before modelling: for example, a 1 kHz sine at **−18 dBFS RMS maps to +4 dBu** at the input interface, provided the actual interface can be calibrated to that relationship. This is a proposed lab convention, not a TK specification. Log peak versus RMS explicitly. Process at least 44.1, 48, 88.2 and 96 kHz; treat audio samples above 0 dBFS in floating point without NaN/Inf. Decide separately whether a measured hardware hiss model belongs in an optional `Noise` switch; avoid injecting random hiss into a supposed identity state.

**Input transformer/TX.** Candidate high-fidelity route: a coupled winding/termination model with winding resistances, leakage/stray terms, magnetizing inductance, bounded nonlinear flux and frequency-dependent loss. Fit a hysteretic state variable using measured level- and frequency-dependent data; consider a reduced wave-digital network or Jiles–Atherton offline reference only if the parameters can be identified. Flux can be approximated by a leaky integral `phi[n]=a*phi[n-1]+k*v[n]`, with a bounded magnetization map; verify DC, subsonic input and time-step invariance. A memoryless waveshaper on the full band cannot alone reproduce LF-selective transformer behaviour. A **simpler release candidate** combines fitted amplitude-dependent LF nonlinear processing, fitted minimum-phase linear EQ and high-frequency residual saturation. Choose it only when held-out captures support it. Fit TX Drive so it maintains the documented ~1% LF harmonic character while its ~30 Hz bump and upper harmonics respond in the *manufacturer-described direction*. Do not make a universal promise of 1% THD at all frequencies, levels or detents.

**Gain.** Convert `gainDb` to `10^(gainDb/20)`, clamp only for numerical safety and use parameter smoothing. Calibrate the full +20 dB gain range and the actual effect of Gain with Sat and Ge bypassed. Distinguish user drive from digital output compensation; there is no undocumented automatic normalization in this stage.

**Passive Sat.** Start with a symmetric odd-saturating model in a simple passive network, with clipping knee and frequency-selective source/termination response jointly fitted from isolated stages. `Even` adds asymmetry within that network; a plausible trial is different positive/negative thresholds or a biased diode-like network, with a downstream calibrated coupling/high-pass response to manage DC. This is **candidate DSP**, not an assertion that TK Audio uses specific diodes. A wave digital or implicit circuit solve becomes justified once the circuit or curves are known. Contrast `Sat off`, `Sat on/Even off` and `Sat on/Even on` at several input levels and frequencies, including two-tone tests. Verify even harmonics rise without erasing odd harmonics.

**Germanium.** Model a separately biased active nonlinear stage with asymmetry, gain staging, level-dependent knee, recovery/feedback if present in measured dynamics, and high-frequency softening. Do not conflate the device material with a particular transfer equation; transistor, diode, bias and passive filter contributions are not disclosed. Fit H2/H3 ratios, large-signal asymmetry, transfer curve, frequency response and intermodulation at low/medium/hot drive. Refit after placing Sat ahead of Ge so inter-stage interaction is represented. An asymmetric tanh with pre/post filters is a prototype, never a substantiated exact model.

**Output Trim and local Blend.** Apply −20…0 dB at the documented point. Calibrate Blend at 0, .25, .5, .75, 1 and intermediate knob detents using correlated sine and broadband signals. Verify whether the dry branch is tapped before TX, whether it is unity and whether there is a hidden gain change: these points are **unknown** publicly. Align phase and latency of both branches, compensate transformer/filter phase only if measurements justify it, and avoid an equal-power crossfade for correlated signals without testing the hardware law. Oversampled branches must share equivalent delays.

**M/S.** Encode L/R, run independently set A and B harmonic chains, then decode. The actual physical unit may have analogue gain differences; bench-test whether channel A=Mid and B=Side and map UI labels accordingly. Switch M/S without clicks by crossfading old and new processing paths with equal reported latency. Avoid constructing/destructing DSP graph in the callback. Validate identical A/B settings, hard-panned noise, mono, side-only bass and anti-phase content for no wild gain changes.

**Transformer-coupled Class A.** Build a *separate* calibrated gain-stage/transformer response after the harmonic mix and M/S decoder. Its audible changes may include frequency response, harmonic structure, headroom and transient compression, but exact curves require captures. `HF` is a measured, bounded air boost only inside this enabled stage. Class A off with HF on must equal Class A off with HF off. Its processing is independent of TX Drive and the upstream local Blend. Hardware channel bypass must remove it. If its output transformer has memory, keep per-output-channel state distinct from the earlier TX model.

**Global safe behaviour.** Clamp feedback/state only at defensible numeric bounds, flush denormals, detect/reset corrupt state, limit DC in a documented location, crossfade topology switches, and keep bypass and latency-aligned dry path predictable. Do not add an always-on limiter that changes the hardware-style sound unnoticed; show any optional output protection explicitly.

### 3.4 Anti-aliasing, host integration and CPU budget

- Share one oversampled nonlinear region (TX→Sat→Ge→Class A) where practicable. Start by benchmarking **4× at 44.1/48 kHz**, **2×–4× at 88.2/96 kHz**, and an **8× offline comparison**, then select the lowest setting meeting measured alias requirements. These are engineering candidates, not hardware properties. Do not upsample/downsample separately for each small stage unless measured performance warrants it.
- Use well-characterized half-band/FIR or validated IIR interpolation and decimation, record latency and phase effects, align all dry/processed branches. Try antiderivative anti-aliasing for memoryless clip components where applicable; it does not automatically solve aliasing in stateful transformer or feedback models. See [Parker, Zavalishin and Le Bivic](https://www.dafx.de/paper-archive/2016/dafxpapers/20-DAFx-16_paper_41-PN.pdf).
- Allocate all state, oversampling filters, buffers and old/new graph crossfade scratch during prepare/setup. Audio callback: **no HTTP, disk, mutex waiting, allocation, font parsing, SVG loading, UI repaint, logging or arbitrary user file access**. GUI and update workers use message-passing or atomic snapshots.
- Define maximum supported block size and handle host block-size changes safely. State is per instance and per channel. Use automation ramps for Gain, Drive, Trim and Blend; crossfade switching stages/route changes over a tunable initial 10–30 ms. Test hard automation, suspended/resumed processing, silence→signal and offline rendering.
- Hold reported plugin delay fixed within a quality mode. If quality changes require a latency change, use the host's required notification and verify project and playback behaviour; simpler v1: prepare a fixed maximum delay and align lower modes to it. Record CPU budgets as target machine/host/number-of-instances data, not unqualified percentage claims.

### 3.5 Hardware capture and model selection

An *exact-match* goal requires access to a known-revision TK Audio unit, a calibration-capable interface and repeated captures. The manufacturer documentation alone supports a **topology-faithful, TK-inspired** plugin, not a component-by-component clone. Record hardware revision/serial, I/O routing, termination, interface calibration, switch states, pot detent positions, input dBu, sample rate, warm-up conditions, and raw/timed WAV hashes. Do not reproduce or redistribute the manufacturer artwork.

1. **Verify routing** with every switch off, one stage on at a time, Gain swept with Sat/Ge off, Blend 0 and 100, Class A at Blend 0, HF with Class A off/on, channel bypass, L/R asymmetry and M/S Mid-only/Side-only. Record transfer and latency for every case.
2. **Level/frequency matrix**: 20, 30, 40, 60, 100, 200, 500 Hz; 1, 2, 5, 10 and 15 kHz; 5–7 levels spanning low-to-near-safe upper operation. Respect the unit's documented maximum input level and the actual interface limits. At each point record complex small-signal response, H2–H7, THD versus level, crest factor and any noise contribution.
3. **Knob mapping**: every TX detent and a representative 5–9 detents for Gain, Trim and Blend; then refine where response bends. Cover isolated Sat/Even, isolated Ge and both in serial. Cross-validate on pot positions not used in fitting.
4. **Dynamic tests**: logged exponential sweeps, stepped sines, multitone and two-tone IMD, asymmetric positive/negative transients, bursts of 30/60 Hz under high-frequency material, 1/2/4-hit kick-snare patterns, decay/recovery and stereo null/phase tests. Use controlled levels and interface loopback subtraction.
5. **Held-out musical tests**: rights-cleared kick, snare, breakbeat, bass, sample bus and entire mix in dry/reference/plugin variants. Match **perceived loudness** for blind preference, but also retain uncompensated recordings to validate actual gain staging.
6. **Fit** each stage with a training subset; compare candidate stateful circuit, fitted Wiener/Hammerstein and reduced nonlinear-filter models on held-out conditions. Use the simplest model that meets the declared response, harmonic, dynamic and subjective gates. Do not overfit a single chart or a 1 kHz sine.

**Proposed gates to refine after capture:** for levels and frequencies above the measurement noise floor, small-signal response within roughly **±0.5 dB**, prominent harmonics within **±3 dB relative level**, measured TX 30 Hz bump shape/direction and low-frequency THD behaviour, and no significant unexplained transient/IMD mismatch. Bench-test 0/50/100% Blend and M/S reconstruction separately. These tolerances are *proposed engineering targets*, not verified performance. The release notes must label each stage **Measured against unit**, **Manufacturer-guided**, or **Creative approximation**, with an evidence table. Do not market “exact TK Audio emulation” until the measured unit passes the gate and use of the brand is cleared.

## 4. Transformer user experience and presets

**Large full-panel layout:** header with hand-lettered `TRANSFORMER`, suite update badge and presets; a top row for physical Channel A/B selection/link and `L/R ↔ M/S` state; a left-to-right illustrated workbench for **TX → GAIN → SAT / EVEN → GE → TRIM → BLEND → CLASS A / HF**; input/output meters and A/B comparison at the bottom. A/B channel tabs must always show their different settings simultaneously in a compact rail or reveal a clear offset marker, so a user is never surprised by one side being stronger. Use continuous visual signal traces to clarify routing without making them the only status indicator. Class A sits visually *after* the Blend junction.

**Starter presets** (suggested names/recipes, to tune by listening after capture): `Clean Route` (all nonlinear stages off); `30 Hz Weight` (TX on, minimal later drive); `Odd Drum Edge` (passive Sat only, Even off); `Even Body` (Sat+Even); `Ge Soft Top` (Ge on, gain set conservatively); `Mid Iron / Wide Grit` (M/S, TX Mid and Sat/Ge Side); `Class A Air` (Class A+HF, upstream harmonic section dry); `Serial Colour` (TX→Sat→Ge→Class A with gain-matched output). Save actual physical/software parameter state, channel differences, quality choices, and evidence tier in every preset. Ensure names do not imply measured circuit accuracy when unavailable.

For each preset, report the expected source, roughly how much level it adds at reference input and whether stereo/M/S is active. Switching presets while audio runs must ramp/crossfade and respect DAW automation; if host automation is recording, inform the user before a preset overwrites active parameters. User presets and favorites live separately from factory data and survive suite upgrades.

## 5. One illustrated visual language for every retained plugin

### 5.1 Direction: colourful hand-drawn equipment

Make the suite feel like a shelf of individually illustrated studio toys: **thick imperfect ink outlines, slightly uneven filled shapes, tangible paper/card textures, energetic colour blocks, handwritten labels, hand-painted tick marks, big tactile controls, playful meters and little character illustrations**. Draw every visible UI item to that visual language, including panels, sliders, knobs, tabs, mode toggles, drop-downs, graphs, waveforms, popup menus, tooltips, bypass icons, preset browsers, help/about, confirmation panels, license/diagnostic views, error and loading states, and the update/download banner. A stock JUCE combo box popping over a beautiful hand-drawn plate fails the requirement.

Create **original** illustrations. [Aberrant DSP's SketchCassette II](https://aberrantdsp.com/plugins/sketchcassette/) and [Baby Audio's Super VHS](https://babyaud.io/super-vhs-multi-fx-plugin) are useful category references for playful audio UIs and multi-parameter one-knob behaviour, not assets, trade dress or panel layouts to copy. The previous `Midnight Copper Studio` design in the Boom Bap Mix planning brief is superseded by this request: retain its underlying routing/parameter requirements, then redraw that interface to the new system.

**Style tokens, proposed for art direction** (adjust after contrast and user review): ink `#24304A`; paper `#F8EDCF`; coral `#F47B68`; lemon `#F5C845`; turquoise `#54C5B8`; cobalt `#5588D9`; plum `#8063A9`; grass `#84B66C`. Give each plugin two primary accent colours and one small companion mascot/metaphor, but share typography, control language, header, update icon and status semantics. Transformer palette: yellow/coral body, teal iron traces and blue Class A plate. Keep red reserved for clipping/errors even if a plugin uses coral decoration. Choose a licensed hand-lettered font for headings and a legible companion for numbers and small labels; document the actual font licence. Bake decorative lettering as vector paths only where dynamic localisation/accessibility is unnecessary. A hand-drawn UI still needs crisp `−20.0 dB`, `MID`, `SIDE` and version text.

| Element | Art direction | Interaction requirement |
| --- | --- | --- |
| Unit plate and background | Original uneven cut-paper silhouette, faint graphite/halftone texture, 2–3 nested ink outlines; varied but coherent silhouettes per unit. | Scales without clipping; avoid texture under small text. |
| Main control | Oversized illustrated knob, uneven pointer, bold arc and individually hand-drawn major ticks; preserve exact parameter value text. | Drag, wheel, shift/fine adjustment, double-click reset, typed value and host automation sync. |
| Small controls | Illustrated toggles and sliders, differentiated active/disabled shapes, ink status marks in addition to colour. | Minimum comfortable pointer target and strong focus ring. |
| Preset card | Offset paper card with illustration, readable preset name, previous/next and explicit menu/filter. | Keyboard navigation; preset save/delete/favorite and undo where applicable. |
| Meter and graph | Ink strokes over bright paper/dark inset, discrete labels, clipped indicators. | Stable numerical peak/level readout; curves and legends unambiguous; no animation on audio callback. |
| Shared header | Scalloped/paper-tape header showing unit name, current preset, A/B, bypass and suite update status. | One consistent control position across plugins, with responsive compact fallback. |
| Popups and dialogs | Hand-drawn framed overlays, same font/icon pack, full colour and dark/bright surfaces. | Escape closes; no focus trap; preserve DAW keyboard shortcuts wherever possible. |
| Empty/offline/error states | Small purposeful sketches and plain-language action text. | Missing internet never blocks access to the audio plugin. |

### 5.2 Implementation in the likely C++/JUCE stack

Put colours, spacing, stroke widths, typography, icon vocabulary and component states in a shared **illustrated design-system library**. Draw static art as original layered vector assets (SVG or JUCE paths), with a restricted supported SVG subset; preparse and cache art on the message thread or embed paths at build time. Use a shared `LookAndFeel` for native JUCE widgets, plus accessible custom components for the illustrated controls that need hit testing and animated pointers. Redraw **all** JUCE defaults that may become visible: slider/value text, button, toggle, combo dropdown and item list, scrollbar, tabs, menus, popup callouts, text editor, file chooser framing (OS native file picker may remain native with a clear boundary), progress and tooltips. Never paint a control as an inert background image with invisible coordinates; the control object owns focus, role, label, range and host parameter binding. JUCE's [LookAndFeel tutorial](https://juce.com/tutorials/tutorial_look_and_feel_customisation/), [SVG Drawable](https://docs.juce.com/master/classjuce_1_1Drawable.html), [parameter attachments](https://docs.juce.com/master/classjuce_1_1AudioProcessorValueTreeState.html), [editor resize API](https://docs.juce.com/master/classjuce_1_1AudioProcessorEditor.html) and [accessibility handler](https://docs.juce.com/master/classjuce_1_1AccessibilityHandler.html) establish implementable hooks.

**Intentional irregularity, deterministic geometry.** Use seeded path jitter or authored imperfect vector strokes when generating assets; a knob at the same value should draw the same on every frame, DPI and DAW reload. No per-frame random scribble that looks like noise or causes redraw churn. Separate static background caching from lightweight pointer/meters repaint. Render at native device scale; verify 100%, 125%, 150%, 200% Windows scaling and macOS Retina, plus host-initiated view resizing. The [VST3 editor resize](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Change%2BHistory/3.0.0/Plug%2Bin%2BInterfaces.html) and [content-scale](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Change%2BHistory/3.6.6/IPlugViewContentScaleSupport.html) contracts require cooperation with the host, not just multiplying all bitmap coordinates.

**Density and legibility.** Target a large default editor of roughly **1080×700 logical units** for a complex full panel and roughly **900×600** for a compact one-control plugin, then adapt after actual host screens. Minimum size should show every primary action with no horizontal clipping. Prefer reflow and a scrollable Advanced panel to shrinking text below usable size. Use high contrast for small labels; target W3C's **4.5:1 text contrast**, **3:1 meaningful graphics**, and at least **24×24** pointer targets, preferably **40–44** for frequent actions. W3C [contrast](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum) and [target-size](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum) guidance is an accessibility benchmark for this desktop UI, not a claim of formal WCAG certification. Add keyboard order, focus ring, VoiceOver/Narrator names, reduced-motion preference, text scaling where practical and an optional higher-contrast palette. Decorative scribbles never carry the sole meaning of On/Off, Mid/Side, Clip or Download.

**Per-product drawings.** The design library supplies common components, but each effect gets a bespoke plate, centre illustration and empty-space composition. A full processor such as Boom Bap Mix should get tab-specific panels and custom ink graphs; Transformer gets the signal-path bench; Drum Punch gets a single oversized performance wheel and a shape meter; the spectrum analyzer gets an illustrated plotting grid with precise axes; noise/texture gets a layered illustrated source scene. Products discovered later get a brief and screenshot review before release. Do not apply only a global CSS-like recolour to old panels.

### 5.3 One-knob and preset-led layouts

Treat “one knob” as **one musical macro**, not an empty 1080-pixel rectangle. Reserve roughly **45–60% of main content height** for the hero control and its marked value, with a short, plain-language sentence showing what it does. Place a large illustrative reaction around the knob (e.g. soft snare outline becoming a sharper transient), but the illustration does not pretend to be a measured analyzer. A bottom ribbon holds explicit preset/mode selection, matched compare, bypass, tiny input/output readouts and help. The top strip provides suite identity and updates without overpowering the hero.

For **Drum Punch**, the older concept defines one *bipolar* control with a neutral centre, positive attack/body and negative softening, with Kick/Snare/Break/Bus recipes. Keep that sonic contract; draw the centre detent and ± direction legibly, use a 230–300-unit hero knob at large size, and put the four recipes as four big sketchbook cards. Display `−100 … 0 … +100`, current recipe and a tooltip mapping to attack/body changes. The exact macro curves come from verified DSP, not an invented arbitrary fixed formula.

For an effect whose only meaningful choice is a **preset or model** and there is no honest macro to expose, make the central action a **large illustrated preset carousel**: previous/next arrows, full-size current card with descriptive title and a before/after snapshot, adjacent partially visible cards and an index (`03 / 08`). Add a big `TRY THIS` / `ACTIVE` action only if preview differs from commit; otherwise selection applies immediately with a click-safe crossfade and the UI labels it `ACTIVE`. Do **not** add a decorative fake knob whose movement has no sonic effect. If the effect has both a preset and a macro, place the giant knob beside/over the carousel and keep the categories visibly distinct. A suite manifest `uiLayout: full | heroKnob | presetStage | analyzer` selects templates while retaining bespoke artwork.

Factory preset names are clear and descriptive; folder groups such as Drums, Bass, Samples and Bus are available where relevant, with favorites and a search filter. Left/right keys switch presets only when the preset control has focus; host automation and a held mouse drag cannot be interrupted by a background carousel. Avoid random uncontrolled sound jumps: use an adaptive short crossfade and optional preview mode, preserve reverb/delay tails if a processor has them, and make previous selection recoverable. A preset may change many underlying parameters, but each parameter remains named for the DAW and recallable; parameter IDs remain stable when the preset count changes.

### 5.4 Design-system completion checks

Generate a screenshot sheet for **every retained effect** and every main/secondary page in normal, hover, focus, active, disabled, bypassed, offline-update and update-available states. Include macOS and Windows scaling samples. At one glance a reviewer must identify unit, selected preset, sound-changing knob, current value, bypass, clip and update action. Build a UI component census keyed to actual repo files; fail CI or release review if a standard widget appears in screenshots or the component registry lacks a custom style. Use snapshot comparisons as a visual review aid, not a fragile pixel-perfect proxy for good design. Manually review DAW host chrome, popup placement, keyboard input and screen-reader semantics.

## 6. GitHub update design: from public release to Download button

### 6.1 Versioning and user flow

Publish **one versioned suite installer per platform/architecture** in the **same canonical GitHub repository** as the code, attached to a published GitHub Release. Every effect built for that suite release embeds a common immutable `suiteVersion` (for example `1.4.0`) and its own plugin version/schema. Release tags use a consistent pattern such as `suite-v1.4.0`. Build and installer version, About screen, manifest, release tag and ZIP/PKG/MSI name must agree; CI rejects mismatches. The suite release is the source of truth for the **new installer**, not the default branch's latest commit.

1. A plugin opens normally. Its UI thread asks a shared process-level `UpdateService` to check when a network check is due; the audio thread never sees the service.
2. Query GitHub's public `GET https://api.github.com/repos/OWNER/REPO/releases/latest` for the stable channel. Read `tag_name`, `draft`, `prerelease`, `html_url`, assets, `browser_download_url`, digest and release date. GitHub's `/latest` ignores drafts/prereleases and uses its release-selection rules; the client must still compare **strict parsed semantic versions** and reject same/older versions. GitHub's docs say the latest endpoint is based on release `created_at`, not necessarily a semver maximum, so the publishing workflow must set `make_latest` deliberately and/or the client can enumerate stable published releases and select the highest compatible semver. [GitHub latest-release API](https://docs.github.com/en/rest/releases/releases).
3. If `remote.suiteVersion > local.suiteVersion`, an installer for the **current OS, architecture and channel** exists, and minimum OS/ABI requirements pass, show a coloured `UPDATE 1.4.0` badge in the shared header. Clicking opens a hand-drawn drawer with installed/new version, release summary, release link and **Download installer** button.
4. Download button opens the **exact release asset's browser download URL** in the system browser, or offers the release landing page if the asset link is unavailable. This is a real download action; no placeholder button or hard-coded `/releases/latest/download/...` for an asset name that may change. Do not execute the installer inside a DAW. Text says `Install after closing your DAW, then restart it to load the new plugin`; an already-loaded old process may still show its old embedded version until restart.
5. Add `Check for updates` and `Ignore this version` to the illustrated About menu. A normal automatic check occurs at most once per 24 hours per machine/user, with small random jitter across processes; manual check bypasses the cache. `No connection`, `Rate limited`, `No compatible installer`, `Up to date` and `New version` are distinct UI states.

**Release channels.** Stable is default. An opt-in Beta mode queries the published-release list and filters `prerelease=true` and compatible assets, then compares SemVer including pre-release ordering. Never show an older beta over a newer stable. Ignore arbitrary tags without a published release. There is no embedded personal access token: a public repository's release endpoint supports anonymous reads. GitHub documents **60 unauthenticated requests/hour per public IP**, so the cache, one-check-per-process service and retry/backoff matter, especially on shared networks; an unauthenticated `304` does not have the same no-cost guarantee as authenticated conditional requests. [GitHub rate limits](https://docs.github.com/en/rest/using-the-rest-api/rate-limits-for-the-rest-api) · [conditional requests](https://docs.github.com/en/rest/using-the-rest-api/best-practices-for-using-the-rest-api).

### 6.2 Release metadata and parser contract

GitHub Releases can supply the latest release and assets directly. If the suite needs a **per-plugin compatibility matrix**, attach a tiny versioned `suite-manifest.json` to the *same release*; treat it as untrusted remote data and include a cryptographic signature or compare an asset digest tied to the signed release process. The GitHub release alone is adequate for v1 if all plugins ship together. Sample target manifest (names/URLs are illustrative, not an existing endpoint):

```json
{
  "schema": 1,
  "suite": "boom-bap-effects",
  "suiteVersion": "1.4.0",
  "channel": "stable",
  "sourceTag": "suite-v1.4.0",
  "minimumHostPluginSchema": 2,
  "products": [
    {"id": "transformer", "kind": "effect", "version": "1.0.0"},
    {"id": "drum-punch", "kind": "effect", "version": "1.4.0"}
  ],
  "assets": [
    {"os": "macos", "arch": "arm64", "file": "BoomBapEffects-1.4.0-macOS.pkg", "sha256": "REPLACE_WITH_REAL_64_HEX_SHA256"},
    {"os": "windows", "arch": "x86_64", "file": "BoomBapEffects-1.4.0-Windows-x64.exe", "sha256": "REPLACE_WITH_REAL_64_HEX_SHA256"}
  ]
}
```

Parser requirements: cap response size and redirect count; HTTPS only; fixed GitHub API host and exact expected `OWNER/REPO`; validate JSON schema, UTF-8, SemVer, asset name allowlist and platform/architecture; refuse draft releases and malformed versions; never use arbitrary release-body HTML as UI markup; accept only a known release asset belonging to that returned release; display a short sanitized plain-text summary. GitHub includes `browser_download_url` and an asset digest field in release responses, but never *only* trust an unverified hash supplied by the same compromised remote metadata; signed installers and immutable releases provide stronger independent checks. The UI may show a checksum and link to release notes; if doing an in-app download later, verify signature and digest **before** offering install. [GitHub release asset API](https://docs.github.com/en/rest/releases/assets).

Cache successful response/version and last checked time in a per-user preference file, with bounded expiry; error responses back off for 1–6 hours. Set explicit network timeout (initial design 3 seconds connect, 5 seconds total), cancellation when editor/instance dies, no accumulating detached threads, and no network during host plugin scanning, audio rendering or host state serialization. Offline use consumes no network. Privacy: request public version metadata only; do not transmit DAW project name, local file paths, preset settings, audio, or a device identifier. A small optional `Check automatically` switch can disable background checks without disabling manual Check. JUCE's [URL browser launch](https://docs.juce.com/master/classjuce_1_1URL.html) is a candidate UI integration hook; use the existing repo's HTTP stack if suitable.

**Pseudocode for the logic, not drop-in code:**

```text
onEditorReady:
    if automaticCheckEnabled and cache.isDue(24h plus jitter):
        UpdateService.requestOnceAsync()

onReleaseResponse(release):
    validateOriginAndSchema(release)
    if release.draft or (release.prerelease and channel == stable): return UpToDate
    remote = strictSemVer(release.tag_name after "suite-v")
    if remote <= embeddedSuiteVersion: return UpToDate
    asset = findExactAsset(release.assets, platform, architecture)
    if asset is absent or incompatible: return NoCompatibleInstaller
    return UpdateAvailable(remote, asset.browser_download_url, release.html_url)

onDownloadClick:
    require state == UpdateAvailable and validated GitHub asset URL
    systemBrowser.open(asset.browser_download_url)
```

### 6.3 Build, signing, publication and installer ownership

Create a GitHub Actions release workflow as far as the repository permits: pin actions/dependencies, build/test on macOS and Windows, run VST3 validator and host smoke tests, package only retained effect targets, sign binaries and installers, notarize the macOS distribution where required, generate SHA-256 checksums and an asset inventory, create a draft release, attach **all** final assets and notes, then publish. Prefer GitHub's immutable releases so published tags and assets cannot silently be replaced. Do not mark a release latest until its final platform installers pass smoke tests and are attached. GitHub recommends draft→attach→publish for immutable releases. [GitHub immutable releases](https://docs.github.com/en/code-security/concepts/supply-chain-security/immutable-releases) · [GitHub Actions](https://docs.github.com/en/actions/get-started/understand-github-actions).

For macOS, sign the plugin and installer with appropriate Developer ID identities, use hardened runtime where needed, notarize and staple the distribution; verify Gatekeeper/DAW load on a clean machine. Apple specifically discusses notarizing distributed plugins. For Windows, Authenticode-sign and timestamp the installable EXE/MSI and shipped binary as appropriate; test fresh and upgrade install from a standard user account with explicit administrator elevation when required. **Never replace an in-use plugin binary from the audio process.** [Apple notarization](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) · [Microsoft Authenticode guidance](https://learn.microsoft.com/en-us/windows/win32/seccrypto/time-stamping-authenticode-signatures).

Install to standard VST3 locations and recognize both system and user scopes to avoid two different plugin versions competing for the same class ID. On macOS, user `/Users/<user>/Library/Audio/Plug-ins/VST3/` takes precedence over `/Library/Audio/Plug-ins/VST3/`; on Windows, the user VST3 location can similarly take precedence over the global one. The installer should report and resolve **owned duplicate installations** explicitly. [Steinberg plugin locations](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Locations%2BFormat/Plugin%2BLocations.html).

**Update tests:** mock API responses for older/same/new stable, beta opt-in, malformed tag, an unrelated repository URL, missing or wrong-architecture asset, draft, release published with missing installer, 404, 304, rate limit, timeout, TLS failure and poisoned cache. Open a real test GitHub release's platform asset via the browser once on each OS. Load many instances in a DAW and verify a single background check, no project/transport interruption, and correct old-version display until the host restarts. Validate a clean signed installer on each target OS and a previous-suite upgrade.

## 7. Remove instrument plugins without breaking the effects

**Scope decision:** the suite becomes effects-only. Identify actual MIDI-note-capable or instrument-classified targets, beginning with Bassline Builder and Sample-to-Synth if they exist. Do not delete shared pitch analysis, graphics, DSP, test utilities or sample-loading components merely because an instrument once used them; retain code that effect targets legitimately need. Noise, Sample Match and Master Spectrum are classified from their actual plugin contracts, not their names.

1. Remove instrument product entries from the canonical target manifest, CMake/solution targets, host format configuration, bundle assets, factory-preset index, global navigation, website/docs/release notes for current builds, CI matrix, installer package/receipt/component list, and update manifest. Keep the underlying Git history.
2. Preserve existing **effect** VST3 class IDs, AU identifiers, state schema, parameter IDs and preset locations. Give Transformer freshly generated identifiers. Never silently alias a removed instrument's class ID to an effect: a DAW project might then load the wrong processor.
3. Define prior-version owned instrument paths/identifiers from installed manifests, not filename substring guesses. The upgrade installer removes those known, vendor-owned instrument binaries (macOS VST3/AU, Windows VST3 and any standalone instrument artifacts) **only after** confirming scope/identity. On macOS user and system scopes can coexist; on Windows inspect per-user and global installs. If automatic cleanup cannot establish ownership, give precise manual removal steps and record the limitation rather than deleting third-party files.
4. Keep the user's project files and exported MIDI/WAV untouched. Keep user preset folders initially even when the instrument binary is retired; document how to archive/delete them after project migration. Provide a short `Retired instruments` migration note with last compatible installer, release tag and known project-recall consequence. Optional separate legacy download is fine, but legacy instruments must not be in the current suite installer or current effects catalogue.
5. Test a DAW project with only retained effects before and after upgrade; test an old project with retired instruments and confirm the host reports the plugin missing in the expected way, with no accidental substitute. Confirm a fresh install contains zero instrument class IDs/binaries and a previous-version upgrade has no owned instrument left in supported scopes. Test uninstall and rollback using the actual installer technology rather than assumed file removal.

**Release note language:** “Bassline Builder and Sample-to-Synth are retired from the effects suite. Older projects that use them may require the archived legacy installer; audio effects and their presets keep their existing IDs.” Revise after inventory if the actual shipped instrument list differs.

## 8. Suggested architecture and repository change map

This layout is **proposed**. Map it to actual repo conventions and avoid duplicating existing shared libraries.

```text
repo/
  products.json                      # audited product inventory and packaging ownership
  src/shared/dsp/                   # reusable model utilities, filters, oversampling
  src/shared/ui/illustrated/        # theme, vector assets, controls, layouts
  src/shared/updates/               # async release check, cache, parser, URLs
  src/plugins/transformer/          # unique processor/editor/state/presets
  src/plugins/<retained-effects>/   # keep IDs; draw every screen with shared UI
  assets/illustration/             # original SVGs, source artwork, font licences
  tools/capture/                   # stimulus WAVs, calibration and metadata schema
  tools/analysis/                  # transfer/harmonic/alias/IMD fitting reports
  tests/dsp/                       # channel, routing, calibration, stability
  tests/host/                      # VST3 and session recall/upgrade checks
  tests/update/                    # mocked responses and real-browser smoke test
  installer/                       # exact component ownership/removal logic
  .github/workflows/               # build, test, sign, package, publish
  docs/suite-inventory.md
  docs/transformer-evidence.md     # stage claims, reference data, validation tier
  docs/ui-census.md                # each effect's every panel/control/state
  docs/retired-instruments.md
```

If implemented with JUCE, bind controls through `AudioProcessorValueTreeState`, store independent L/R (or A/B) parameters and schema version, and use `getStateInformation`/`setStateInformation` for all sound-changing and UI-selection state. [JUCE state tutorial](https://juce.com/tutorials/tutorial_audio_processor_value_tree_state/). Unique processor IDs and compatibility matter for DAW project recall. [Steinberg plugin class-ID guidance](https://steinbergmedia.github.io/vst3_dev_portal/pages/FAQ/Miscellaneous.html).

**Public-source licence gate:** verify the current framework licence *before* publishing source and binaries. JUCE 9 offers a commercial licensing route or AGPLv3 terms, which have consequences for distributing code and binaries; merely making a GitHub repository public does not decide the licence automatically. The VST3 SDK since 3.8 is MIT licensed, subject to its notices and optional VST trademark rules. Review third-party DSP code, vector/font licences, samples and brand/trade-dress presentation. Using the generic plugin name `Transformer` and original artwork reduces confusion, but any claim of official TK Audio association would require permission. [JUCE licence overview](https://juce.com/get-juce/) · [VST3 licence](https://steinbergmedia.github.io/vst3_dev_portal/pages/VST%2B3%2BLicensing/VST3%2BLicense).

## 9. Build order, reviewable deliverables and gates

| Phase | Work | Concrete exit condition |
| --- | --- | --- |
| **0. Audit and baseline** | Get repo, target/UID matrix, product screenshots, package list, old release structure and a pinned working build. Archive a DAW project with existing effects. | Inventory and baseline playback/recall are demonstrably reproducible. |
| **1. Release and retirement skeleton** | Assign new Transformer IDs; remove actual instrument targets from new builds; define suite version manifest and installer ownership. | Clean build discovers effects only; old effect sessions load; old instrument project behaviour is documented. |
| **2. Transformer prototype** | Add graph with real switches, A/B and M/S, simple distinct TX/Sat/Ge/Class A candidates, trim/blend, fixed latency, generic temporary UI. | Routing/bypass/automation/null/CPU tests pass; four stages sound and measure differently. |
| **3. Physical reference capture** | Acquire a unit, calibrate interface, capture switching matrix, level/frequency/knob and music corpus. Digitize manufacturer charts with uncertainty labels. | Measurements and held-out captures are versioned and independently repeatable. If hardware unavailable, label the stage Manufacturer-guided. |
| **4. Model fitting and tests** | Fit transformer LF behaviour, passive odd/even, germanium high-end/asymmetry, Class A/HF; choose oversampling and CPU design. | Published evidence table and proposed response/alias/stability gates pass or discrepancies are listed. |
| **5. Illustrated system** | Original art, reusable control components, one-knob hero, preset stage, full Transformer panel, redraw every effect view. | Complete UI census, screenshot review and keyboard/accessibility/scale checks pass. |
| **6. Release check and installer** | Async GitHub Releases client, suite badge and Download action; sign/package/notarize where applicable; old instrument cleanup; CI release workflow. | Update state matrix, real browser action, previous-version upgrade and clean-install matrices pass. |
| **7. Qualification and public release** | Studio One/MPC and secondary host checks, mono/stereo, sample-rate/CPU load, project recall, offline render, documentation/licences. | Release created as draft with final assets, verified on clean OS images, then published; no unsupported “exact hardware clone” claim. |

These phases have deliberately distinct gates. Physical comparison may take weeks and require access to the unit; UI and release engineering can progress independently once the audio graph and parameter contract exist. Suggested scope is **multiple engineering iterations over several months**, with actual effort adjusted to repo readiness and reference hardware availability. An agent should not skip the audit, measurement and host gates merely because it can produce a plausible UI screenshot.

### Test matrix worth automating or explicitly running

| Area | Required cases |
| --- | --- |
| Signal identity | Silence, impulse, low-level sine, channel bypass, TX/Sat/Ge/Class A each off, Even off/on with Sat off, HF off/on with Class A off, Blend 0, output unity, phase-aligned wet/dry. |
| Stereo and M/S | Mono in stereo, L only, R only, identical channels, hard pan, side-only and anti-phase material; switch routing under sustained audio; Class A remains after decode. |
| Drive interaction | TX knob versus bass bump/H2/H3 and high harmonics; Gain increasing Sat and Ge response; Trim ahead of Blend; Class A audible with upstream Blend 0. |
| Distortion quality | H2–H7, 30/60/100/1000 Hz, IMD, multi-tone, alias residual versus high-rate reference, DC drift and recovery under seconds of sub-bass. |
| Runtime | 44.1/48/96 kHz, small/large buffer, many instances, offline faster-than-real-time render, host suspend/restart, rapid automation, preset change mid-transient, corrupted state and version migration. |
| UI | Every effect/secondary panel at normal/minimum and common scale factors, keyboard/fine controls, reader labels, colour-blind status, no stock popups, long names, download/error states. |
| Delivery | Native hosts on Mac/Windows, signature/notarization, fresh vs upgrade install, duplicate user/system copies, effects-only manifest, old effects project recall and retired instrument migration. |

Use Steinberg's [VST3 validator](https://steinbergmedia.github.io/vst3_dev_portal/pages/What%2Bis%2Bthe%2BVST%2B3%2BSDK/Validator.html) in the release qualification. A passing validator does not replace actual Studio One and MPC sessions.

## 10. Copy-and-paste instruction for a coding agent

> Work in my existing GitHub audio-plugin suite repository. Read this entire specification, current `AGENTS.md`, build files, release workflow, existing plugin IDs, installer contents and prior version history. First commit an audited `suite-inventory.md` listing every real effect/instrument target, every GUI page and every installed asset; do not assume older planning documents reflect current code. Preserve the existing effect class IDs, parameters, presets and project recall.
>
> Build a **new standalone effect** named `Transformer` with new stable IDs, implementing the TK Audio Transformer **documented topology**: TX transformer stage, +20 dB Gain, passive Sat with Even switch, germanium stage, −20…0 dB Trim, harmonic Blend, optional Mid/Side with independent channel controls, and Class A after decoding with its own HF switch and complete channel bypass. Keep physical facts separate from DSP hypotheses. Do not call it an exact clone until measured reference tests pass. Use reference measurements to tune LF harmonic behaviour, 30 Hz bump, asymmetry and tone, and save evidence for every numerical claim. Provide all signal, automation, recall and host tests in §§3–4 and §9.
>
> Redraw **every retained effect** and its secondary dialogs in one original colourful hand-drawn design system. Every visible element must participate: controls, labels, menus, meters, graphs, popup states and the shared header. Give one-knob effects a giant honest musical control with legible value, spacious illustrated response and large preset cards. Give preset-only effects a large interactive preset carousel instead of a fake knob. Make the entire thing resizable, keyboard-operable, readable and performant.
>
> In every effect header, check the same repository's **published GitHub Releases** for a newer compatible **suite installer**, on a worker outside audio processing. Compare strict SemVer, filter channel/OS/arch, cache and back off. If newer, show version, release notes and a real **Download installer** button opening that release's correct installer asset in the system browser. Never install or modify a loaded plugin from the DAW. Implement signed, immutable release packaging and verify real clean/upgrade installs.
>
> Remove all **actual instrument targets** from the current effects suite, including Bassline Builder and Sample-to-Synth if present. Update target manifests, CI, catalogue, presets index and installer ownership; carefully remove only owned legacy binaries on upgrade while preserving user presets/projects. Never reuse an instrument class ID or silently substitute an effect into an old project.
>
> Work phase by phase. For each phase, provide source changes, screenshots/audio captures where relevant, commands and results of meaningful tests, unresolved measurement assumptions and the next release gate. Declare the repository-specific decisions made in phase 0. Publish only after source licences, signing, host checks, matching evidence and all acceptance criteria have been reviewed.

## Sources and evidence distinctions

**Manufacturer evidence:** [TK Audio product](https://www.tkaudio.se/product/transformer/) · [TK Audio manual](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-manual.pdf) · [TK Audio signal flow](https://www.tkaudio.se/wp-content/uploads/2026/01/Transformer-flow-scaled.png) · [official plot links on product page](https://www.tkaudio.se/product/transformer/).

**DSP methods and physical context:** [Jensen transformer FAQ](https://www.jensen-transformers.com/faq/) · [Paiva et al., real-time transformer emulation](https://link.springer.com/article/10.1155/2011/347645) · [Holters and Zölzer, Jiles–Atherton transformer simulation](https://www.dafx.de/paper-archive/details/S76rs5EkqeCL6m2FH0TDaQ) · [Parker et al., nonlinear anti-aliasing](https://www.dafx.de/paper-archive/2016/dafxpapers/20-DAFx-16_paper_41-PN.pdf).

**Implementation and distribution:** [JUCE UI tutorial](https://juce.com/tutorials/tutorial_look_and_feel_customisation/) · [JUCE plugin state](https://juce.com/tutorials/tutorial_audio_processor_value_tree_state/) · [Steinberg plugin locations](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical%2BDocumentation/Locations%2BFormat/Plugin%2BLocations.html) · [GitHub release API](https://docs.github.com/en/rest/releases/releases) · [GitHub immutable releases](https://docs.github.com/en/code-security/concepts/supply-chain-security/immutable-releases) · [Apple notarization](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) · [Microsoft signing](https://learn.microsoft.com/en-us/windows/win32/seccrypto/time-stamping-authenticode-signatures).

**Inference labels:** Statements under “documented” trace to TK Audio's text; numerical UI sizes, product palettes, capture matrix, model equations, fitting tolerances, release cadence and repository paths are **proposed design choices**. The exact circuit and the current suite repository remain unverified until physical measurement and repository access, respectively.

