#pragma once

#include "Parameters.h"

#include <array>

struct FactoryPreset
{
    const char* name = "Init";
    const char* group = "Start";
    const char* detail = "";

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
    int glueRatio = 1;
    float glueAttackMs = 15.0f;
    float glueReleaseMs = 100.0f;
    float glueKneeDb = 6.0f;
    float glueBlend = 75.0f;
    float learnGrDb = 2.0f;
    bool crushBypass = true;
    int crushRatio = 3;
    float crushAttackMs = 8.0f;
    float crushReleaseMs = 100.0f;
    float crushReturnDb = -12.0f;
    float driveDb = 0.0f;
    float clipDriveDb = 0.0f;
    int lowRoute = 0;
    float bassLpHz = 120.0f;
    float bassResonance = 0.15f;
    float bassDriveDb = 0.0f;
    float bassLevelDb = 0.0f;
    float topHpHz = 150.0f;
    float harmonicReturnDb = -36.0f;
    float monoHz = 180.0f;
    float monoAmount = 0.0f;
    float duckDepthDb = 0.0f;
    float duckAttackMs = 2.0f;
    float duckReleaseMs = 100.0f;
    float outputDb = 0.0f;
    float virtualRateHz = 18000.0f;
    float vinylBedDb = -80.0f;
    float tickRate = 0.0f;
    float hissDb = -80.0f;
    float wowCents = 0.0f;
    float wowHz = 0.55f;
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
    float width = 100.0f;
};

enum class InputRole
{
    drums = 0,
    samples,
    bass,
    bus
};

inline FactoryPreset rolePreset (InputRole role)
{
    FactoryPreset preset;
    preset.repairBypass = false;
    preset.glueBypass = false;
    preset.glueRatio = 1;
    preset.glueKneeDb = 6.0f;
    preset.glueThresholdDb = -18.0f;

    switch (role)
    {
        case InputRole::drums:
            preset.hpHz = 25.0f;
            preset.lpHz = 14000.0f;
            preset.attackDb = 1.0f;
            preset.bodyDb = -1.0f;
            preset.glueAttackMs = 15.0f;
            preset.glueReleaseMs = 100.0f;
            preset.glueBlend = 75.0f;
            preset.driveDb = 1.5f;
            break;
        case InputRole::samples:
            preset.hpHz = 80.0f;
            preset.lpHz = 12000.0f;
            preset.glueAttackMs = 25.0f;
            preset.glueReleaseMs = 160.0f;
            preset.glueBlend = 60.0f;
            preset.driveDb = 1.0f;
            break;
        case InputRole::bass:
            preset.hpHz = 25.0f;
            preset.lpEnabled = false;
            preset.glueAttackMs = 20.0f;
            preset.glueReleaseMs = 120.0f;
            preset.glueBlend = 75.0f;
            preset.lowRoute = (int) LowRoute::bassOnly;
            preset.bassLpHz = 160.0f;
            preset.monoHz = 180.0f;
            preset.monoAmount = 100.0f;
            break;
        case InputRole::bus:
            preset.hpHz = 30.0f;
            preset.lpHz = 16000.0f;
            preset.glueAttackMs = 25.0f;
            preset.glueReleaseMs = 140.0f;
            preset.glueBlend = 100.0f;
            preset.driveDb = 1.0f;
            break;
    }

    return preset;
}

inline FactoryPreset namedPreset (const char* name, const char* group, const char* detail, FactoryPreset base)
{
    base.name = name;
    base.group = group;
    base.detail = detail;
    return base;
}

inline void setEcho (FactoryPreset& preset, EchoMode mode, float timeMs, float feedback, float returnDb, float hpHz, float lpHz, float driveDb = 0.0f)
{
    preset.echoMode = (int) mode;
    preset.echoTimeMs = timeMs;
    preset.echoFeedback = feedback;
    preset.echoReturnDb = returnDb;
    preset.echoHpHz = hpHz;
    preset.echoLpHz = lpHz;
    preset.echoDriveDb = driveDb;
}

inline void setSpace (FactoryPreset& preset, SpaceType type, float decaySec, float predelayMs, float returnDb, float hpHz, float lpHz, float gateMs = 0.0f)
{
    preset.spaceType = (int) type;
    preset.spaceDecaySec = decaySec;
    preset.spacePredelayMs = predelayMs;
    preset.spaceReturnDb = returnDb;
    preset.spaceHpHz = hpHz;
    preset.spaceLpHz = lpHz;
    preset.spaceGateMs = gateMs;
}

inline FactoryPreset masterBase()
{
    auto preset = rolePreset (InputRole::bus);
    preset.hpHz = 25.0f;
    preset.hpSlope = 0;
    preset.lpEnabled = true;
    preset.lpHz = 18000.0f;
    preset.lpSlope = 0;
    preset.lowRoute = (int) LowRoute::off;
    preset.bassDriveDb = 0.0f;
    preset.bassLevelDb = 0.0f;
    preset.bassResonance = 0.15f;
    preset.harmonicReturnDb = -36.0f;
    preset.duckDepthDb = 0.0f;
    preset.crushBypass = true;
    preset.wowCents = 0.0f;
    preset.flutterCents = 0.0f;
    preset.dropoutRate = 0.0f;
    preset.chorusCents = 0.0f;
    preset.tremoloDepth = 0.0f;
    preset.hissDb = -80.0f;
    preset.vinylBedDb = -80.0f;
    preset.tickRate = 0.0f;
    preset.monoHz = 100.0f;
    preset.monoAmount = 100.0f;
    preset.glueBypass = false;
    preset.glueRatio = 1;
    preset.glueKneeDb = 8.0f;
    preset.glueAttackMs = 30.0f;
    preset.glueReleaseMs = 180.0f;
    preset.glueBlend = 45.0f;
    preset.glueThresholdDb = -20.0f;
    preset.learnGrDb = 1.5f;
    preset.driveDb = 0.0f;
    preset.clipDriveDb = 0.0f;
    preset.shelfHz = 70.0f;
    preset.shelfDb = 0.0f;
    preset.bodyDb = 0.0f;
    preset.attackDb = 0.0f;
    preset.samplerProfile = (int) SamplerProfile::off;
    preset.replayLpHz = 16000.0f;
    preset.width = 100.0f;
    preset.expanderRangeDb = 0.0f;
    return preset;
}

