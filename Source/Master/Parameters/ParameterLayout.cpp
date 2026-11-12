#include "ParameterLayout.h"
#include "ParameterIds.h"

namespace
{
using PID = juce::ParameterID;
using Params = std::vector<std::unique_ptr<juce::RangedAudioParameter>>;

void addFloat (Params& p, const char* id, const juce::String& name, float start, float end, float def, float step = 0.0001f, float skew = 1.f)
{
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        PID { id, 1 }, name, juce::NormalisableRange<float> { start, end, step, skew }, def));
}

void addDb (Params& p, const char* id, const juce::String& name, float start, float end, float def)
{
    addFloat (p, id, name, start, end, def, 0.1f);
}

void addChoice (Params& p, const char* id, const juce::String& name, const juce::StringArray& choices, int def)
{
    p.push_back (std::make_unique<juce::AudioParameterChoice> (PID { id, 1 }, name, choices, def));
}

void addBool (Params& p, const char* id, const juce::String& name, bool def)
{
    p.push_back (std::make_unique<juce::AudioParameterBool> (PID { id, 1 }, name, def));
}

void addBand (Params& p, const char* on, const char* hz, const char* db, const char* q,
              const char* onName, float hzDef, float hzMin, float hzMax)
{
    addBool (p, on, onName, false);
    addFloat (p, hz, juce::String (onName).upToFirstOccurrenceOf (" ", false, false) + " Hz", hzMin, hzMax, hzDef, 0.01f, 0.4f);
    addDb (p, db, juce::String (onName).upToFirstOccurrenceOf (" ", false, false) + " dB", -12.f, 12.f, 0.f);
    addFloat (p, q, juce::String (onName).upToFirstOccurrenceOf (" ", false, false) + " Q", 0.3f, 4.f, 0.7f, 0.01f);
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createMasterParameterLayout()
{
    using namespace bbm::master;
    Params p;
    const juce::StringArray assign { "Stereo", "Mid", "Side" };

    addBool (p, bypass, "Bypass", false);
    addChoice (p, os, "Oversampling", { "Off", "2x", "4x" }, 0);

    addDb (p, inTrim, "Input Trim", -24.f, 24.f, 0.f);
    addBool (p, inDc, "DC Block", false);
    addBool (p, inHpfOn, "Rumble", false);
    addFloat (p, inHpfHz, "Rumble Hz", 18.f, 40.f, 22.f, 0.1f);
    addBand (p, in1On, in1Hz, in1Db, in1Q, "Low Correct", 80.f, 30.f, 200.f);
    addBand (p, in2On, in2Hz, in2Db, in2Q, "Box Correct", 250.f, 120.f, 800.f);
    addBand (p, in3On, in3Hz, in3Db, in3Q, "Presence Correct", 3000.f, 800.f, 8000.f);
    addBand (p, in4On, in4Hz, in4Db, in4Q, "Air Correct", 10000.f, 4000.f, 16000.f);

    addBool (p, sampOn, "Sampler", false);
    addChoice (p, sampVoice, "Sampler Voice", { "SP-1200", "MPC60", "SP-303" }, 0);
    addFloat (p, sampMix, "Sampler Mix", 0.f, 1.f, 0.f, 0.001f);
    addDb (p, sampLevel, "Sampler Return", -24.f, 12.f, 0.f);

    addBool (p, conOn, "Console", false);
    addChoice (p, conVoice, "Console Voice", { "Clean Line", "Solid-state", "Transformer" }, 0);
    addFloat (p, conDrive, "Console Drive", 0.f, 1.f, 0.f, 0.001f);
    addDb (p, conHead, "Console Headroom", -12.f, 12.f, 0.f);
    addDb (p, conTrim, "Console Trim", -12.f, 12.f, 0.f);
    addFloat (p, conBlend, "Console Blend", 0.f, 1.f, 1.f, 0.001f);

    addBool (p, tapeOn, "Tape", false);
    addChoice (p, tapeSpeed, "Tape Speed", { "15 ips", "30 ips" }, 1);
    addFloat (p, tapeDrive, "Tape Drive", 0.f, 1.f, 0.f, 0.001f);
    addDb (p, tapeTrim, "Playback Trim", -12.f, 12.f, 0.f);
    addFloat (p, tapeBlend, "Tape Blend", 0.f, 1.f, 0.2f, 0.001f);
    addBool (p, tapeHiss, "Tape Hiss", false);
    addBool (p, tapeWow, "Wow", false);

    addBool (p, toneOn, "Tonal EQ", false);
    addBool (p, lowOn, "Low Shelf", false);
    addFloat (p, lowHz, "Low Hz", 40.f, 200.f, 80.f, 0.1f);
    addDb (p, lowDb, "Low Shelf dB", -12.f, 12.f, 0.f);
    addChoice (p, lowAssign, "Low Assign", assign, 0);
    addBool (p, highOn, "High Shelf", false);
    addFloat (p, highHz, "High Hz", 4000.f, 16000.f, 10000.f, 0.1f, 0.5f);
    addDb (p, highDb, "High Shelf dB", -12.f, 12.f, 0.f);
    addChoice (p, highAssign, "High Assign", assign, 0);
    addBool (p, bell1On, "Bell 1", false);
    addFloat (p, bell1Hz, "Bell 1 Hz", 80.f, 8000.f, 250.f, 0.1f, 0.4f);
    addDb (p, bell1Db, "Bell 1 dB", -12.f, 12.f, 0.f);
    addFloat (p, bell1Q, "Bell 1 Q", 0.3f, 3.f, 0.7f, 0.01f);
    addChoice (p, bell1Assign, "Bell 1 Assign", assign, 0);
    addBool (p, bell2On, "Bell 2", false);
    addFloat (p, bell2Hz, "Bell 2 Hz", 200.f, 12000.f, 3500.f, 0.1f, 0.4f);
    addDb (p, bell2Db, "Bell 2 dB", -12.f, 12.f, 0.f);
    addFloat (p, bell2Q, "Bell 2 Q", 0.3f, 3.f, 0.7f, 0.01f);
    addChoice (p, bell2Assign, "Bell 2 Assign", assign, 0);
    addDb (p, boostDb, "Bass Boost", 0.f, 8.f, 0.f);
    addDb (p, attenDb, "Bass Atten", -8.f, 0.f, 0.f);
    addDb (p, tiltDb, "Tilt", -6.f, 6.f, 0.f);

    addBool (p, glueOn, "Glue", false);
    addChoice (p, gluePos, "Glue Position", { "Master", "Mix Bus" }, 0);
    addChoice (p, glueMode, "Glue Mode", { "VCA", "Discrete", "Variable-Mu" }, 0);
    addDb (p, glueThr, "Glue Threshold", -36.f, 0.f, -18.f);
    addFloat (p, glueRatio, "Glue Ratio", 1.f, 10.f, 2.f, 0.01f);
    addFloat (p, glueKnee, "Glue Knee", 0.f, 18.f, 6.f, 0.1f);
    addFloat (p, glueAtk, "Glue Attack", 1.f, 80.f, 30.f, 0.1f);
    addFloat (p, glueRel, "Glue Release", 20.f, 500.f, 100.f, 0.1f);
    addFloat (p, glueHpf, "Glue Detector HPF", 20.f, 200.f, 80.f, 0.1f);
    addDb (p, glueMake, "Glue Makeup", 0.f, 12.f, 0.f);
    addFloat (p, glueMix, "Glue Mix", 0.f, 1.f, 1.f, 0.001f);
    addFloat (p, glueCap, "Glue Cap", 0.2f, 12.f, 6.f, 0.1f);

    addBool (p, dynOn, "Dynamic EQ", false);
    addBool (p, dyn1On, "Dyn Band 1", false);
    addFloat (p, dyn1Hz, "Dyn 1 Hz", 40.f, 1000.f, 180.f, 0.1f, 0.4f);
    addFloat (p, dyn1Q, "Dyn 1 Q", 0.4f, 4.f, 1.f, 0.01f);
    addFloat (p, dyn1Range, "Dyn 1 Range", 0.f, 6.f, 1.5f, 0.1f);
    addDb (p, dyn1Thr, "Dyn 1 Threshold", -36.f, 0.f, -18.f);
    addFloat (p, dyn1Atk, "Dyn 1 Attack", 1.f, 80.f, 15.f, 0.1f);
    addFloat (p, dyn1Rel, "Dyn 1 Release", 20.f, 400.f, 120.f, 0.1f);
    addBool (p, dyn2On, "Dyn Band 2", false);
    addFloat (p, dyn2Hz, "Dyn 2 Hz", 400.f, 12000.f, 3500.f, 0.1f, 0.4f);
    addFloat (p, dyn2Q, "Dyn 2 Q", 0.4f, 4.f, 1.f, 0.01f);
    addFloat (p, dyn2Range, "Dyn 2 Range", 0.f, 6.f, 1.5f, 0.1f);
    addDb (p, dyn2Thr, "Dyn 2 Threshold", -36.f, 0.f, -18.f);
    addFloat (p, dyn2Atk, "Dyn 2 Attack", 1.f, 40.f, 8.f, 0.1f);
    addFloat (p, dyn2Rel, "Dyn 2 Release", 20.f, 300.f, 80.f, 0.1f);
    addBool (p, deessOn, "De-esser", false);
    addFloat (p, deessHz, "De-ess Hz", 4000.f, 12000.f, 7000.f, 1.f, 0.5f);
    addFloat (p, deessRange, "De-ess Range", 0.f, 8.f, 1.5f, 0.1f);

    addBool (p, mbOn, "Multiband", false);
    addFloat (p, mbLowHz, "Low Crossover", 60.f, 300.f, 110.f, 0.1f);
    addFloat (p, mbHighHz, "High Crossover", 1000.f, 8000.f, 3000.f, 0.1f, 0.5f);
    addChoice (p, mbSolo, "Band Solo", { "Off", "Low", "Mid", "High" }, 0);
    addBool (p, mbLOn, "Low Band", true);
    addDb (p, mbLThr, "Low Threshold", -36.f, 0.f, -20.f);
    addFloat (p, mbLRatio, "Low Ratio", 1.f, 4.f, 1.35f, 0.01f);
    addFloat (p, mbLAtk, "Low Attack", 5.f, 80.f, 45.f, 0.1f);
    addFloat (p, mbLRel, "Low Release", 40.f, 400.f, 180.f, 0.1f);
    addFloat (p, mbLCap, "Low Cap", 0.2f, 6.f, 1.f, 0.1f);
    addBool (p, mbMOn, "Mid Band", true);
    addDb (p, mbMThr, "Mid Threshold", -36.f, 0.f, -20.f);
    addFloat (p, mbMRatio, "Mid Ratio", 1.f, 4.f, 1.25f, 0.01f);
    addFloat (p, mbMAtk, "Mid Attack", 2.f, 60.f, 25.f, 0.1f);
    addFloat (p, mbMRel, "Mid Release", 30.f, 300.f, 120.f, 0.1f);
    addFloat (p, mbMCap, "Mid Cap", 0.2f, 6.f, 1.f, 0.1f);
    addBool (p, mbHOn, "High Band", true);
    addDb (p, mbHThr, "High Threshold", -36.f, 0.f, -20.f);
    addFloat (p, mbHRatio, "High Ratio", 1.f, 4.f, 1.2f, 0.01f);
    addFloat (p, mbHAtk, "High Attack", 1.f, 40.f, 12.f, 0.1f);
    addFloat (p, mbHRel, "High Release", 20.f, 250.f, 80.f, 0.1f);
    addFloat (p, mbHCap, "High Cap", 0.2f, 6.f, 1.f, 0.1f);

    addBool (p, stOn, "Stereo", false);
    addDb (p, stMid, "Mid", -12.f, 12.f, 0.f);
    addDb (p, stSide, "Side", -12.f, 12.f, 0.f);
    addFloat (p, stBal, "Balance", -1.f, 1.f, 0.f, 0.001f);
    addBool (p, stHpfOn, "Side HPF", false);
    addFloat (p, stHpfHz, "Side HPF Hz", 40.f, 200.f, 90.f, 0.1f);
    addFloat (p, stHpfBlend, "Side HPF Blend", 0.f, 1.f, 1.f, 0.001f);

    addBool (p, clipOn, "Clipper", false);
    addDb (p, clipThr, "Clip Threshold", -12.f, 0.f, -1.f);
    addFloat (p, clipHard, "Clip Hardness", 0.f, 1.f, 0.f, 0.001f);
    addDb (p, clipComp, "Clip Compensation", 0.f, 6.f, 0.f);
    addDb (p, finishTrim, "Finish Trim", -24.f, 12.f, 0.f);
    addBool (p, limOn, "Limiter", false);
    addChoice (p, limMode, "Limiter Mode", { "Classic", "Adaptive" }, 0);
    addFloat (p, limLook, "Lookahead", 0.5f, 5.f, 1.5f, 0.01f);
    addFloat (p, limRel, "Limiter Release", 20.f, 500.f, 100.f, 0.1f);
    addDb (p, limCeil, "Ceiling", -12.f, 0.f, -0.3f);
    addDb (p, limDrive, "Limiter Drive", 0.f, 12.f, 0.f);
    addBool (p, guardOn, "True-Peak Guard", false);
    addDb (p, guardCeil, "Guard Ceiling", -6.f, 0.f, -1.f);
    addChoice (p, dither, "Dither", { "Off", "16-bit", "24-bit" }, 0);

    return { p.begin(), p.end() };
}
