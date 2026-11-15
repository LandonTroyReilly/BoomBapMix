#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ids
{
inline constexpr const char* inputTrim = "inputTrim";
inline constexpr const char* repairBypass = "repairBypass";
inline constexpr const char* hpHz = "hpHz";
inline constexpr const char* hpSlope = "hpSlope";
inline constexpr const char* lpEnabled = "lpEnabled";
inline constexpr const char* lpHz = "lpHz";
inline constexpr const char* lpSlope = "lpSlope";
inline constexpr const char* shelfHz = "shelfHz";
inline constexpr const char* shelfDb = "shelfDb";
inline constexpr const char* bellHz = "bellHz";
inline constexpr const char* bellDb = "bellDb";
inline constexpr const char* bellQ = "bellQ";
inline constexpr const char* dynHz = "dynHz";
inline constexpr const char* dynQ = "dynQ";
inline constexpr const char* dynMaxCutDb = "dynMaxCutDb";
inline constexpr const char* attackDb = "attackDb";
inline constexpr const char* bodyDb = "bodyDb";
inline constexpr const char* expanderRangeDb = "expanderRangeDb";
inline constexpr const char* expanderThresholdDb = "expanderThresholdDb";
inline constexpr const char* expanderHoldMs = "expanderHoldMs";
inline constexpr const char* expanderReleaseMs = "expanderReleaseMs";
inline constexpr const char* samplerProfile = "samplerProfile";
inline constexpr const char* replayLpHz = "replayLpHz";
inline constexpr const char* glueBypass = "glueBypass";
inline constexpr const char* glueThreshold = "glueThreshold";
inline constexpr const char* glueRatio = "glueRatio";
inline constexpr const char* glueAttackMs = "glueAttackMs";
inline constexpr const char* glueReleaseMs = "glueReleaseMs";
inline constexpr const char* glueKneeDb = "glueKneeDb";
inline constexpr const char* glueBlend = "glueBlend";
inline constexpr const char* learnGrDb = "learnGrDb";
inline constexpr const char* crushBypass = "crushBypass";
inline constexpr const char* crushRatio = "crushRatio";
inline constexpr const char* crushAttackMs = "crushAttackMs";
inline constexpr const char* crushReleaseMs = "crushReleaseMs";
inline constexpr const char* crushReturnDb = "crushReturnDb";
inline constexpr const char* crushHpHz = "crushHpHz";
inline constexpr const char* driveDb = "driveDb";
inline constexpr const char* clipDriveDb = "clipDriveDb";
inline constexpr const char* lowRoute = "lowRoute";
inline constexpr const char* bassLpHz = "bassLpHz";
inline constexpr const char* bassResonance = "bassResonance";
inline constexpr const char* bassDriveDb = "bassDriveDb";
inline constexpr const char* bassLevelDb = "bassLevelDb";
inline constexpr const char* topHpHz = "topHpHz";
inline constexpr const char* harmonicReturnDb = "harmonicReturnDb";
inline constexpr const char* monoHz = "monoHz";
inline constexpr const char* monoAmount = "monoAmount";
inline constexpr const char* duckDepthDb = "duckDepthDb";
inline constexpr const char* duckAttackMs = "duckAttackMs";
inline constexpr const char* duckReleaseMs = "duckReleaseMs";
inline constexpr const char* amount = "amount";
inline constexpr const char* outputDb = "outputDb";
inline constexpr const char* globalBypass = "globalBypass";
inline constexpr const char* levelMatch = "levelMatch";
inline constexpr const char* virtualRateHz = "virtualRateHz";
inline constexpr const char* vinylBedDb = "vinylBed";
inline constexpr const char* tickRate = "tickRate";
inline constexpr const char* hissDb = "hissDb";
inline constexpr const char* wowCents = "wowCents";
inline constexpr const char* wowHz = "wowHz";
inline constexpr const char* flutterCents = "flutterCents";
inline constexpr const char* flutterHz = "flutterHz";
inline constexpr const char* dropoutRate = "dropoutRate";
inline constexpr const char* dropoutDepthDb = "dropoutDepth";
inline constexpr const char* chorusCents = "chorusCents";
inline constexpr const char* tremoloDepth = "tremoloDepth";
inline constexpr const char* tremoloHz = "tremoloHz";
inline constexpr const char* echoMode = "echoMode";
inline constexpr const char* echoTimeMs = "echoTime";
inline constexpr const char* echoFeedback = "echoFeedback";
inline constexpr const char* echoReturnDb = "echoReturn";
inline constexpr const char* echoHpHz = "echoHp";
inline constexpr const char* echoLpHz = "echoLp";
inline constexpr const char* echoDriveDb = "echoDrive";
inline constexpr const char* spaceType = "spaceType";
inline constexpr const char* spaceDecaySec = "spaceDecay";
inline constexpr const char* spacePredelayMs = "spacePredelay";
inline constexpr const char* spaceReturnDb = "spaceReturn";
inline constexpr const char* spaceHpHz = "spaceHp";
inline constexpr const char* spaceLpHz = "spaceLp";
inline constexpr const char* spaceGateMs = "spaceGate";
inline constexpr const char* width = "width";
inline constexpr int stateVersion = 2;
}