inline std::array<FactoryPreset, 93> makeFactoryPresets()
{
    const auto drums = rolePreset (InputRole::drums);
    const auto samples = rolePreset (InputRole::samples);
    const auto bass = rolePreset (InputRole::bass);
    const auto master = masterBase();
    std::array<FactoryPreset, 93> presets {};

    presets[0] = namedPreset ("Init", "Start", "Neutral. Repair, sampler, punch and low end are out.", {});

    auto tight = drums;
    tight.bodyDb = -3.0f;
    tight.expanderRangeDb = 6.0f;
    tight.expanderReleaseMs = 70.0f;
    tight.learnGrDb = 2.0f;
    presets[1] = namedPreset ("Tight Drum Fix", "Drums", "Shorter body and a bounded tail. Tighten a roomy break.", tight);

    auto thick = drums;
    thick.shelfHz = 90.0f;
    thick.shelfDb = 2.0f;
    thick.bodyDb = 1.0f;
    thick.driveDb = 3.0f;
    thick.learnGrDb = 3.0f;
    presets[2] = namedPreset ("Thick Drum Fix", "Drums", "Low shelf, body and drive for thin drums.", thick);

    auto kick = drums;
    kick.lpEnabled = false;
    kick.shelfHz = 75.0f;
    kick.shelfDb = 2.5f;
    kick.bellHz = 280.0f;
    kick.bellDb = -2.0f;
    kick.bellQ = 0.8f;
    kick.bodyDb = 1.5f;
    presets[3] = namedPreset ("Kick Weight", "Drums", "Weight at 75 Hz and a cut around 280 Hz.", kick);

    auto snare = drums;
    snare.shelfHz = 180.0f;
    snare.shelfDb = 2.0f;
    snare.attackDb = 1.5f;
    snare.learnGrDb = 2.0f;
    setSpace (snare, SpaceType::room, 0.4f, 8.0f, -23.0f, 350.0f, 5500.0f);
    presets[4] = namedPreset ("Snare Body", "Drums", "Broad 180 Hz support, extra attack and a short room.", snare);

    auto hats = FactoryPreset {};
    hats.repairBypass = false;
    hats.hpHz = 250.0f;
    hats.lpHz = 9000.0f;
    hats.dynHz = 7500.0f;
    hats.dynQ = 0.8f;
    hats.dynMaxCutDb = -3.0f;
    hats.attackDb = -1.0f;
    presets[5] = namedPreset ("Soft Hats", "Drums", "High-pass, a darker top and a dynamic 7.5 kHz cut.", hats);

    auto breaker = drums;
    breaker.bodyDb = -4.0f;
    breaker.expanderThresholdDb = -42.0f;
    breaker.expanderRangeDb = 5.0f;
    breaker.expanderHoldMs = 20.0f;
    breaker.expanderReleaseMs = 90.0f;
    presets[6] = namedPreset ("Break Tightener", "Drums", "Pulls the tail down while leaving the hits.", breaker);

    auto ring = drums;
    ring.dynHz = 800.0f;
    ring.dynQ = 5.0f;
    ring.dynMaxCutDb = -3.0f;
    ring.bodyDb = -2.0f;
    presets[7] = namedPreset ("Ring Tamer", "Drums", "A narrow dynamic cut. Tune the frequency to the ring.", ring);

    auto knock = drums;
    knock.crushBypass = false;
    knock.crushRatio = 3;
    knock.crushAttackMs = 8.0f;
    knock.crushReleaseMs = 100.0f;
    knock.crushReturnDb = -12.0f;
    knock.attackDb = 2.0f;
    knock.clipDriveDb = 2.0f;
    presets[8] = namedPreset ("Parallel Knock", "Drums", "Crushed layer under a sharper attack.", knock);

    auto glue = drums;
    glue.glueAttackMs = 25.0f;
    glue.glueReleaseMs = 140.0f;
    glue.glueBlend = 100.0f;
    glue.learnGrDb = 2.0f;
    presets[9] = namedPreset ("Drum Glue", "Drums", "Full glue blend with a medium release.", glue);

    auto crate = drums;
    crate.samplerProfile = (int) SamplerProfile::crate26;
    crate.replayLpHz = 7500.0f;
    crate.driveDb = 3.0f;
    crate.bodyDb = 0.0f;
    crate.clipDriveDb = 1.5f;
    presets[10] = namedPreset ("Hard Crate Drums", "Drums", "Crate 26 colour, 7.5 kHz replay and clip.", crate);

    auto clean = drums;
    clean.samplerProfile = (int) SamplerProfile::studio44;
    clean.attackDb = 2.0f;
    clean.bodyDb = -1.0f;
    clean.lpHz = 16000.0f;
    clean.replayLpHz = 16000.0f;
    clean.driveDb = 0.0f;
    clean.learnGrDb = 2.0f;
    presets[11] = namedPreset ("Clean Punch", "Drums", "Studio 44 and extra attack, without crate grit.", clean);

    auto clear = samples;
    clear.dynHz = 300.0f;
    clear.dynQ = 0.8f;
    clear.dynMaxCutDb = -2.0f;
    clear.lpHz = 14000.0f;
    clear.learnGrDb = 1.0f;
    presets[12] = namedPreset ("Clear Sample Fix", "Samples", "Dynamic low-mid cut and an open top.", clear);

    auto warm = samples;
    warm.shelfHz = 180.0f;
    warm.shelfDb = 1.5f;
    warm.driveDb = 2.5f;
    setSpace (warm, SpaceType::room, 0.65f, 10.0f, -28.0f, 300.0f, 5000.0f);
    presets[13] = namedPreset ("Warm Thin Sample", "Samples", "A low-mid shelf, a little drive and a quiet room.", warm);

    auto phone = FactoryPreset {};
    phone.repairBypass = false;
    phone.hpHz = 450.0f;
    phone.hpSlope = 1;
    phone.lpHz = 3200.0f;
    phone.lpSlope = 1;
    phone.driveDb = 2.0f;
    phone.glueBypass = true;
    phone.monoAmount = 100.0f;
    presets[14] = namedPreset ("Phone Phrase", "Samples", "Narrow mono band for a voice chop or intro.", phone);

    auto room = samples;
    room.hpHz = 150.0f;
    room.bellHz = 250.0f;
    room.bellDb = -1.5f;
    room.lpHz = 12000.0f;
    presets[15] = namedPreset ("Room for the Bass", "Samples", "Opens the bottom so a separate bass can sit.", room);

    auto cleanSample = samples;
    cleanSample.samplerProfile = (int) SamplerProfile::studio44;
    cleanSample.hpHz = 90.0f;
    cleanSample.lpHz = 16000.0f;
    cleanSample.replayLpHz = 16000.0f;
    cleanSample.driveDb = 0.0f;
    cleanSample.learnGrDb = 1.0f;
    presets[16] = namedPreset ("Clean Boom Bap Sample", "Samples", "Studio 44, gentle high-pass, no extra texture.", cleanSample);

    auto fromRecord = bass;
    fromRecord.bassLpHz = 120.0f;
    fromRecord.bassResonance = 0.35f;
    fromRecord.bassDriveDb = 2.0f;
    fromRecord.harmonicReturnDb = -18.0f;
    presets[17] = namedPreset ("Bass From Record", "Low End", "Low-pass the sample and add a little harmonic edge.", fromRecord);

    auto deep = bass;
    deep.bassLpHz = 85.0f;
    deep.hpHz = 25.0f;
    deep.driveDb = 3.0f;
    deep.learnGrDb = 3.0f;
    presets[18] = namedPreset ("Deep Filtered Bass", "Low End", "A lower cutoff and more drive.", deep);

    auto talking = bass;
    talking.bassLpHz = 180.0f;
    talking.bassResonance = 0.45f;
    talking.harmonicReturnDb = -12.0f;
    presets[19] = namedPreset ("Talking Bass Edge", "Low End", "Higher cutoff so the note still speaks.", talking);

    auto fullLow = samples;
    fullLow.lowRoute = (int) LowRoute::complementary;
    fullLow.bassLpHz = 120.0f;
    fullLow.bassLevelDb = 2.0f;
    fullLow.bassDriveDb = 2.0f;
    presets[20] = namedPreset ("Full Sample Low End", "Low End", "Keeps the sample and lifts the split bass.", fullLow);

    auto split = samples;
    split.lowRoute = (int) LowRoute::creative;
    split.bassLpHz = 120.0f;
    split.topHpHz = 150.0f;
    split.bassLevelDb = 1.5f;
    presets[21] = namedPreset ("Bass and Main Split", "Low End", "Separate bass and top cutoffs with a small gap.", split);

    auto kickSpace = bass;
    kickSpace.duckDepthDb = 2.0f;
    kickSpace.duckAttackMs = 2.0f;
    kickSpace.duckReleaseMs = 100.0f;
    presets[22] = namedPreset ("Kick Space", "Low End", "Ducks the bass lane from the sidechain kick.", kickSpace);

    auto small = bass;
    small.bassLpHz = 250.0f;
    small.harmonicReturnDb = -10.0f;
    small.hpHz = 30.0f;
    small.monoAmount = 100.0f;
    small.monoHz = 180.0f;
    presets[23] = namedPreset ("Small Speaker Bass", "Low End", "Harmonics above a filtered fundamental.", small);

    auto stable = samples;
    stable.monoHz = 120.0f;
    stable.monoAmount = 100.0f;
    stable.dynHz = 90.0f;
    stable.dynQ = 0.7f;
    stable.dynMaxCutDb = -2.0f;
    presets[24] = namedPreset ("Stable Sample Bottom", "Low End", "Mono bottom and a dynamic cut near 90 Hz.", stable);

    auto slap = drums;
    setEcho (slap, EchoMode::time, 85.0f, 0.0f, -21.0f, 350.0f, 4500.0f);
    presets[25] = namedPreset ("Snare Slap", "Drums", "A short filtered repeat behind the snare.", slap);

    auto dusty = samples;
    dusty.samplerProfile = (int) SamplerProfile::rack;
    dusty.lpHz = 7500.0f;
    dusty.replayLpHz = 7500.0f;
    dusty.driveDb = 2.0f;
    dusty.vinylBedDb = -64.0f;
    dusty.wowCents = 2.0f;
    dusty.wowHz = 0.5f;
    presets[26] = namedPreset ("Dusty Soul", "Samples", "Rack colour, vinyl bed and a slow pitch drift.", dusty);

    auto jazz = samples;
    jazz.samplerProfile = (int) SamplerProfile::rack;
    jazz.hpHz = 110.0f;
    jazz.lpHz = 9000.0f;
    jazz.replayLpHz = 9000.0f;
    jazz.width = 85.0f;
    setSpace (jazz, SpaceType::plate, 0.8f, 18.0f, -25.0f, 450.0f, 4500.0f);
    presets[27] = namedPreset ("Jazz Chop", "Samples", "Rack colour, a plate and a slightly narrower image.", jazz);

    auto horns = samples;
    horns.hpHz = 140.0f;
    horns.lpHz = 6500.0f;
    horns.bellHz = 2500.0f;
    horns.bellDb = -1.5f;
    horns.bellQ = 0.8f;
    setEcho (horns, EchoMode::time, 105.0f, 0.0f, -22.0f, 300.0f, 4500.0f);
    presets[28] = namedPreset ("Dark Horns", "Samples", "A darker top, a presence cut and a 105 ms slap.", horns);

    auto rhodes = samples;
    rhodes.hpHz = 130.0f;
    rhodes.lpHz = 10000.0f;
    rhodes.chorusCents = 1.5f;
    setSpace (rhodes, SpaceType::room, 0.65f, 12.0f, -26.0f, 300.0f, 5000.0f);
    presets[29] = namedPreset ("Rhodes Pocket", "Samples", "A small chorus and a room under the keys.", rhodes);

    auto strings = samples;
    strings.hpHz = 170.0f;
    strings.dynHz = 3000.0f;
    strings.dynMaxCutDb = -2.0f;
    strings.width = 80.0f;
    strings.learnGrDb = 2.0f;
    presets[30] = namedPreset ("Strings Under Drums", "Samples", "High-pass, a 3 kHz dynamic cut and a narrower image.", strings);

    auto guitar = samples;
    guitar.hpHz = 120.0f;
    guitar.lpHz = 5800.0f;
    guitar.tremoloDepth = 8.0f;
    guitar.tremoloHz = 3.33f;
    setSpace (guitar, SpaceType::plate, 0.7f, 16.0f, -27.0f, 450.0f, 4500.0f);
    presets[31] = namedPreset ("Filtered Guitar", "Samples", "A dark top, eighth-note tremolo and a quiet plate.", guitar);

    auto keys = samples;
    keys.samplerProfile = (int) SamplerProfile::pad40;
    keys.driveDb = 3.0f;
    keys.lpHz = 8500.0f;
    keys.replayLpHz = 9000.0f;
    setEcho (keys, EchoMode::eighth, 80.0f, 18.0f, -24.0f, 350.0f, 4000.0f);
    presets[32] = namedPreset ("Rough Keyboard", "Samples", "Pad 40 colour and a tempo eighth-note echo.", keys);

    auto light = samples;
    light.lpHz = 10000.0f;
    light.vinylBedDb = -66.0f;
    light.tickRate = 0.3f;
    light.wowCents = 1.5f;
    light.wowHz = 0.55f;
    presets[33] = namedPreset ("Light Record Wear", "Lo-Fi", "A quiet vinyl bed, occasional ticks and slow wow.", light);

    auto dustyInst = samples;
    dustyInst.lpHz = 8000.0f;
    dustyInst.vinylBedDb = -62.0f;
    dustyInst.glueAttackMs = 30.0f;
    dustyInst.glueReleaseMs = 180.0f;
    dustyInst.glueRatio = 2;
    dustyInst.glueBlend = 100.0f;
    dustyInst.learnGrDb = 4.0f;
    presets[34] = namedPreset ("Dusty Instrumental", "Lo-Fi", "Vinyl-style glue, a darker top and a vinyl bed.", dustyInst);

    auto cassette = samples;
    cassette.lpHz = 7000.0f;
    cassette.driveDb = 3.0f;
    cassette.hissDb = -60.0f;
    cassette.wowCents = 4.0f;
    cassette.flutterCents = 1.0f;
    presets[35] = namedPreset ("Worn Cassette", "Lo-Fi", "Tape drive, hiss, wow and a little flutter.", cassette);

    auto cleanTape = samples;
    cleanTape.lpHz = 12000.0f;
    cleanTape.driveDb = 2.0f;
    cleanTape.shelfHz = 90.0f;
    cleanTape.shelfDb = 1.0f;
    presets[36] = namedPreset ("Clean Tape Tone", "Lo-Fi", "Drive and a little body, with noise and wow off.", cleanTape);

    auto warped = samples;
    warped.lpHz = 8500.0f;
    warped.wowCents = 7.0f;
    warped.wowHz = 0.35f;
    warped.flutterCents = 1.5f;
    warped.flutterHz = 5.0f;
    presets[37] = namedPreset ("Warped Keys", "Lo-Fi", "Deep wow and a faster flutter.", warped);

    auto crateSoft = samples;
    crateSoft.samplerProfile = (int) SamplerProfile::crate26;
    crateSoft.inputTrimDb = -3.0f;
    crateSoft.replayLpHz = 8000.0f;
    presets[38] = namedPreset ("Crate 26 Soft", "Lo-Fi", "Crate 26 with the converter a few dB down.", crateSoft);

    auto crateHard = drums;
    crateHard.samplerProfile = (int) SamplerProfile::crate26;
    crateHard.inputTrimDb = 4.0f;
    crateHard.outputDb = -4.0f;
    crateHard.replayLpHz = 6500.0f;
    presets[39] = namedPreset ("Crate 26 Hard", "Lo-Fi", "Crate 26 driven in, with the trim paid back at the output.", crateHard);

    auto padDust = samples;
    padDust.samplerProfile = (int) SamplerProfile::pad40;
    padDust.lpHz = 9000.0f;
    padDust.replayLpHz = 9000.0f;
    padDust.driveDb = 2.0f;
    padDust.vinylBedDb = -67.0f;
    presets[40] = namedPreset ("Pad 40 Dust", "Lo-Fi", "Pad 40 colour, a little drive and a quiet vinyl bed.", padDust);

    auto lowRate = samples;
    lowRate.samplerProfile = (int) SamplerProfile::custom;
    lowRate.virtualRateHz = 18000.0f;
    lowRate.replayLpHz = 6500.0f;
    lowRate.driveDb = 1.0f;
    presets[41] = namedPreset ("Low Rate Colour", "Lo-Fi", "Custom 18 kHz, 12-bit conversion and a 6.5 kHz replay.", lowRate);

    auto speaker = FactoryPreset {};
    speaker.repairBypass = false;
    speaker.hpHz = 300.0f;
    speaker.hpSlope = 1;
    speaker.lpHz = 4000.0f;
    speaker.lpSlope = 1;
    speaker.bellHz = 1200.0f;
    speaker.bellDb = 2.0f;
    speaker.bellQ = 1.0f;
    speaker.monoAmount = 100.0f;
    speaker.driveDb = 2.0f;
    presets[42] = namedPreset ("Tiny Speaker", "Lo-Fi", "A narrow mono band with a 1.2 kHz bump.", speaker);

    auto wear = samples;
    wear.dropoutRate = 0.08f;
    wear.dropoutDepthDb = 2.0f;
    wear.hissDb = -66.0f;
    presets[43] = namedPreset ("Tape Wear Detail", "Lo-Fi", "Occasional 2 dB dropouts and quiet hiss.", wear);

    auto dustOnly = samples;
    dustOnly.vinylBedDb = -62.0f;
    dustOnly.tickRate = 0.6f;
    dustOnly.lpHz = 9000.0f;
    presets[44] = namedPreset ("Dust Without Pitch Drift", "Lo-Fi", "Vinyl bed and ticks with wow and flutter off.", dustOnly);

    FactoryPreset fx;
    setEcho (fx, EchoMode::time, 80.0f, 0.0f, -20.0f, 250.0f, 4500.0f);
    presets[45] = namedPreset ("Eighty Slap", "Echo / Space", "80 ms, no feedback, filtered return.", fx);

    setEcho (fx, EchoMode::time, 110.0f, 8.0f, -18.0f, 300.0f, 3500.0f);
    presets[46] = namedPreset ("Warm Horn Slap", "Echo / Space", "110 ms with a little feedback.", fx);

    setEcho (fx, EchoMode::eighth, 80.0f, 22.0f, -20.0f, 350.0f, 4000.0f, 2.0f);
    presets[47] = namedPreset ("Dusty Eighths", "Echo / Space", "Tempo eighth notes with repeat drive.", fx);

    setEcho (fx, EchoMode::opposite, 17.0f, 0.0f, -15.0f, 400.0f, 8000.0f);
    presets[48] = namedPreset ("Opposite-Side Spread", "Echo / Space", "One 17 ms repeat on the other side.", fx);

    setEcho (fx, EchoMode::dotted, 80.0f, 28.0f, -18.0f, 400.0f, 4000.0f);
    presets[49] = namedPreset ("Dotted Pocket", "Echo / Space", "Dotted eighth notes.", fx);

    setEcho (fx, EchoMode::multi, 80.0f, 30.0f, -22.0f, 350.0f, 4000.0f);
    presets[50] = namedPreset ("Three-Head Dub", "Echo / Space", "Three normalised taps from an eighth-note base.", fx);

    setEcho (fx, EchoMode::quarter, 80.0f, 40.0f, -14.0f, 500.0f, 3000.0f);
    presets[51] = namedPreset ("Quarter Throw", "Echo / Space", "Quarter-note throw with more feedback.", fx);

    fx = {};
    setSpace (fx, SpaceType::room, 0.3f, 8.0f, -24.0f, 350.0f, 5500.0f);
    presets[52] = namedPreset ("Tight Drum Room", "Echo / Space", "A short room.", fx);

    setSpace (fx, SpaceType::room, 0.45f, 12.0f, -20.0f, 400.0f, 5000.0f);
    presets[53] = namedPreset ("Snare Room", "Echo / Space", "A slightly longer snare room.", fx);

    setSpace (fx, SpaceType::plate, 0.9f, 18.0f, -20.0f, 450.0f, 4500.0f);
    presets[54] = namedPreset ("Dusty Plate", "Echo / Space", "A darker plate.", fx);

    setSpace (fx, SpaceType::spring, 0.8f, 0.0f, -24.0f, 300.0f, 4000.0f);
    presets[55] = namedPreset ("Small Spring", "Echo / Space", "A short spring.", fx);

    setSpace (fx, SpaceType::gated, 0.45f, 5.0f, -22.0f, 400.0f, 5000.0f, 180.0f);
    presets[56] = namedPreset ("Gated Break Space", "Echo / Space", "Room chopped by a 180 ms gate.", fx);

    auto quietGlue = master;
    quietGlue.glueThresholdDb = -16.0f;
    quietGlue.glueAttackMs = 35.0f;
    quietGlue.glueReleaseMs = 200.0f;
    quietGlue.glueKneeDb = 10.0f;
    quietGlue.glueBlend = 40.0f;
    quietGlue.learnGrDb = 1.2f;
    quietGlue.outputDb = 0.4f;
    presets[57] = namedPreset ("Quiet Glue", "Master", "Slow 2:1 on the peaks, kicks let through. Level comes back a touch.", quietGlue);

    auto kickSafe = master;
    kickSafe.glueThresholdDb = -14.0f;
    kickSafe.glueAttackMs = 50.0f;
    kickSafe.glueReleaseMs = 240.0f;
    kickSafe.glueBlend = 35.0f;
    kickSafe.glueKneeDb = 8.0f;
    kickSafe.learnGrDb = 1.0f;
    kickSafe.attackDb = 1.0f;
    presets[58] = namedPreset ("Kick-Safe Glue", "Master", "Slow glue, plus 1 dB of attack so the kick still pokes. Body stays put.", kickSafe);

    auto shallow = master;
    shallow.glueThresholdDb = -12.0f;
    shallow.glueBlend = 25.0f;
    shallow.glueKneeDb = 12.0f;
    shallow.glueAttackMs = 20.0f;
    shallow.glueReleaseMs = 140.0f;
    shallow.learnGrDb = 0.8f;
    shallow.dynHz = 3500.0f;
    shallow.dynQ = 0.8f;
    shallow.dynMaxCutDb = -1.2f;
    presets[59] = namedPreset ("Shallow Glue", "Master", "Only the loudest peaks, and a small dynamic tuck at 3.5 kHz.", shallow);

    auto openAir = master;
    openAir.glueBlend = 30.0f;
    openAir.glueAttackMs = 30.0f;
    openAir.lpEnabled = false;
    openAir.bellHz = 7200.0f;
    openAir.bellDb = 1.2f;
    openAir.bellQ = 0.45f;
    openAir.width = 118.0f;
    openAir.outputDb = -0.5f;
    presets[60] = namedPreset ("Open Air", "Master", "Audible air at 7.2 kHz, a wider top, light glue. No bass shelf.", openAir);

    auto softTop = master;
    softTop.glueBlend = 30.0f;
    softTop.lpHz = 14000.0f;
    softTop.dynHz = 7000.0f;
    softTop.dynQ = 0.7f;
    softTop.dynMaxCutDb = -2.5f;
    presets[61] = namedPreset ("Soft Top", "Master", "The harsh top ducks when it is loud. The low pass stays above the kick click.", softTop);

    auto clearMud = master;
    clearMud.glueBlend = 35.0f;
    clearMud.glueAttackMs = 30.0f;
    clearMud.bellHz = 340.0f;
    clearMud.bellDb = -1.2f;
    clearMud.bellQ = 1.1f;
    clearMud.dynHz = 360.0f;
    clearMud.dynQ = 1.3f;
    clearMud.dynMaxCutDb = -1.2f;
    presets[62] = namedPreset ("Clear the Mud", "Master", "A narrow 340 Hz cut, and more of it only when that band is loud.", clearMud);

    auto weight = master;
    weight.glueBlend = 40.0f;
    weight.glueAttackMs = 40.0f;
    weight.glueReleaseMs = 200.0f;
    weight.shelfHz = 48.0f;
    weight.shelfDb = 1.0f;
    weight.bellHz = 220.0f;
    weight.bellDb = -1.2f;
    weight.bellQ = 0.9f;
    weight.outputDb = -0.4f;
    presets[63] = namedPreset ("Weight Under the Box", "Master", "1 dB under 50 Hz, a cut in the box, glue so it does not just get louder.", weight);

    auto centered = master;
    centered.glueBlend = 40.0f;
    centered.monoHz = 90.0f;
    centered.monoAmount = 100.0f;
    centered.bellHz = 180.0f;
    centered.bellDb = -0.8f;
    centered.bellQ = 1.0f;
    presets[64] = namedPreset ("Centered Bottom", "Master", "Mono under 90 Hz and a small tuck at 180 so the stereo mud goes too.", centered);

    auto wideDry = master;
    wideDry.glueBlend = 30.0f;
    wideDry.monoHz = 120.0f;
    wideDry.width = 125.0f;
    wideDry.dynHz = 8000.0f;
    wideDry.dynQ = 0.7f;
    wideDry.dynMaxCutDb = -1.5f;
    wideDry.outputDb = -0.2f;
    presets[65] = namedPreset ("Wide Dry Tops", "Master", "Clearly wider above a mono bottom. The new top is kept from getting harsh.", wideDry);

    auto tapeSheen = master;
    tapeSheen.glueBlend = 35.0f;
    tapeSheen.glueAttackMs = 25.0f;
    tapeSheen.driveDb = 1.8f;
    tapeSheen.clipDriveDb = 0.6f;
    tapeSheen.bellHz = 7500.0f;
    tapeSheen.bellDb = 0.7f;
    tapeSheen.bellQ = 0.5f;
    tapeSheen.lpHz = 16000.0f;
    tapeSheen.outputDb = -0.8f;
    presets[66] = namedPreset ("Tape Sheen", "Master", "Drive and a soft clip, a little air. No wow, so the bass does not drift.", tapeSheen);

    auto softClip = master;
    softClip.glueBypass = true;
    softClip.clipDriveDb = 2.0f;
    softClip.driveDb = 0.6f;
    softClip.outputDb = -0.8f;
    presets[67] = namedPreset ("Soft Clip", "Master", "The peaks round off. Level is trimmed so it is not just louder.", softClip);

    auto whisper = master;
    whisper.glueBlend = 30.0f;
    setSpace (whisper, SpaceType::plate, 1.1f, 28.0f, -22.0f, 800.0f, 7000.0f);
    presets[68] = namedPreset ("Whisper Plate", "Master", "A plate you can hear, high-passed at 800 Hz. The bass stays dry.", whisper);

    auto dryRoom = master;
    dryRoom.glueBlend = 40.0f;
    dryRoom.glueAttackMs = 20.0f;
    setSpace (dryRoom, SpaceType::room, 0.22f, 6.0f, -20.0f, 650.0f, 8000.0f);
    presets[69] = namedPreset ("Short Dry Room", "Master", "A short room on the top end, with glue so the kick does not smear.", dryRoom);

    auto forward = master;
    forward.glueBlend = 30.0f;
    forward.bellHz = 2500.0f;
    forward.bellDb = 1.4f;
    forward.bellQ = 0.8f;
    forward.dynHz = 450.0f;
    forward.dynQ = 1.0f;
    forward.dynMaxCutDb = -1.2f;
    forward.outputDb = -0.5f;
    presets[70] = namedPreset ("Forward Mids", "Master", "1.4 dB around 2.5 kHz. Low mids tuck when they get loud. Shelf stays flat.", forward);

    auto unhyped = master;
    unhyped.glueBlend = 35.0f;
    unhyped.lpHz = 15000.0f;
    unhyped.dynHz = 5500.0f;
    unhyped.dynQ = 0.55f;
    unhyped.dynMaxCutDb = -2.5f;
    unhyped.bellHz = 7500.0f;
    unhyped.bellDb = -0.6f;
    unhyped.bellQ = 0.6f;
    unhyped.outputDb = 0.3f;
    presets[71] = namedPreset ("Unhyped", "Master", "Pulls a bright master back at 5.5 kHz, only as that band gets hot.", unhyped);

    auto night = master;
    night.lpHz = 12000.0f;
    night.driveDb = 1.2f;
    night.bellHz = 4000.0f;
    night.bellDb = -1.2f;
    night.bellQ = 0.6f;
    night.glueBlend = 45.0f;
    night.glueAttackMs = 35.0f;
    night.outputDb = -0.4f;
    presets[72] = namedPreset ("Night Master", "Master", "Darker presence and a little drive. The bass shelf and filter stay off.", night);

    auto recordHint = master;
    recordHint.glueBlend = 25.0f;
    recordHint.vinylBedDb = -68.0f;
    recordHint.tickRate = 0.04f;
    recordHint.lpHz = 15000.0f;
    presets[73] = namedPreset ("Record Hint", "Master", "A vinyl bed you can just hear. Wow and flutter stay off.", recordHint);

    auto oneDb = master;
    oneDb.glueThresholdDb = -15.0f;
    oneDb.glueBlend = 50.0f;
    oneDb.learnGrDb = 2.0f;
    oneDb.clipDriveDb = 1.2f;
    oneDb.driveDb = 1.0f;
    oneDb.attackDb = 0.5f;
    oneDb.outputDb = 0.5f;
    presets[74] = namedPreset ("One dB Up", "Master", "Denser and a touch louder. The attack stays, the bass is not shelved up.", oneDb);

    auto phones = master;
    phones.glueBlend = 35.0f;
    phones.monoHz = 140.0f;
    phones.monoAmount = 100.0f;
    phones.width = 92.0f;
    phones.dynHz = 280.0f;
    phones.dynQ = 0.9f;
    phones.dynMaxCutDb = -1.8f;
    phones.bellHz = 2000.0f;
    phones.bellDb = -0.8f;
    phones.bellQ = 0.7f;
    presets[75] = namedPreset ("Headphone Fold", "Master", "Mono under 140 Hz, a narrower picture, and less 2 kHz shout.", phones);

    auto slapBehind = master;
    slapBehind.glueBlend = 25.0f;
    setEcho (slapBehind, EchoMode::opposite, 18.0f, 0.0f, -18.0f, 900.0f, 5500.0f);
    presets[76] = namedPreset ("Slap Behind", "Master", "One 18 ms repeat on the other side, above 900 Hz. The bass has no echo.", slapBehind);

    auto pocket = master;
    pocket.glueRatio = 2;
    pocket.glueThresholdDb = -18.0f;
    pocket.glueAttackMs = 18.0f;
    pocket.glueReleaseMs = 120.0f;
    pocket.glueKneeDb = 6.0f;
    pocket.glueBlend = 22.0f;
    pocket.learnGrDb = 1.5f;
    pocket.attackDb = 0.8f;
    pocket.outputDb = 0.2f;
    presets[77] = namedPreset ("Pocket Glue", "Master", "4:1 but only a fifth of it. The chorus hits sit down, the kick still leads.", pocket);

    auto slowBus = master;
    slowBus.glueThresholdDb = -18.0f;
    slowBus.glueAttackMs = 60.0f;
    slowBus.glueReleaseMs = 320.0f;
    slowBus.glueKneeDb = 10.0f;
    slowBus.glueBlend = 50.0f;
    slowBus.learnGrDb = 1.5f;
    slowBus.outputDb = 0.6f;
    presets[78] = namedPreset ("Slow Bus", "Master", "The whole beat moves as one piece. Very slow release, level made back up.", slowBus);

    auto airClean = master;
    airClean.glueBypass = true;
    airClean.lpEnabled = false;
    airClean.bellHz = 8000.0f;
    airClean.bellDb = 1.0f;
    airClean.bellQ = 0.4f;
    airClean.dynHz = 6000.0f;
    airClean.dynQ = 1.4f;
    airClean.dynMaxCutDb = -2.0f;
    airClean.width = 110.0f;
    airClean.outputDb = -0.4f;
    presets[79] = namedPreset ("Air Without Fizz", "Master", "Air at 8 kHz, and the 6 kHz fizz ducks when it shows up.", airClean);

    auto lowMid = master;
    lowMid.glueBlend = 30.0f;
    lowMid.shelfHz = 60.0f;
    lowMid.shelfDb = 0.5f;
    lowMid.bellHz = 380.0f;
    lowMid.bellDb = -1.6f;
    lowMid.bellQ = 1.1f;
    presets[80] = namedPreset ("Low Mid Tidy", "Master", "Takes out the 380 Hz wool. Half a dB under 60 Hz keeps the kick from thinning.", lowMid);

    auto vocal = master;
    vocal.glueBlend = 35.0f;
    vocal.glueAttackMs = 25.0f;
    vocal.bellHz = 3200.0f;
    vocal.bellDb = 1.2f;
    vocal.bellQ = 1.0f;
    vocal.dynHz = 250.0f;
    vocal.dynQ = 1.2f;
    vocal.dynMaxCutDb = -1.0f;
    vocal.outputDb = -0.4f;
    presets[81] = namedPreset ("Vocal Pocket", "Master", "The vocal range comes forward. Mud at 250 Hz only moves when it is loud.", vocal);

    auto drumPunch = master;
    drumPunch.glueThresholdDb = -16.0f;
    drumPunch.glueAttackMs = 40.0f;
    drumPunch.glueReleaseMs = 180.0f;
    drumPunch.glueBlend = 30.0f;
    drumPunch.attackDb = 1.6f;
    drumPunch.clipDriveDb = 0.8f;
    drumPunch.outputDb = -0.4f;
    presets[82] = namedPreset ("Drum Punch", "Master", "More attack, a slow glue behind it, a little clip. The bass note is not lifted.", drumPunch);

    auto density = master;
    density.glueBlend = 45.0f;
    density.glueAttackMs = 30.0f;
    density.glueReleaseMs = 180.0f;
    density.driveDb = 2.2f;
    density.clipDriveDb = 1.0f;
    density.outputDb = -0.9f;
    presets[83] = namedPreset ("Soft Density", "Master", "Drive and clip with glue. No EQ, so the tone stays and the middle fills in.", density);

    auto darkPlate = master;
    darkPlate.glueBlend = 30.0f;
    darkPlate.lpHz = 16000.0f;
    setSpace (darkPlate, SpaceType::plate, 1.4f, 30.0f, -24.0f, 900.0f, 4000.0f);
    presets[84] = namedPreset ("Dark Plate", "Master", "A darker plate above 900 Hz. The low end is not in the tail.", darkPlate);

    auto spring = master;
    spring.glueBypass = true;
    spring.width = 105.0f;
    setSpace (spring, SpaceType::spring, 0.6f, 0.0f, -26.0f, 1000.0f, 5000.0f);
    presets[85] = namedPreset ("Spring Hint", "Master", "A short spring on the snare top. High-passed at 1 kHz.", spring);

    auto gated = master;
    gated.glueBlend = 25.0f;
    gated.attackDb = 0.6f;
    setSpace (gated, SpaceType::gated, 0.35f, 8.0f, -22.0f, 700.0f, 7000.0f, 120.0f);
    presets[86] = namedPreset ("Gated Sheen", "Master", "A 120 ms gated room above 700 Hz, with a little extra attack.", gated);

    auto wideBottom = master;
    wideBottom.glueBlend = 30.0f;
    wideBottom.monoHz = 160.0f;
    wideBottom.monoAmount = 100.0f;
    wideBottom.width = 130.0f;
    presets[87] = namedPreset ("Wide Mono Bottom", "Master", "The bottom is mono out to 160 Hz. Everything above that opens up.", wideBottom);

    auto deess = master;
    deess.glueBypass = true;
    deess.dynHz = 7000.0f;
    deess.dynQ = 2.0f;
    deess.dynMaxCutDb = -3.0f;
    presets[88] = namedPreset ("Gentle De-ess", "Master", "Up to 3 dB off 7 kHz, and only while that band is hot. Nothing else moves.", deess);

    auto box = master;
    box.glueBlend = 40.0f;
    box.glueAttackMs = 25.0f;
    box.bellHz = 450.0f;
    box.bellDb = -2.0f;
    box.bellQ = 1.4f;
    box.outputDb = 0.3f;
    presets[89] = namedPreset ("Box Cut", "Master", "2 dB out of the 450 Hz box. Glue keeps the beat from sounding smaller.", box);

    auto sub = master;
    sub.glueBlend = 35.0f;
    sub.glueAttackMs = 45.0f;
    sub.glueReleaseMs = 220.0f;
    sub.shelfHz = 42.0f;
    sub.shelfDb = 0.8f;
    sub.bellHz = 160.0f;
    sub.bellDb = -1.0f;
    sub.bellQ = 1.0f;
    sub.monoHz = 70.0f;
    sub.monoAmount = 100.0f;
    sub.outputDb = -0.3f;
    presets[90] = namedPreset ("Sub Focus", "Master", "Under 1 dB of sub, the wool at 160 Hz down, mono under 70 Hz.", sub);

    auto printLevel = master;
    printLevel.glueThresholdDb = -14.0f;
    printLevel.glueBlend = 40.0f;
    printLevel.glueAttackMs = 25.0f;
    printLevel.learnGrDb = 1.5f;
    printLevel.clipDriveDb = 1.5f;
    printLevel.driveDb = 0.8f;
    printLevel.attackDb = 0.5f;
    printLevel.outputDb = 0.6f;
    presets[91] = namedPreset ("Print Level", "Master", "A little louder for a bounce. Clip and glue, no tone change.", printLevel);

    auto phoneCheck = master;
    phoneCheck.glueBlend = 40.0f;
    phoneCheck.lpHz = 10000.0f;
    phoneCheck.monoHz = 130.0f;
    phoneCheck.monoAmount = 100.0f;
    phoneCheck.dynHz = 3000.0f;
    phoneCheck.dynQ = 0.7f;
    phoneCheck.dynMaxCutDb = -1.5f;
    presets[92] = namedPreset ("Phone Check", "Master", "10 kHz top, mono low end, less 3 kHz. For hearing the beat the way a phone will.", phoneCheck);

    return presets;
}

inline const std::array<FactoryPreset, 93>& factoryPresets()
{
    static const auto presets = makeFactoryPresets();
    return presets;
}

inline constexpr int kFactoryPresetCount = 93;
