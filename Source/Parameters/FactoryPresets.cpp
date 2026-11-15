#include "FactoryPresets.h"
#include "ParameterIds.h"

namespace bbm
{
namespace
{
using S = ParamSet;

PresetDef P (int mode, const char* name, const char* description, std::vector<ParamSet> values)
{
    return { name, description, mode, std::move (values) };
}
}

const std::vector<PresetDef>& factoryPresets()
{
    using namespace ids;
    static const std::vector<PresetDef> all = {
        P (0, "Clean / Neutral", "Nearly unprocessed drum bus.", {}),
        P (0, "Clean Glue", "Light linked VCA glue, about 1-2 dB on a hot bus.", { { drumGlueOn, 1.f }, { drumGlue, 0.28f }, { drumGlueThreshold, -20.f }, { drumGlueRatio, 2.f }, { drumGlueAttack, 30.f }, { drumGlueRelease, 140.f }, { drumGlueMakeup, 1.2f } }),
        P (0, "90s East Coast Punch", "Snare crack, short glue, controlled low weight.", { { drumPunch, 0.66f }, { drumSnap, 0.58f }, { drumWeight, 0.34f }, { drumGlueOn, 1.f }, { drumGlue, 0.4f }, { drumGlueRatio, 3.f }, { drumGlueAttack, 18.f }, { drumPresenceDb, 1.5f }, { drumAirDb, -1.5f } }),
        P (0, "Dusty Break", "Soft top, tape, and a moderate sampler path.", { { drumDust, 0.62f }, { drumWarmth, 0.4f }, { drumSamplerMode, 2.f }, { drumSamplerBits, 12.f }, { drumSamplerRate, 22050.f }, { drumSamplerMix, 0.45f }, { drumColourMode, 1.f }, { drumColourDrive, 0.28f }, { drumAirDb, -3.f } }),
        P (0, "Underground Hard", "Forward low-mid, transformer, parallel crush.", { { drumPunch, 0.48f }, { drumWeight, 0.42f }, { drumCrush, 0.55f }, { drumCrushDrive, 0.4f }, { drumCrushMix, 0.35f }, { drumColourMode, 2.f }, { drumColourDrive, 0.46f }, { drumGlueOn, 1.f }, { drumGlueRatio, 4.f }, { drumGlueThreshold, -22.f } }),
        P (0, "Modern Boom Bap", "Clearer top, light transparent VCA.", { { drumPunch, 0.32f }, { drumSnap, 0.28f }, { drumGlueOn, 1.f }, { drumGlue, 0.22f }, { drumGlueRatio, 1.6f }, { drumGlueAttack, 25.f }, { drumAirDb, 1.2f }, { drumWarmth, 0.18f } }),
        P (0, "SP-Inspired", "Dark reconstruction, not a hardware clone.", { { drumDust, 0.72f }, { drumSamplerMode, 2.f }, { drumSamplerBits, 12.f }, { drumSamplerRate, 26040.f }, { drumSamplerMix, 0.7f }, { drumAirDb, -4.f }, { drumTight, 0.2f } }),
        P (0, "Magnetic Tight Knock", "Narrow flux window and a fast VCA.", { { drumMagOn, 1.f }, { drumMagRouting, 0.f }, { drumMagFlux, 2.f }, { drumMagIntensity, 0.55f }, { drumMagTiming, 1.f }, { drumMagThreshold, -16.f }, { drumMagRatio, 3.f }, { drumSnap, 0.35f } }),
        P (0, "Magnetic Wide Punch", "Wide Eisen window, moderate drive.", { { drumMagOn, 1.f }, { drumMagFlux, 0.f }, { drumMagIntensity, 0.42f }, { drumMagTiming, 4.f }, { drumMagThreshold, -18.f }, { drumPunch, 0.4f }, { drumWeight, 0.3f } }),
        P (0, "Magnetic Break Smasher", "Aggressive VCA drive into flux. Watch the level.", { { drumMagOn, 1.f }, { drumMagIntensity, 0.82f }, { drumMagMakeup, 6.f }, { drumMagRatio, 6.f }, { drumMagThreshold, -24.f }, { drumMagTiming, 2.f }, { drumMagOutput, -3.f }, { drumCrush, 0.25f } }),
        P (0, "Flux-Only Drums", "Transient rounding without the magnetic VCA.", { { drumMagOn, 1.f }, { drumMagRouting, 1.f }, { drumMagIntensity, 0.5f }, { drumMagFlux, 1.f }, { drumGlueOn, 0.f } }),
        P (0, "Hat Softener", "Pulls harsh high sustain back.", { { drumAirDb, -6.f }, { drumHighSustain, -0.45f }, { drumDust, 0.28f }, { drumSnap, 0.1f } }),
        P (0, "Kick Weight", "Low shelf and a little low-band body, no runaway sub.", { { drumWeight, 0.72f }, { drumKickDb, 2.5f }, { drumKickHz, 70.f }, { drumTight, 0.22f }, { drumLowBody, 0.25f } }),
        P (0, "Parallel Crush Bus", "Time-aligned crush under a cleaner dry drum.", { { drumCrush, 0.7f }, { drumCrushDrive, 0.62f }, { drumCrushMix, 0.32f }, { drumCrushTone, 0.62f }, { oversampling, 1.f } }),
        P (0, "Tight Pocket", "Shorter low and mid sustain, quicker glue.", { { drumTight, 0.78f }, { drumLowDecay, -0.35f }, { drumGlueOn, 1.f }, { drumGlueAttack, 10.f }, { drumGlueRelease, 80.f }, { drumGlueRatio, 2.5f } }),
        P (0, "Warm Transformer Glue", "Transformer colour with an easy VCA.", { { drumWarmth, 0.58f }, { drumColourMode, 2.f }, { drumColourDrive, 0.4f }, { drumGlueOn, 1.f }, { drumGlue, 0.33f }, { drumGlueMakeup, 1.f }, { oversampling, 1.f } }),
        P (0, "Pushed Drum Bus", "Drive the input, then trim the output back down.", { { inputDb, 6.f }, { outputDb, -4.f }, { drumPunch, 0.4f }, { drumGlue, 0.3f }, { drumGlueOn, 1.f } }),
        P (0, "Soft Soul Kit", "Round low end, a little dust, no crunch.", { { drumWeight, 0.28f }, { drumDust, 0.22f }, { drumWarmth, 0.36f }, { drumSnap, 0.12f }, { drumTight, 0.18f } }),
        P (0, "Crisp Snare Forward", "Snap and air, weight held back.", { { drumSnap, 0.7f }, { drumPunch, 0.45f }, { drumWeight, 0.12f }, { drumAirDb, 1.8f }, { drumDust, 0.08f } }),
        P (0, "Dry Knock", "Almost dry, just enough punch to sit in front.", { { drumPunch, 0.38f }, { drumTight, 0.46f }, { mix, 0.72f } }),
        P (0, "Night Session Drums", "Dark top, warm body, light glue.", { { drumDust, 0.4f }, { drumWarmth, 0.48f }, { drumAirDb, -2.5f }, { drumGlue, 0.24f }, { drumGlueOn, 1.f } }),
        P (0, "Open Break", "Longer body, softer snap, a little crush.", { { drumTight, 0.08f }, { drumWeight, 0.36f }, { drumCrush, 0.22f }, { drumSnap, 0.16f }, { drumWarmth, 0.2f } }),
        P (0, "Club Weight", "Low weight and punch, output eased back.", { { drumWeight, 0.66f }, { drumPunch, 0.42f }, { outputDb, -2.f }, { drumGlueOn, 1.f }, { drumGlue, 0.34f } }),
        P (0, "Half Wet Colour", "The mix knob leaves half the dry drums in place.", { { drumWarmth, 0.5f }, { drumDust, 0.3f }, { mix, 0.5f }, { drumPunch, 0.25f } }),

        P (1, "Clean / Neutral", "Full bass role, dry, no generated noise.", {}),
        P (1, "Classic Warm Chop", "Tape and transformer density, separate bass.", { { sampleWarmth, 0.46f }, { sampleColourMode, 1.f }, { sampleColourDrive, 0.32f }, { sampleBassRole, 0.f }, { sampleTilt, -1.2f }, { samplePocket, 0.2f } }),
        P (1, "Dusty 12-Bit", "Converter grain and a mild post filter.", { { sampleDust, 0.7f }, { sampleSamplerMode, 2.f }, { sampleSamplerBits, 12.f }, { sampleSamplerRate, 22050.f }, { sampleSamplerMix, 0.62f }, { sampleFilter, 0.28f } }),
        P (1, "Filtered Soul", "Broad mids, rounded top, musical low cut.", { { sampleFilter, 0.48f }, { sampleLpf, 6500.f }, { sampleBody, 0.35f }, { sampleTilt, -0.8f }, { sampleBassRole, 0.f } }),
        P (1, "Smoky Rhodes", "Low-rate flutter and a short crate room.", { { sampleWobble, 0.34f }, { sampleWow, 0.22f }, { sampleWarmth, 0.4f }, { sampleSpace, 0.22f }, { sampleRevMode, 0.f }, { sampleRevSend, 0.18f }, { sampleRevDecay, 0.45f }, { sampleRevReturn, 0.35f } }),
        P (1, "Jazz Basement", "Restricted highs and a narrower centre.", { { sampleFilter, 0.55f }, { sampleLpf, 5200.f }, { sampleVinyl, 0.18f }, { sampleWidth, 0.15f }, { sampleStereoWidth, 0.75f }, { sampleBassRole, 0.f } }),
        P (1, "Horn Stab Bite", "Attack kept, presence managed, tight room.", { { samplePresence, 1.8f }, { sampleFilter, 0.15f }, { sampleSpace, 0.16f }, { sampleRevMode, 0.f }, { sampleRevSend, 0.14f }, { sampleRevDecay, 0.35f }, { sampleRevHpf, 250.f } }),
        P (1, "Piano Chop Knock", "Hammer control and a little tape.", { { sampleBody, 0.3f }, { sampleWarmth, 0.36f }, { sampleColourMode, 1.f }, { sampleColourDrive, 0.26f }, { sampleDynOn, 1.f }, { sampleDynThreshold, -16.f }, { sampleDynAttack, 12.f } }),
        P (1, "String Crate", "Gentle width and low-mid cleanup.", { { sampleWidth, 0.42f }, { sampleStereoWidth, 1.25f }, { sampleHpf, 90.f }, { sampleBodyDb, -1.5f }, { sampleSpace, 0.18f }, { sampleRevSend, 0.12f }, { sampleRevDecay, 0.8f } }),
        P (1, "Vocal Flip", "Presence control and a tempo echo.", { { samplePresence, -1.2f }, { sampleSpace, 0.3f }, { sampleDelSync, 1.f }, { sampleDelDivision, 1.f }, { sampleDelSend, 0.22f }, { sampleDelFeedback, 0.22f }, { sampleDelMode, 2.f }, { sampleDelReturn, 0.32f } }),
        P (1, "Cassette Night", "Bandwidth, hiss and warble, opt-in and bounded.", { { sampleFilter, 0.62f }, { sampleVinyl, 0.45f }, { sampleWobble, 0.4f }, { sampleWow, 0.3f }, { sampleFlutter, 0.28f }, { sampleLpf, 6000.f } }),
        P (1, "Old Rack Sampler", "Narrower bandwidth, rack-style filter.", { { sampleSamplerMode, 3.f }, { sampleSamplerRate, 18000.f }, { sampleSamplerBits, 12.f }, { sampleSamplerMix, 0.55f }, { sampleFilter, 0.4f } }),
        P (1, "SP-Style Resample", "SP-inspired quantise and alias, blended.", { { sampleDust, 0.66f }, { sampleSamplerMode, 2.f }, { sampleSamplerBits, 12.f }, { sampleSamplerRate, 26040.f }, { sampleSamplerMix, 0.58f } }),
        P (1, "Warm MPC Style", "Softer converter and musical tone.", { { sampleSamplerMode, 1.f }, { sampleSamplerBits, 12.f }, { sampleSamplerRate, 30000.f }, { sampleSamplerMix, 0.4f }, { sampleWarmth, 0.34f }, { sampleBody, 0.22f } }),
        P (1, "Sample With Bass", "Low end stays, mono bass, light pocket.", { { sampleBassRole, 1.f }, { sampleMonoHz, 90.f }, { samplePocket, 0.25f }, { sampleHpf, 28.f } }),
        P (1, "Sample Without Bass", "Confident HPF so a separate bass can own the bottom.", { { sampleBassRole, 0.f }, { sampleHpf, 140.f }, { sampleBody, 0.2f } }),
        P (1, "Clean Golden Era", "Controlled and mostly dry, with air left intact.", { { samplePocket, 0.18f }, { sampleWarmth, 0.16f }, { sampleBassRole, 2.f }, { samplePresence, 0.6f } }),
        P (1, "Late-Night Narrow Mono", "Deliberate narrow centre, dry.", { { sampleStereoWidth, 0.15f }, { sampleWidth, 0.1f }, { sampleFilter, 0.22f }, { sampleWarmth, 0.2f } }),
        P (1, "Tape Echo Chop", "Filtered saturated repeats.", { { sampleDelMode, 0.f }, { sampleDelSend, 0.34f }, { sampleDelFeedback, 0.28f }, { sampleDelLpf, 4200.f }, { sampleDelReturn, 0.36f }, { sampleWarmth, 0.2f }, { sampleSpace, 0.2f } }),
        P (1, "Dry 90s Crate Room", "Short room, high-passed return, no echo.", { { sampleRevMode, 0.f }, { sampleRevDecay, 0.4f }, { sampleRevSend, 0.2f }, { sampleRevReturn, 0.28f }, { sampleRevHpf, 220.f }, { sampleRevLpf, 7000.f }, { sampleDelSend, 0.f } }),
        P (1, "Rack Plate Vocal", "Compact plate plus a ducked eighth echo.", { { sampleRevMode, 1.f }, { sampleRevDecay, 0.9f }, { sampleRevSend, 0.18f }, { sampleRevReturn, 0.3f }, { sampleDelDivision, 1.f }, { sampleDelSend, 0.16f }, { sampleDelFeedback, 0.18f } }),
        P (1, "Horn Slap", "70-110 ms slap, narrow and quiet.", { { sampleDelMode, 3.f }, { sampleDelSync, 0.f }, { sampleDelTime, 90.f }, { sampleDelFeedback, 0.08f }, { sampleDelSend, 0.28f }, { sampleDelReturn, 0.3f }, { sampleStereoWidth, 0.7f } }),
        P (1, "Dusty Digital Ambience", "Short grainy room, not a hall.", { { sampleRevMode, 2.f }, { sampleRevDecay, 0.32f }, { sampleRevSend, 0.2f }, { sampleDust, 0.25f }, { sampleRevReturn, 0.26f } }),
        P (1, "Gated Stab", "Obvious gated tail for punctuations.", { { sampleRevMode, 4.f }, { sampleRevDecay, 0.4f }, { sampleRevSend, 0.3f }, { sampleRevReturn, 0.34f } }),
        P (1, "Multi-Head Night Session", "Three-head style echo, sparse and dark.", { { sampleDelMode, 1.f }, { sampleDelSend, 0.26f }, { sampleDelFeedback, 0.24f }, { sampleDelLpf, 3600.f }, { sampleWow, 0.12f }, { sampleDelReturn, 0.3f } }),
        P (1, "Chopped Dub Throw", "Dark quarter-note delay, feedback still bounded.", { { sampleDelMode, 5.f }, { sampleDelDivision, 3.f }, { sampleDelSend, 0.3f }, { sampleDelFeedback, 0.42f }, { sampleDelLpf, 2800.f }, { sampleDelReturn, 0.28f } }),
        P (1, "Reverse Bloom Transition", "Causal bloom, not a true reverse of future audio.", { { sampleRevMode, 6.f }, { sampleRevSend, 0.34f }, { sampleRevDecay, 0.7f }, { sampleRevReturn, 0.4f } }),
        P (1, "90s Filtered Bass Trick", "A lowpassed lane from the lows that are actually there.", { { sampleBassRole, 1.f }, { sampleBassLane, 0.55f }, { sampleBassLaneHz, 140.f }, { sampleMonoHz, 100.f } }),
        P (1, "Sparse 1993 Mix", "Forward mids, almost no reverb.", { { sampleFilter, 0.18f }, { samplePresence, 1.2f }, { sampleRevSend, 0.04f }, { sampleHpf, 80.f }, { samplePocket, 0.15f } }),
        P (1, "Basement Amp Chop", "Amp grit and a narrow cabinet, mostly dry.", { { sampleColourMode, 4.f }, { sampleColourDrive, 0.48f }, { sampleColourMix, 0.55f }, { sampleStereoWidth, 0.55f }, { oversampling, 1.f } }),
        P (1, "ASR MultiFX Chorus", "Subtle chorus and a short room.", { { sampleModMode, 1.f }, { sampleModRate, 0.35f }, { sampleModDepth, 0.28f }, { sampleModMix, 0.22f }, { sampleRevMode, 0.f }, { sampleRevSend, 0.12f }, { sampleRevDecay, 0.5f } }),
        P (1, "Rack Pitch-Shift Echo", "Grainy octave-down repeats, dry source stays put.", { { sampleDelMode, 2.f }, { sampleDelPitch, 0.55f }, { sampleDelSend, 0.24f }, { sampleDelFeedback, 0.2f }, { sampleDelReturn, 0.26f } }),
        P (1, "Crate Record-Speed", "12-bit bandwidth and pitch-colour, not a time-stretch.", { { sampleSamplerMode, 2.f }, { sampleSamplerRate, 20000.f }, { sampleSamplerBits, 12.f }, { sampleSamplerMix, 0.5f }, { sampleWobble, 0.18f }, { sampleFilter, 0.3f } }),
        P (1, "1993 Plate Accent", "Small plate, filtered return.", { { sampleRevMode, 1.f }, { sampleRevDecay, 0.7f }, { sampleRevSend, 0.16f }, { sampleRevHpf, 240.f }, { sampleRevLpf, 6000.f }, { sampleRevReturn, 0.24f } }),
        P (1, "Prime-Time-Style Slap", "Short digital slap, dry sample intact.", { { sampleDelMode, 3.f }, { sampleDelSync, 0.f }, { sampleDelTime, 110.f }, { sampleDelFeedback, 0.06f }, { sampleDelSend, 0.2f }, { sampleDelReturn, 0.22f } }),
        P (1, "E-Mu-Style Lowpass Focus", "Controlled low-pass with a warm mid.", { { sampleFilter, 0.58f }, { sampleLpf, 4200.f }, { sampleBody, 0.4f }, { sampleWarmth, 0.22f } }),
        P (1, "Dry Drum-Friendly Soul", "High-pass, no reverb, a little desk tone.", { { sampleBassRole, 0.f }, { sampleHpf, 160.f }, { sampleRevSend, 0.f }, { sampleDelSend, 0.f }, { sampleWarmth, 0.24f }, { sampleColourMode, 2.f }, { sampleColourDrive, 0.18f } }),
        P (1, "Source Patina Keeper", "Leave the printed room; optional light wear.", { { sampleVinyl, 0.08f }, { sampleRevSend, 0.f }, { sampleFilter, 0.08f }, { sampleWarmth, 0.12f } }),
        P (1, "Phasey Keys Rack", "Restrained phase motion, mono-check friendly.", { { sampleModMode, 2.f }, { sampleModMix, 0.28f }, { sampleModRate, 0.18f }, { sampleModDepth, 0.4f }, { sampleBodyDb, -1.f }, { sampleMonoHz, 80.f } }),
        P (1, "Magnetic Sample Glue", "Magnetic Dynamics before the space sends.", { { sampleMagOn, 1.f }, { sampleMagIntensity, 0.28f }, { sampleMagThreshold, -20.f }, { sampleMagRatio, 2.f }, { sampleMagTiming, 5.f }, { sampleWarmth, 0.15f } }),
        P (1, "Magnetic Flux Chop", "Flux rounding with the VCA quiet.", { { sampleMagOn, 1.f }, { sampleMagIntensity, 0.6f }, { sampleMagFlux, 2.f }, { sampleMagThreshold, -12.f }, { sampleMagRatio, 1.2f }, { sampleDust, 0.2f } }),
        P (1, "Magnetic Wide Sample", "Wide window, low intensity, musical.", { { sampleMagOn, 1.f }, { sampleMagFlux, 0.f }, { sampleMagIntensity, 0.36f }, { sampleMagTiming, 6.f }, { sampleBody, 0.2f } }),
        P (1, "Magnetic Transformer Sample", "Makeup drives the single output transformer.", { { sampleMagOn, 1.f }, { sampleMagMakeup, 5.f }, { sampleMagIntensity, 0.22f }, { sampleMagOutput, -2.f }, { oversampling, 1.f } }),
        P (1, "Pushed Sample", "Hot input, output trimmed, warmth doing the colour.", { { inputDb, 5.f }, { outputDb, -3.5f }, { sampleWarmth, 0.4f }, { sampleDust, 0.18f } }),
        P (1, "Airy Chop", "Open top, light filter, a little width.", { { sampleFilter, 0.08f }, { samplePresence, 1.6f }, { sampleWidth, 0.36f }, { sampleDust, 0.1f } }),
        P (1, "Close and Dry", "No space, a touch of body, mix fully wet.", { { sampleSpace, 0.f }, { sampleBody, 0.28f }, { sampleWarmth, 0.14f }, { mix, 1.f } }),
        P (1, "Heavy Vinyl", "Wear, wobble, and a closed top.", { { sampleVinyl, 0.55f }, { sampleWobble, 0.32f }, { sampleFilter, 0.46f }, { sampleWarmth, 0.24f } }),
        P (1, "Soft Keys", "Round body, slow warmth, narrow centre.", { { sampleBody, 0.42f }, { sampleWarmth, 0.38f }, { sampleWidth, 0.12f }, { sampleFilter, 0.2f } }),
        P (1, "Radio Distance", "Dark, dusty, and pulled back with the mix knob.", { { sampleFilter, 0.52f }, { sampleDust, 0.34f }, { mix, 0.62f }, { sampleWarmth, 0.2f } }),

        P (2, "Clean / Neutral", "Open filter, no harmonics, no ducking.", {}),
        P (2, "1991 Filtered Record Bass", "Narrow record LPF as a starting point, not a detector.", { { bassSource, 0.f }, { bassCutoff, 180.f }, { bassFilter, 0.15f }, { bassWeight, 0.35f }, { bassMonoHz, 120.f } }),
        P (2, "Pete-Style Filtered Low End", "Inspired by the filtered-record trick, not an endorsement.", { { bassSource, 0.f }, { bassCutoff, 200.f }, { bassReso, 1.3f }, { bassWeight, 0.48f }, { bassWarmth, 0.22f }, { bassThump, 0.18f } }),
        P (2, "Deep Soul Vinyl", "Round low shelf and gentle tape.", { { bassWeight, 0.55f }, { bassWarmth, 0.4f }, { bassColourMode, 1.f }, { bassColourDrive, 0.3f }, { bassSource, 0.f }, { bassCutoff, 240.f } }),
        P (2, "45-to-33 Sample Weight", "Tonal approximation. It does not time-stretch.", { { bassSamplerMode, 1.f }, { bassSamplerRate, 24000.f }, { bassSamplerBits, 12.f }, { bassSamplerMix, 0.35f }, { bassWeight, 0.4f }, { bassFilter, 0.2f } }),
        P (2, "Dusty 12-bit Bass", "Gritty conversion on the existing bass.", { { bassGrit, 0.55f }, { bassSamplerMode, 2.f }, { bassSamplerBits, 12.f }, { bassSamplerRate, 22050.f }, { bassSamplerMix, 0.5f } }),
        P (2, "SP-Style Filtered Output", "Dark output and a little sampler edge.", { { bassFilter, 0.45f }, { bassCutoff, 280.f }, { bassGrit, 0.3f }, { bassWarmth, 0.2f } }),
        P (2, "SP-Style Raw Bass", "More converter, less polish.", { { bassGrit, 0.62f }, { bassSamplerMix, 0.6f }, { bassSamplerBits, 12.f }, { bassColourDrive, 0.15f } }),
        P (2, "S950-Inspired Warm Filter", "Broad warm cutoff, not a clone.", { { bassFilter, 0.38f }, { bassCutoff, 700.f }, { bassWarmth, 0.36f }, { bassBody, 0.28f }, { bassSource, 1.f } }),
        P (2, "Golden Era Mono Foundation", "Mono low and a stable level.", { { bassMonoHz, 140.f }, { bassDynOn, 1.f }, { bassDynThreshold, -18.f }, { bassDynRatio, 2.5f }, { bassWeight, 0.3f } }),
        P (2, "Jazz Upright Soft Pluck", "Finger noise kept, body rounded.", { { bassSource, 2.f }, { bassPluck, 0.45f }, { bassPluckAmt, 0.35f }, { bassWarmth, 0.25f }, { bassCutoff, 2200.f }, { bassTight, 0.15f } }),
        P (2, "Jazz Upright Heavy Wood", "More body, slower decay.", { { bassSource, 2.f }, { bassBody, 0.55f }, { bassWeight, 0.4f }, { bassDecayAmt, 0.2f }, { bassWarmth, 0.3f } }),
        P (2, "Jazz Club Low End", "Upright start with a gentle low shelf.", { { bassSource, 2.f }, { bassWeight, 0.48f }, { bassCutoff, 1600.f }, { bassDynOn, 1.f }, { bassDynRatio, 1.8f } }),
        P (2, "Smooth Electric Fingers", "Electric start, round and even.", { { bassSource, 1.f }, { bassWarmth, 0.32f }, { bassBody, 0.3f }, { bassDynOn, 1.f }, { bassDynAttack, 25.f }, { bassCutoff, 3500.f } }),
        P (2, "Round Flatwound Bass", "Soft top, transformer weight.", { { bassSource, 1.f }, { bassFilter, 0.28f }, { bassColourMode, 2.f }, { bassColourDrive, 0.28f }, { bassWarmth, 0.34f } }),
        P (2, "Dirty Electric DI", "More grit, still an effect on the recorded bass.", { { bassSource, 1.f }, { bassGrit, 0.58f }, { bassColourMode, 3.f }, { bassColourDrive, 0.4f }, { oversampling, 1.f } }),
        P (2, "Vintage Small Cab", "Amp and a narrow cabinet band.", { { bassColourMode, 4.f }, { bassColourDrive, 0.46f }, { bassColourMix, 0.6f }, { bassFilter, 0.22f }, { oversampling, 1.f } }),
        P (2, "Tube DI Roundness", "Odd-harmonic tube colour at a sane level.", { { bassColourMode, 3.f }, { bassColourDrive, 0.34f }, { bassWarmth, 0.4f }, { bassBody, 0.22f } }),
        P (2, "Transformer Low-Mid Lift", "Even harmonics and a low-mid body.", { { bassColourMode, 2.f }, { bassColourDrive, 0.42f }, { bassBody, 0.36f }, { bassWeight, 0.25f } }),
        P (2, "Tape Thick & Gentle", "Slow tape, low drive.", { { bassColourMode, 1.f }, { bassColourDrive, 0.26f }, { bassWarmth, 0.45f }, { bassDynOn, 1.f }, { bassDynRatio, 1.6f } }),
        P (2, "Tape Saturated Crate", "Heavier tape. Level match is useful here.", { { bassColourMode, 1.f }, { bassColourDrive, 0.62f }, { bassWarmth, 0.5f }, { bassOut, -1.5f }, { oversampling, 1.f } }),
        P (2, "Hard Underground Bass", "Drive, tight decay, firm mono.", { { bassGrit, 0.5f }, { bassTight, 0.55f }, { bassWeight, 0.45f }, { bassColourDrive, 0.4f }, { bassMonoHz, 150.f } }),
        P (2, "Dark Basement Groove", "Closed filter, small thump.", { { bassFilter, 0.6f }, { bassCutoff, 240.f }, { bassThump, 0.3f }, { bassWarmth, 0.28f } }),
        P (2, "Minimal Sine Support", "Almost no colour. A little harmonic help on small speakers.", { { bassSource, 3.f }, { bassThump, 0.22f }, { bassHarm, 0.18f }, { bassWeight, 0.2f }, { bassDynOn, 1.f } }),
        P (2, "Soft Triangle Sub", "Soft octave weight under a synth bass.", { { bassSource, 3.f }, { bassOctave, 0.35f }, { bassHarm, 0.2f }, { bassCutoff, 220.f }, { bassWeight, 0.4f } }),
        P (2, "Vintage Mono Synth", "Mono foundation and mild transformer.", { { bassSource, 3.f }, { bassMonoHz, 180.f }, { bassColourMode, 2.f }, { bassColourDrive, 0.24f }, { bassFilter, 0.25f } }),
        P (2, "Subtle Analog Growl", "Low drive, not a fuzz pedal.", { { bassGrit, 0.28f }, { bassColourMode, 3.f }, { bassColourDrive, 0.3f }, { bassThump, 0.24f } }),
        P (2, "Low-End Kick Pocket", "Duck the low band when a real sidechain arrives.", { { bassKick, 0.62f }, { bassKickDepth, 0.55f }, { bassKickSens, 0.12f }, { bassMonoHz, 130.f }, { bassWeight, 0.3f } }),
        P (2, "Clean Kick Carve", "Shallower duck, dynamics tidy.", { { bassKick, 0.4f }, { bassKickDepth, 0.35f }, { bassDynOn, 1.f }, { bassDynRatio, 2.f }, { bassTight, 0.2f } }),
        P (2, "Long Note Stabilizer", "Slow leveller for held notes.", { { bassDynOn, 1.f }, { bassDynThreshold, -22.f }, { bassDynRatio, 3.f }, { bassDynAttack, 35.f }, { bassDynRelease, 280.f }, { bassDecayAmt, -0.1f } }),
        P (2, "Short Punch Bass", "More pluck, less tail.", { { bassPluck, 0.62f }, { bassTight, 0.58f }, { bassDecayAmt, -0.35f }, { bassDynAttack, 8.f } }),
        P (2, "Phone Speaker Harmonics", "Harmonics so the note survives a small speaker.", { { bassThump, 0.7f }, { bassHarm, 0.55f }, { bassOctave, 0.25f }, { bassFilter, 0.15f } }),
        P (2, "Smooth Jazz Breaks", "Upright-leaning, light glue, open enough for a pick.", { { bassSource, 2.f }, { bassWarmth, 0.26f }, { bassDynOn, 1.f }, { bassDynRatio, 1.7f }, { bassPluck, 0.22f }, { bassCutoff, 2800.f } }),
        P (2, "Late-90s Warm Sample", "Sampler colour with the low end kept.", { { bassSamplerMode, 1.f }, { bassSamplerMix, 0.32f }, { bassWarmth, 0.38f }, { bassWeight, 0.33f }, { bassSource, 4.f } }),
        P (2, "Raw Sampler Dirt", "Dusty bits, short and dry.", { { bassGrit, 0.66f }, { bassSamplerMode, 2.f }, { bassSamplerBits, 8.f }, { bassSamplerRate, 16000.f }, { bassSamplerMix, 0.48f } }),
        P (2, "Transparent Bass Glue", "Leveller only. Colour stays off.", { { bassDynOn, 1.f }, { bassDynThreshold, -16.f }, { bassDynRatio, 1.8f }, { bassDynAttack, 20.f }, { bassColourMode, 0.f } }),
        P (2, "Source Rescue: Mud Control", "Back the mud off without a fake new instrument.", { { bassFilter, 0.22f }, { bassCutoff, 900.f }, { bassTight, 0.35f }, { bassMonoHz, 110.f }, { bassDynOn, 1.f } }),
        P (2, "Pushed Bass", "Drive in, trim out, a little grit.", { { inputDb, 6.f }, { outputDb, -4.f }, { bassGrit, 0.34f }, { bassWarmth, 0.28f }, { bassWeight, 0.3f } }),
        P (2, "Soft Finger Round", "Warmth and body, filter left mostly open.", { { bassWarmth, 0.42f }, { bassBody, 0.36f }, { bassFilter, 0.12f }, { bassTight, 0.16f } }),
        P (2, "Heavy Mono Bass", "Weight, tight mono, output eased.", { { bassWeight, 0.62f }, { bassMonoHz, 160.f }, { outputDb, -2.5f }, { bassThump, 0.22f } }),
        P (2, "Open and Clean", "Filter wide, almost no colour, full mix.", { { bassFilter, 0.05f }, { bassWarmth, 0.08f }, { mix, 1.f }, { bassTight, 0.12f } }),
        P (2, "Half Dry Bass", "The effect sits under the dry bass.", { { bassWarmth, 0.4f }, { bassGrit, 0.22f }, { mix, 0.45f }, { bassWeight, 0.24f } }),
        P (2, "Thump and Tuck", "Thump forward, the tail pulled in.", { { bassThump, 0.58f }, { bassTight, 0.5f }, { bassWeight, 0.34f }, { bassPluck, 0.2f } }),
    };
    return all;
}

int countPresetsForMode (int mode)
{
    int count = 0;
    for (const auto& preset : factoryPresets())
        if (preset.mode == mode)
            ++count;
    return count;
}
}