enum class SamplerProfile
{
    off = 0,
    crate26,
    pad40,
    studio44,
    rack,
    custom
};

enum class EchoMode
{
    off = 0,
    time,
    eighth,
    dotted,
    quarter,
    multi,
    opposite
};

enum class SpaceType
{
    off = 0,
    room,
    plate,
    spring,
    gated
};

enum class LowRoute
{
    off = 0,
    bassOnly,
    complementary,
    creative
};

inline float ratioFromIndex (int index) noexcept
{
    switch (juce::jlimit (0, 4, index))
    {
        case 0: return 1.0f;
        case 1: return 2.0f;
        case 2: return 4.0f;
        case 3: return 6.0f;
        default: return 8.0f;
    }
}

struct ParameterSnapshot
{
    float inputTrimDb = 0.0f;
    bool repairBypass = true;
    float hpHz = 25.0f;
    int hpSlope = 0;
    bool lpEnabled = true;
    float lpHz = 14000.0f;
    int lpSlope = 0;
    float shelfHz = 90.0f;
    float shelfDb = 0.0f;
    float bellHz = 300.0f;
    float bellDb = 0.0f;
    float bellQ = 0.8f;
    float dynHz = 800.0f;
    float dynQ = 0.8f;
    float dynMaxCutDb = 0.0f;
    float attackDb = 0.0f;
    float bodyDb = 0.0f;
    float expanderRangeDb = 0.0f;
    float expanderThresholdDb = -40.0f;
    float expanderHoldMs = 0.0f;
    float expanderReleaseMs = 80.0f;
    int samplerProfile = 0;
    float replayLpHz = 12000.0f;
    bool glueBypass = true;
    float glueThresholdDb = -18.0f;
    float glueRatio = 2.0f;
    float glueAttackMs = 15.0f;
    float glueReleaseMs = 100.0f;
    float glueKneeDb = 6.0f;
    float glueBlend = 0.75f;
    bool crushBypass = true;
    float crushRatio = 6.0f;
    float crushAttackMs = 8.0f;
    float crushReleaseMs = 100.0f;
    float crushReturnDb = -12.0f;
    float crushHpHz = 80.0f;
    float driveDb = 0.0f;
    float clipDriveDb = 0.0f;
    int lowRoute = 0;
    float bassLpHz = 120.0f;
    float bassResonance = 0.15f;
    float bassDriveDb = 0.0f;
    float bassLevelDb = 0.0f;
    float topHpHz = 150.0f;
    float harmonicReturnDb = -100.0f;
    float monoHz = 180.0f;
    float monoAmount = 0.0f;
    float duckDepthDb = 0.0f;
    float duckAttackMs = 2.0f;
    float duckReleaseMs = 100.0f;
    float amount = 1.0f;
    float outputDb = 0.0f;
    bool globalBypass = false;
    float virtualRateHz = 18000.0f;
    float vinylBedDb = -80.0f;
    float tickRate = 0.0f;
    float hissDb = -80.0f;
    float wowCents = 0.0f;
    float wowHz = 0.5f;
    float flutterCents = 0.0f;
    float flutterHz = 5.0f;
    float dropoutRate = 0.0f;
    float dropoutDepthDb = 0.0f;
    float chorusCents = 0.0f;
    float tremoloDepth = 0.0f;
    float tremoloHz = 3.33f;
    int echoMode = 0;
    float echoTimeMs = 80.0f;
    float echoFeedback = 0.0f;
    float echoReturnDb = -80.0f;
    float echoHpHz = 250.0f;
    float echoLpHz = 4500.0f;
    float echoDriveDb = 0.0f;
    int spaceType = 0;
    float spaceDecaySec = 0.4f;
    float spacePredelayMs = 8.0f;
    float spaceReturnDb = -80.0f;
    float spaceHpHz = 300.0f;
    float spaceLpHz = 5000.0f;
    float spaceGateMs = 0.0f;
    float width = 1.0f;
    float tempoBpm = 90.0f;
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const String& name, float min, float max, float step, float def, const String& label)
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (min, max, step), def,
            AudioParameterFloatAttributes().withLabel (label)));
    };
    auto addChoice = [&] (const char* id, const String& name, const StringArray& choices, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };
    auto addBool = [&] (const char* id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    addFloat (ids::inputTrim, "Input", -24.0f, 24.0f, 0.01f, 0.0f, "dB");
    addBool (ids::repairBypass, "Repair Bypass", true);
    addFloat (ids::hpHz, "High Pass", 20.0f, 500.0f, 0.01f, 25.0f, "Hz");
    addChoice (ids::hpSlope, "High Pass Slope", { "12 dB", "24 dB" }, 0);
    addBool (ids::lpEnabled, "Low Pass On", true);
    addFloat (ids::lpHz, "Low Pass", 800.0f, 20000.0f, 0.01f, 14000.0f, "Hz");
    addChoice (ids::lpSlope, "Low Pass Slope", { "12 dB", "24 dB" }, 0);
    addFloat (ids::shelfHz, "Shelf Frequency", 40.0f, 400.0f, 0.01f, 90.0f, "Hz");
    addFloat (ids::shelfDb, "Shelf", -8.0f, 8.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::bellHz, "Bell Frequency", 80.0f, 8000.0f, 0.01f, 300.0f, "Hz");
    addFloat (ids::bellDb, "Bell", -8.0f, 8.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::bellQ, "Bell Q", 0.4f, 8.0f, 0.01f, 0.8f, "");
    addFloat (ids::dynHz, "Dynamic Frequency", 80.0f, 12000.0f, 0.01f, 800.0f, "Hz");
    addFloat (ids::dynQ, "Dynamic Q", 0.4f, 8.0f, 0.01f, 0.8f, "");
    addFloat (ids::dynMaxCutDb, "Dynamic Cut", -8.0f, 0.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::attackDb, "Attack", -6.0f, 6.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::bodyDb, "Body", -6.0f, 6.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::expanderRangeDb, "Tail Range", 0.0f, 12.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::expanderThresholdDb, "Tail Threshold", -60.0f, -12.0f, 0.01f, -40.0f, "dB");
    addFloat (ids::expanderHoldMs, "Tail Hold", 0.0f, 80.0f, 0.01f, 0.0f, "ms");
    addFloat (ids::expanderReleaseMs, "Tail Release", 10.0f, 250.0f, 0.01f, 80.0f, "ms");

    addChoice (ids::samplerProfile, "Sampler", { "Off", "Crate 26", "Pad 40", "Studio 44", "Rack", "Custom" }, 0);
    addFloat (ids::virtualRateHz, "Virtual Rate", 8000.0f, 48000.0f, 1.0f, 18000.0f, "Hz");
    addFloat (ids::replayLpHz, "Replay Filter", 2000.0f, 18000.0f, 0.01f, 12000.0f, "Hz");

    addBool (ids::glueBypass, "Glue Bypass", true);
    addFloat (ids::glueThreshold, "Glue Threshold", -48.0f, 0.0f, 0.01f, -18.0f, "dB");
    addChoice (ids::glueRatio, "Glue Ratio", { "1:1", "2:1", "4:1", "6:1", "8:1" }, 1);
    addFloat (ids::glueAttackMs, "Glue Attack", 0.5f, 80.0f, 0.01f, 15.0f, "ms");
    addFloat (ids::glueReleaseMs, "Glue Release", 20.0f, 400.0f, 0.01f, 100.0f, "ms");
    addFloat (ids::glueKneeDb, "Glue Knee", 0.0f, 12.0f, 0.01f, 6.0f, "dB");
    addFloat (ids::glueBlend, "Glue Blend", 0.0f, 100.0f, 0.01f, 75.0f, "%");
    addFloat (ids::learnGrDb, "Learn GR", 0.5f, 8.0f, 0.01f, 2.0f, "dB");

    addBool (ids::crushBypass, "Crush Bypass", true);
    addChoice (ids::crushRatio, "Crush Ratio", { "1:1", "2:1", "4:1", "6:1", "8:1" }, 3);
    addFloat (ids::crushAttackMs, "Crush Attack", 0.5f, 40.0f, 0.01f, 8.0f, "ms");
    addFloat (ids::crushReleaseMs, "Crush Release", 20.0f, 300.0f, 0.01f, 100.0f, "ms");
    addFloat (ids::crushReturnDb, "Crush Return", -36.0f, 0.0f, 0.01f, -12.0f, "dB");
    addFloat (ids::crushHpHz, "Crush High Pass", 20.0f, 400.0f, 0.01f, 80.0f, "Hz");
    addFloat (ids::driveDb, "Drive", 0.0f, 18.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::clipDriveDb, "Clip", 0.0f, 12.0f, 0.01f, 0.0f, "dB");

    addChoice (ids::lowRoute, "Low End", { "Off", "Bass Only", "Split", "Creative Split" }, 0);
    addFloat (ids::bassLpHz, "Bass Cutoff", 40.0f, 400.0f, 0.01f, 120.0f, "Hz");
    addFloat (ids::bassResonance, "Bass Resonance", 0.0f, 1.0f, 0.001f, 0.15f, "");
    addFloat (ids::bassDriveDb, "Bass Drive", 0.0f, 12.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::bassLevelDb, "Bass Level", -24.0f, 12.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::topHpHz, "Top Cutoff", 40.0f, 400.0f, 0.01f, 150.0f, "Hz");
    addFloat (ids::harmonicReturnDb, "Harmonics", -36.0f, 0.0f, 0.01f, -36.0f, "dB");
    addFloat (ids::monoHz, "Mono Frequency", 40.0f, 300.0f, 0.01f, 180.0f, "Hz");
    addFloat (ids::monoAmount, "Mono Amount", 0.0f, 100.0f, 0.01f, 0.0f, "%");
    addFloat (ids::duckDepthDb, "Duck", 0.0f, 6.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::duckAttackMs, "Duck Attack", 0.5f, 30.0f, 0.01f, 2.0f, "ms");
    addFloat (ids::duckReleaseMs, "Duck Release", 20.0f, 250.0f, 0.01f, 100.0f, "ms");

    addFloat (ids::vinylBedDb, "Vinyl Bed", -80.0f, -40.0f, 0.01f, -80.0f, "dB");
    addFloat (ids::tickRate, "Ticks", 0.0f, 4.0f, 0.001f, 0.0f, "Hz");
    addFloat (ids::hissDb, "Hiss", -80.0f, -40.0f, 0.01f, -80.0f, "dB");
    addFloat (ids::wowCents, "Wow", 0.0f, 12.0f, 0.01f, 0.0f, "cents");
    addFloat (ids::wowHz, "Wow Rate", 0.1f, 2.0f, 0.001f, 0.5f, "Hz");
    addFloat (ids::flutterCents, "Flutter", 0.0f, 4.0f, 0.01f, 0.0f, "cents");
    addFloat (ids::flutterHz, "Flutter Rate", 1.0f, 12.0f, 0.01f, 5.0f, "Hz");
    addFloat (ids::dropoutRate, "Dropouts", 0.0f, 2.0f, 0.001f, 0.0f, "Hz");
    addFloat (ids::dropoutDepthDb, "Dropout Depth", 0.0f, 6.0f, 0.01f, 0.0f, "dB");
    addFloat (ids::chorusCents, "Chorus", 0.0f, 8.0f, 0.01f, 0.0f, "cents");
    addFloat (ids::tremoloDepth, "Tremolo", 0.0f, 100.0f, 0.01f, 0.0f, "%");
    addFloat (ids::tremoloHz, "Tremolo Rate", 0.2f, 12.0f, 0.01f, 3.33f, "Hz");

    addChoice (ids::echoMode, "Echo", { "Off", "Time", "1/8", "1/8 Dotted", "1/4", "Three Head", "Opposite" }, 0);
    addFloat (ids::echoTimeMs, "Echo Time", 1.0f, 500.0f, 0.01f, 80.0f, "ms");
    addFloat (ids::echoFeedback, "Echo Feedback", 0.0f, 80.0f, 0.01f, 0.0f, "%");
    addFloat (ids::echoReturnDb, "Echo Return", -80.0f, 0.0f, 0.01f, -80.0f, "dB");
    addFloat (ids::echoHpHz, "Echo High Pass", 20.0f, 2000.0f, 0.01f, 250.0f, "Hz");
    addFloat (ids::echoLpHz, "Echo Low Pass", 1000.0f, 18000.0f, 0.01f, 4500.0f, "Hz");
    addFloat (ids::echoDriveDb, "Echo Drive", 0.0f, 12.0f, 0.01f, 0.0f, "dB");

    addChoice (ids::spaceType, "Space", { "Off", "Room", "Plate", "Spring", "Gated" }, 0);
    addFloat (ids::spaceDecaySec, "Space Decay", 0.1f, 3.0f, 0.001f, 0.4f, "s");
    addFloat (ids::spacePredelayMs, "Predelay", 0.0f, 80.0f, 0.01f, 8.0f, "ms");
    addFloat (ids::spaceReturnDb, "Space Return", -80.0f, 0.0f, 0.01f, -80.0f, "dB");
    addFloat (ids::spaceHpHz, "Space High Pass", 20.0f, 2000.0f, 0.01f, 300.0f, "Hz");
    addFloat (ids::spaceLpHz, "Space Low Pass", 1000.0f, 18000.0f, 0.01f, 5000.0f, "Hz");
    addFloat (ids::spaceGateMs, "Gate", 0.0f, 500.0f, 0.01f, 0.0f, "ms");
    addFloat (ids::width, "Width", 0.0f, 200.0f, 0.01f, 100.0f, "%");

    addFloat (ids::amount, "Mix", 0.0f, 100.0f, 0.01f, 100.0f, "%");
    addFloat (ids::outputDb, "Output", -24.0f, 12.0f, 0.01f, 0.0f, "dB");
    addBool (ids::globalBypass, "Bypass", false);
    addBool (ids::levelMatch, "Level Match", false);
    return layout;
}
