#include "ParameterLayout.h"
#include "ParameterIds.h"

namespace
{
using PID = juce::ParameterID;
using Params = std::vector<std::unique_ptr<juce::RangedAudioParameter>>;

void addFloat (Params& p, const char* id, const char* name, float start, float end, float def, float skew = 1.f)
{
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        PID { id, 1 }, name, juce::NormalisableRange<float> { start, end, 0.0001f, skew }, def));
}

void addChoice (Params& p, const char* id, const char* name, const juce::StringArray& choices, int def)
{
    p.push_back (std::make_unique<juce::AudioParameterChoice> (PID { id, 1 }, name, choices, def));
}

void addBool (Params& p, const char* id, const char* name, bool def)
{
    p.push_back (std::make_unique<juce::AudioParameterBool> (PID { id, 1 }, name, def));
}

void addInt (Params& p, const char* id, const char* name, int start, int end, int def)
{
    p.push_back (std::make_unique<juce::AudioParameterInt> (PID { id, 1 }, name, start, end, def));
}

void addMag (Params& p, const char* on, const char* thr, const char* ratio, const char* timing, const char* makeup,
             const char* flux, const char* intensity, const char* transformer, const char* output, const char* mix)
{
    addBool (p, on, "Magnetic On", false);
    addFloat (p, thr, "Magnetic Threshold", -48.f, 0.f, -18.f);
    addFloat (p, ratio, "Magnetic Ratio", 1.f, 20.f, 2.f);
    addInt (p, timing, "Magnetic Timing", 0, 9, 3);
    addFloat (p, makeup, "Magnetic Makeup", 0.f, 18.f, 0.f);
    addChoice (p, flux, "Flux Window", { "Eisen", "Kobalt", "Nickel" }, 1);
    addFloat (p, intensity, "Flux Intensity", 0.f, 1.f, 0.f);
    addBool (p, transformer, "Transformer", true);
    addFloat (p, output, "Magnetic Output", -12.f, 12.f, 0.f);
    addFloat (p, mix, "Magnetic Mix", 0.f, 1.f, 1.f);
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace bbm::ids;
    Params p;

    addChoice (p, mode, "Mode", { "DRUM MIX", "SAMPLE MIX", "BASS MIX" }, 0);
    addFloat (p, inputDb, "Input", -24.f, 24.f, 0.f);
    addFloat (p, outputDb, "Output", -24.f, 12.f, 0.f);
    addFloat (p, mix, "Mix", 0.f, 1.f, 1.f);
    addBool (p, bypass, "Bypass", false);
    addChoice (p, oversampling, "Oversampling", { "Off", "2x", "4x", "8x" }, 0);
    addBool (p, levelMatch, "Level Match", false);

    addFloat (p, drumPunch, "Punch", 0.f, 1.f, 0.f);
    addFloat (p, drumWeight, "Weight", 0.f, 1.f, 0.f);
    addFloat (p, drumSnap, "Snap", 0.f, 1.f, 0.f);
    addFloat (p, drumDust, "Dust", 0.f, 1.f, 0.f);
    addFloat (p, drumWarmth, "Warmth", 0.f, 1.f, 0.f);
    addFloat (p, drumGlue, "Glue", 0.f, 1.f, 0.f);
    addFloat (p, drumCrush, "Crush", 0.f, 1.f, 0.f);
    addFloat (p, drumTight, "Tight", 0.f, 1.f, 0.f);
    addFloat (p, drumHpfHz, "Drum HPF", 20.f, 150.f, 20.f, 0.5f);
    addFloat (p, drumKickHz, "Kick Hz", 45.f, 110.f, 60.f);
    addFloat (p, drumKickDb, "Kick dB", -6.f, 6.f, 0.f);
    addFloat (p, drumBodyHz, "Body Hz", 150.f, 500.f, 250.f);
    addFloat (p, drumBodyDb, "Body dB", -6.f, 6.f, 0.f);
    addFloat (p, drumPresenceHz, "Presence Hz", 1500.f, 6000.f, 3500.f, 0.5f);
    addFloat (p, drumPresenceDb, "Presence dB", -6.f, 6.f, 0.f);
    addFloat (p, drumAirHz, "Air Hz", 6000.f, 18000.f, 12000.f, 0.5f);
    addFloat (p, drumAirDb, "Air dB", -12.f, 6.f, 0.f);
    addFloat (p, drumBoxHz, "Box Hz", 150.f, 500.f, 320.f);
    addFloat (p, drumBoxQ, "Box Q", 0.5f, 2.f, 1.f);
    addFloat (p, drumBoxDb, "Box", -8.f, 3.f, 0.f);
    addFloat (p, drumXLow, "Low Crossover", 60.f, 400.f, 140.f);
    addFloat (p, drumXHigh, "High Crossover", 800.f, 8000.f, 2500.f, 0.5f);
    addFloat (p, drumLowAttack, "Low Attack", -1.f, 1.f, 0.f);
    addFloat (p, drumLowBody, "Low Body", -1.f, 1.f, 0.f);
    addFloat (p, drumLowDecay, "Low Decay", -1.f, 1.f, 0.f);
    addFloat (p, drumMidAttack, "Mid Attack", -1.f, 1.f, 0.f);
    addFloat (p, drumMidBody, "Mid Body", -1.f, 1.f, 0.f);
    addFloat (p, drumMidDecay, "Mid Decay", -1.f, 1.f, 0.f);
    addFloat (p, drumHighAttack, "High Attack", -1.f, 1.f, 0.f);
    addFloat (p, drumHighSustain, "High Sustain", -1.f, 1.f, 0.f);
    addChoice (p, drumSamplerMode, "Drum Sampler", { "Off", "Warm", "Dusty" }, 0);
    addFloat (p, drumSamplerRate, "Drum Rate", 6000.f, 48000.f, 48000.f, 0.4f);
    addInt (p, drumSamplerBits, "Drum Bits", 4, 16, 16);
    addFloat (p, drumSamplerMix, "Drum Sampler Mix", 0.f, 1.f, 0.f);
    addChoice (p, drumColourMode, "Drum Colour", { "Off", "Tape", "Transformer", "Tube" }, 0);
    addFloat (p, drumColourDrive, "Drum Drive", 0.f, 1.f, 0.f);
    addFloat (p, drumColourMix, "Drum Colour Mix", 0.f, 1.f, 1.f);
    addBool (p, drumGlueOn, "Glue On", false);
    addFloat (p, drumGlueThreshold, "Glue Threshold", -48.f, 0.f, -18.f);
    addFloat (p, drumGlueRatio, "Glue Ratio", 1.f, 20.f, 2.f);
    addFloat (p, drumGlueAttack, "Glue Attack", 0.5f, 80.f, 20.f, 0.4f);
    addFloat (p, drumGlueRelease, "Glue Release", 20.f, 500.f, 120.f, 0.4f);
    addFloat (p, drumGlueKnee, "Glue Knee", 0.f, 18.f, 6.f);
    addFloat (p, drumGlueHpf, "Glue HPF", 20.f, 250.f, 90.f);
    addFloat (p, drumGlueMakeup, "Glue Makeup", 0.f, 18.f, 0.f);
    addFloat (p, drumGlueMix, "Glue Mix", 0.f, 1.f, 1.f);
    addFloat (p, drumCrushDrive, "Crush Drive", 0.f, 1.f, 0.f);
    addFloat (p, drumCrushMix, "Crush Mix", 0.f, 1.f, 0.f);
    addFloat (p, drumCrushTone, "Crush Tone", 0.f, 1.f, 0.5f);
    addFloat (p, drumSmashThreshold, "Smash Threshold", -36.f, 0.f, -24.f);
    addFloat (p, drumSmashRatio, "Smash Ratio", 1.f, 10.f, 1.f);
    addFloat (p, drumSmileLow, "Smile Low", 0.f, 8.f, 0.f);
    addFloat (p, drumSmileAir, "Smile Air", 0.f, 8.f, 0.f);
    addChoice (p, drumMagRouting, "Magnetic Routing", { "Replace Glue", "Flux Only", "Stack Advanced" }, 0);
    addMag (p, drumMagOn, drumMagThreshold, drumMagRatio, drumMagTiming, drumMagMakeup, drumMagFlux,
            drumMagIntensity, drumMagTransformer, drumMagOutput, drumMagMix);

    addFloat (p, sampleDust, "Dust", 0.f, 1.f, 0.f);
    addFloat (p, sampleWarmth, "Warmth", 0.f, 1.f, 0.f);
    addFloat (p, sampleFilter, "Filter", 0.f, 1.f, 0.f);
    addFloat (p, sampleBody, "Body", 0.f, 1.f, 0.f);
    addFloat (p, sampleWobble, "Wobble", 0.f, 1.f, 0.f);
    addFloat (p, sampleSpace, "Space", 0.f, 1.f, 0.f);
    addFloat (p, sampleWidth, "Width", 0.f, 1.f, 0.f);
    addFloat (p, samplePocket, "Pocket", 0.f, 1.f, 0.f);
    addChoice (p, sampleBassRole, "Bass Role", { "Separate Bass", "Sample Has Bass", "Full" }, 2);
    addFloat (p, sampleHpf, "Sample HPF", 20.f, 400.f, 20.f, 0.5f);
    addFloat (p, sampleLpf, "Sample LPF", 1000.f, 20000.f, 20000.f, 0.4f);
    addFloat (p, sampleLpfQ, "Filter Q", 0.5f, 4.f, 0.7f);
    addFloat (p, sampleDrift, "Drift", 0.f, 1.f, 0.f);
    addFloat (p, sampleTilt, "Tilt", -6.f, 6.f, 0.f);
    addFloat (p, samplePresence, "Presence", -6.f, 6.f, 0.f);
    addFloat (p, sampleBodyDb, "Body dB", -6.f, 6.f, 0.f);
    addFloat (p, sampleSnareHz, "Pocket Hz", 2000.f, 5000.f, 3200.f);
    addFloat (p, sampleSnareDb, "Snare Pocket", -8.f, 3.f, 0.f);
    addFloat (p, sampleKickDepth, "Kick Pocket", 0.f, 1.f, 0.f);
    addFloat (p, sampleBassLane, "Bass Lane", 0.f, 1.f, 0.f);
    addFloat (p, sampleBassLaneHz, "Bass Lane Hz", 60.f, 250.f, 120.f);
    addChoice (p, sampleSamplerMode, "Sample Sampler", { "Off", "Warm", "Dusty", "Rack", "Clean" }, 0);
    addFloat (p, sampleSamplerRate, "Sample Rate", 6000.f, 48000.f, 48000.f, 0.4f);
    addInt (p, sampleSamplerBits, "Sample Bits", 4, 16, 16);
    addFloat (p, sampleSamplerMix, "Sampler Mix", 0.f, 1.f, 0.f);
    addChoice (p, sampleColourMode, "Sample Colour", { "Off", "Tape", "Transformer", "Tube", "Amp" }, 0);
    addFloat (p, sampleColourDrive, "Colour Drive", 0.f, 1.f, 0.f);
    addFloat (p, sampleColourMix, "Colour Mix", 0.f, 1.f, 1.f);
    addChoice (p, sampleModMode, "Modulation", { "Off", "Chorus", "Phaser" }, 0);
    addFloat (p, sampleModRate, "Mod Rate", 0.05f, 5.f, 0.4f, 0.4f);
    addFloat (p, sampleModDepth, "Mod Depth", 0.f, 1.f, 0.3f);
    addFloat (p, sampleModMix, "Mod Mix", 0.f, 1.f, 0.f);
    addFloat (p, sampleVinyl, "Vinyl", 0.f, 1.f, 0.f);
    addFloat (p, sampleWow, "Wow", 0.f, 1.f, 0.f);
    addFloat (p, sampleFlutter, "Flutter", 0.f, 1.f, 0.f);
    addBool (p, sampleDynOn, "Dynamics On", false);
    addFloat (p, sampleDynThreshold, "Dynamics Threshold", -48.f, 0.f, -18.f);
    addFloat (p, sampleDynRatio, "Dynamics Ratio", 1.f, 10.f, 1.5f);
    addFloat (p, sampleDynAttack, "Dynamics Attack", 5.f, 80.f, 25.f);
    addFloat (p, sampleDynRelease, "Dynamics Release", 40.f, 400.f, 150.f);
    addFloat (p, sampleDynMix, "Dynamics Mix", 0.f, 1.f, 1.f);
    addMag (p, sampleMagOn, sampleMagThreshold, sampleMagRatio, sampleMagTiming, sampleMagMakeup, sampleMagFlux,
            sampleMagIntensity, sampleMagTransformer, sampleMagOutput, sampleMagMix);
    addFloat (p, sampleStereoWidth, "Stereo Width", 0.f, 2.f, 1.f);
    addFloat (p, sampleMonoHz, "Mono Below", 20.f, 200.f, 20.f);
    addChoice (p, sampleRevMode, "Reverb", { "Crate Room", "Rack Plate", "Early Reflection", "Dark Chamber", "Gated", "Spring", "Reverse Bloom" }, 0);
    addFloat (p, sampleRevSend, "Reverb Send", 0.f, 1.f, 0.f);
    addFloat (p, sampleRevDecay, "Reverb Decay", 0.15f, 4.f, 0.6f, 0.4f);
    addFloat (p, sampleRevPredelay, "Reverb Predelay", 0.f, 200.f, 10.f, 0.4f);
    addFloat (p, sampleRevDamp, "Reverb Damping", 0.f, 1.f, 0.4f);
    addFloat (p, sampleRevHpf, "Reverb HPF", 20.f, 1000.f, 180.f, 0.4f);
    addFloat (p, sampleRevLpf, "Reverb LPF", 1500.f, 18000.f, 7000.f, 0.4f);
    addFloat (p, sampleRevWidth, "Reverb Width", 0.f, 1.f, 0.6f);
    addFloat (p, sampleRevReturn, "Reverb Return", 0.f, 1.f, 0.5f);
    addChoice (p, sampleDelMode, "Delay", { "Tape Head", "Multi-Head", "Rack Digital", "Slap", "Ping-Pong", "Dub" }, 0);
    addBool (p, sampleDelSync, "Delay Sync", true);
    addChoice (p, sampleDelDivision, "Delay Division", { "1/16", "1/8", "1/8d", "1/4", "1/2" }, 3);
    addFloat (p, sampleDelTime, "Delay Time", 1.f, 2000.f, 250.f, 0.35f);
    addFloat (p, sampleDelFeedback, "Delay Feedback", 0.f, 0.92f, 0.25f);
    addFloat (p, sampleDelHpf, "Delay HPF", 20.f, 2000.f, 180.f, 0.4f);
    addFloat (p, sampleDelLpf, "Delay LPF", 800.f, 16000.f, 5000.f, 0.4f);
    addFloat (p, sampleDelSend, "Delay Send", 0.f, 1.f, 0.f);
    addFloat (p, sampleDelReturn, "Delay Return", 0.f, 1.f, 0.4f);
    addFloat (p, sampleDelPitch, "Octave Echo", 0.f, 1.f, 0.f);
    addChoice (p, sampleRouting, "Space Routing", { "Parallel", "Reverb to Delay", "Delay to Reverb" }, 0);
    addInt (p, sampleSteps, "Rhythm Steps", 0, 65535, 65535);
    addFloat (p, sampleGateDepth, "Gate Depth", 0.f, 1.f, 0.f);
    addFloat (p, sampleGateMix, "Gate Mix", 0.f, 1.f, 0.f);
    addBool (p, samplePreSend, "Pre-Gate Sends", false);

    addFloat (p, bassWeight, "Weight", 0.f, 1.f, 0.f);
    addFloat (p, bassWarmth, "Warmth", 0.f, 1.f, 0.f);
    addFloat (p, bassThump, "Thump", 0.f, 1.f, 0.f);
    addFloat (p, bassTight, "Tight", 0.f, 1.f, 0.f);
    addFloat (p, bassGrit, "Grit", 0.f, 1.f, 0.f);
    addFloat (p, bassBody, "Body", 0.f, 1.f, 0.f);
    addFloat (p, bassPluck, "Pluck", 0.f, 1.f, 0.f);
    addFloat (p, bassFilter, "Filter", 0.f, 1.f, 0.f);
    addFloat (p, bassKick, "Kick Space", 0.f, 1.f, 0.f);
    addFloat (p, bassBlend, "Blend", 0.f, 1.f, 1.f);
    addChoice (p, bassSource, "Source Start", { "Vinyl Bass", "Electric", "Upright", "Synth / Sub", "Other" }, 4);
    addFloat (p, bassCutoff, "Record Filter", 40.f, 20000.f, 20000.f, 0.3f);
    addFloat (p, bassReso, "Resonance", 0.3f, 8.f, 0.7f);
    addFloat (p, bassHarm, "Harmonics", 0.f, 1.f, 0.f);
    addFloat (p, bassOctave, "Octave", 0.f, 1.f, 0.f);
    addFloat (p, bassPluckAmt, "Pluck Amount", -1.f, 1.f, 0.f);
    addFloat (p, bassDecayAmt, "Decay", -1.f, 1.f, 0.f);
    addBool (p, bassDynOn, "Bass Dynamics", false);
    addFloat (p, bassDynThreshold, "Bass Threshold", -48.f, 0.f, -18.f);
    addFloat (p, bassDynRatio, "Bass Ratio", 1.f, 12.f, 2.f);
    addFloat (p, bassDynAttack, "Bass Attack", 1.f, 80.f, 20.f);
    addFloat (p, bassDynRelease, "Bass Release", 20.f, 400.f, 140.f);
    addChoice (p, bassSamplerMode, "Bass Sampler", { "Off", "Warm", "Dusty" }, 0);
    addFloat (p, bassSamplerRate, "Bass Rate", 6000.f, 48000.f, 48000.f, 0.4f);
    addInt (p, bassSamplerBits, "Bass Bits", 4, 16, 16);
    addFloat (p, bassSamplerMix, "Bass Sampler Mix", 0.f, 1.f, 0.f);
    addChoice (p, bassColourMode, "Bass Colour", { "Off", "Tape", "Transformer", "Tube", "Amp" }, 0);
    addFloat (p, bassColourDrive, "Bass Drive", 0.f, 1.f, 0.f);
    addFloat (p, bassColourMix, "Bass Colour Mix", 0.f, 1.f, 1.f);
    addFloat (p, bassMonoHz, "Mono Low", 20.f, 200.f, 120.f);
    addFloat (p, bassKickDepth, "Kick Depth", 0.f, 1.f, 0.f);
    addFloat (p, bassKickSens, "Kick Sensitivity", 0.f, 1.f, 0.2f);
    addFloat (p, bassKickAttack, "Duck Attack", 1.f, 40.f, 3.f);
    addFloat (p, bassKickRelease, "Duck Release", 40.f, 500.f, 120.f);
    addFloat (p, bassKickNoteHz, "Kick Note Hz", 45.f, 100.f, 70.f);
    addFloat (p, bassKickNoteDb, "Kick Note", -8.f, 0.f, 0.f);
    addFloat (p, bassOut, "Bass Output", -12.f, 12.f, 0.f);

    return { p.begin(), p.end() };
}
