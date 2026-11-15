#include "PluginProcessor.h"
#include "dsp/FactoryPresets.h"
#include "dsp/LabChain.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
int gFailures = 0;

void expect (bool condition, const char* file, int line, const char* text)
{
    if (! condition)
    {
        std::printf ("FAIL %s:%d: %s\n", file, line, text);
        ++gFailures;
    }
}

void expectNear (double actual, double expected, double tolerance, const char* file, int line, const char* text)
{
    if (! (std::abs (actual - expected) <= tolerance))
    {
        std::printf ("FAIL %s:%d: %s actual=%g expected=%g tol=%g\n", file, line, text, actual, expected, tolerance);
        ++gFailures;
    }
}

#define EXPECT(cond) expect ((cond), __FILE__, __LINE__, #cond)
#define EXPECT_NEAR(actual, expected, tol) expectNear ((double) (actual), (double) (expected), (double) (tol), __FILE__, __LINE__, #actual)

void render (BoomBapLabAudioProcessor& processor, std::vector<float>& input, std::vector<float>& output)
{
    processor.prepareToPlay (48000.0, (int) input.size());
    juce::AudioBuffer<float> buffer (2, (int) input.size());
    for (int index = 0; index < (int) input.size(); ++index)
    {
        buffer.setSample (0, index, input[(size_t) index]);
        buffer.setSample (1, index, input[(size_t) index]);
    }
    juce::MidiBuffer midi;
    processor.processBlock (buffer, midi);
    output.resize (input.size());
    for (int index = 0; index < (int) input.size(); ++index)
        output[(size_t) index] = buffer.getSample (0, index);
}

void testIdentity()
{
    BoomBapLabAudioProcessor processor;
    const int count = 512;
    std::vector<float> input (count), output;
    for (int index = 0; index < count; ++index)
        input[(size_t) index] = 0.4f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) index / 48000.0f);

    processor.setCurrentProgram (0);
    render (processor, input, output);
    for (int index = 0; index < count; ++index)
        EXPECT_NEAR (output[(size_t) index], input[(size_t) index], 1.0e-5);

    if (auto* amount = processor.apvts.getParameter (ids::amount))
        amount->setValueNotifyingHost (amount->convertTo0to1 (0.0f));
    if (auto* drive = processor.apvts.getParameter (ids::driveDb))
        drive->setValueNotifyingHost (drive->convertTo0to1 (12.0f));
    if (auto* glue = processor.apvts.getParameter (ids::glueBypass))
        glue->setValueNotifyingHost (0.0f);
    processor.reset();
    render (processor, input, output);
    for (int index = 0; index < count; ++index)
        EXPECT_NEAR (output[(size_t) index], input[(size_t) index], 1.0e-5);

    if (auto* bypass = processor.apvts.getParameter (ids::globalBypass))
        bypass->setValueNotifyingHost (1.0f);
    if (auto* amount = processor.apvts.getParameter (ids::amount))
        amount->setValueNotifyingHost (amount->convertTo0to1 (100.0f));
    processor.reset();
    render (processor, input, output);
    for (int index = 32; index < count; ++index)
        EXPECT_NEAR (output[(size_t) index], input[(size_t) index], 1.0e-4);
}

void testSplitReconstruction()
{
    LabChain chain;
    chain.prepare (48000.0, 1);
    juce::AudioBuffer<float> buffer (1, 1024);
    for (int index = 0; index < buffer.getNumSamples(); ++index)
        buffer.setSample (0, index, 0.5f * std::sin (juce::MathConstants<float>::twoPi * 90.0f * (float) index / 48000.0f));

    ParameterSnapshot snapshot;
    snapshot.repairBypass = true;
    snapshot.samplerProfile = (int) SamplerProfile::off;
    snapshot.glueBypass = true;
    snapshot.crushBypass = true;
    snapshot.lowRoute = (int) LowRoute::complementary;
    snapshot.bassLevelDb = 0.0f;
    snapshot.bassDriveDb = 0.0f;
    snapshot.bassResonance = 0.0f;
    snapshot.harmonicReturnDb = -36.0f;
    snapshot.monoAmount = 0.0f;
    snapshot.duckDepthDb = 0.0f;
    snapshot.amount = 1.0f;
    snapshot.outputDb = 0.0f;
    snapshot.globalBypass = false;

    juce::AudioBuffer<float> dry;
    dry.makeCopyOf (buffer);
    chain.process (buffer, nullptr, snapshot, {});
    for (int index = 0; index < buffer.getNumSamples(); ++index)
        EXPECT_NEAR (buffer.getSample (0, index), dry.getSample (0, index), 1.0e-5);
}

void testSamplerProfiles()
{
    auto renderProfile = [] (SamplerProfile profile)
    {
        LabChain chain;
        chain.prepare (48000.0, 1);
        juce::AudioBuffer<float> buffer (1, 4096);
        double energy = 0.0;
        bool finite = true;
        for (int index = 0; index < buffer.getNumSamples(); ++index)
        {
            const float sample = 0.6f * std::sin (juce::MathConstants<float>::twoPi * 12000.0f * (float) index / 48000.0f);
            buffer.setSample (0, index, sample);
        }
        ParameterSnapshot snapshot;
        snapshot.samplerProfile = (int) profile;
        snapshot.replayLpHz = 16000.0f;
        snapshot.amount = 1.0f;
        chain.process (buffer, nullptr, snapshot, {});
        for (int index = 256; index < buffer.getNumSamples(); ++index)
        {
            const float sample = buffer.getSample (0, index);
            finite = finite && std::isfinite (sample);
            energy += (double) sample * (double) sample;
        }
        EXPECT (finite);
        return energy;
    };

    const double crate = renderProfile (SamplerProfile::crate26);
    const double studio = renderProfile (SamplerProfile::studio44);
    EXPECT (crate > 0.0);
    EXPECT (studio > 0.0);
    EXPECT (std::abs (crate - studio) / juce::jmax (crate, studio) > 0.05);
}

void testPresets()
{
    EXPECT (kFactoryPresetCount == (int) factoryPresets().size());
    BoomBapLabAudioProcessor processor;
    EXPECT (processor.getName() == "Boom Bap Lab");
    EXPECT (processor.apvts.getParameter ("echoTime") != nullptr);
    EXPECT (processor.apvts.getParameter ("vinylBed") != nullptr);
    EXPECT (processor.apvts.getParameter ("vcaThreshold") == nullptr);

    bool foundWear = false;
    bool foundSlap = false;
    bool foundEighty = false;
    int masterCount = 0;
    for (int index = 0; index < kFactoryPresetCount; ++index)
    {
        processor.setCurrentProgram (index);
        const auto& preset = factoryPresets()[(size_t) index];
        EXPECT (processor.getProgramName (index) == preset.name);
        EXPECT (processor.getCurrentProgram() == index);
        if (auto* profile = processor.apvts.getRawParameterValue (ids::samplerProfile))
            EXPECT ((int) std::lround (profile->load()) == preset.samplerProfile);
        if (auto* route = processor.apvts.getRawParameterValue (ids::lowRoute))
            EXPECT ((int) std::lround (route->load()) == preset.lowRoute);
        if (auto* echo = processor.apvts.getRawParameterValue (ids::echoMode))
            EXPECT ((int) std::lround (echo->load()) == preset.echoMode);
        if (auto* space = processor.apvts.getRawParameterValue (ids::spaceType))
            EXPECT ((int) std::lround (space->load()) == preset.spaceType);
        foundWear = foundWear || std::string (preset.name) == "Light Record Wear";
        foundSlap = foundSlap || std::string (preset.name) == "Snare Slap";
        foundEighty = foundEighty || std::string (preset.name) == "Eighty Slap";
        if (std::string (preset.group) == "Master")
        {
            EXPECT (preset.lowRoute == (int) LowRoute::off);
            EXPECT (preset.duckDepthDb == 0.0f);
            EXPECT (preset.hpHz <= 32.0f);
            EXPECT (preset.bassDriveDb == 0.0f);
            EXPECT (preset.bassLevelDb == 0.0f);
            EXPECT (preset.wowCents == 0.0f);
            EXPECT (preset.flutterCents == 0.0f);
            EXPECT (preset.crushBypass);
            EXPECT (preset.shelfDb <= 1.2f);
            EXPECT (preset.shelfDb >= 0.0f);
            EXPECT (preset.bodyDb == 0.0f);
            ++masterCount;
        }
    }
    EXPECT (foundWear);
    EXPECT (foundSlap);
    EXPECT (foundEighty);
    EXPECT (masterCount == 36);

    processor.setCurrentProgram (0);
    if (auto* echo = processor.apvts.getRawParameterValue (ids::echoMode))
        EXPECT ((int) std::lround (echo->load()) == (int) EchoMode::off);
    if (auto* vinyl = processor.apvts.getRawParameterValue (ids::vinylBedDb))
        EXPECT (vinyl->load() <= -79.0f);

    processor.setCurrentProgram (10);
    if (auto* profile = processor.apvts.getRawParameterValue (ids::samplerProfile))
        EXPECT ((int) std::lround (profile->load()) == (int) SamplerProfile::crate26);
    processor.setCurrentProgram (17);
    if (auto* route = processor.apvts.getRawParameterValue (ids::lowRoute))
        EXPECT ((int) std::lround (route->load()) == (int) LowRoute::bassOnly);
}

void testEchoTiming()
{
    BoomBapLabAudioProcessor processor;
    processor.setCurrentProgram (0);
    auto set = [&processor] (const char* parameterId, float raw)
    {
        if (auto* parameter = processor.apvts.getParameter (parameterId))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
    };
    set (ids::echoMode, (float) EchoMode::time);
    set (ids::echoTimeMs, 80.0f);
    set (ids::echoFeedback, 0.0f);
    set (ids::echoReturnDb, 0.0f);
    set (ids::echoHpHz, 20.0f);
    set (ids::echoLpHz, 18000.0f);
    set (ids::amount, 100.0f);
    processor.reset();

    const int count = 5000;
    std::vector<float> input (count, 0.0f), output;
    input[0] = 1.0f;
    render (processor, input, output);
    EXPECT_NEAR (output[0], 1.0, 0.05);

    int peakIndex = 0;
    float peak = 0.0f;
    for (int index = 100; index < count; ++index)
    {
        const float magnitude = std::abs (output[(size_t) index]);
        if (magnitude > peak)
        {
            peak = magnitude;
            peakIndex = index;
        }
    }
    EXPECT_NEAR (peakIndex, 3840, 2.0);
    EXPECT (peak > 0.5f);
}

} // namespace

int main()
{
    testIdentity();
    testSplitReconstruction();
    testSamplerProfiles();
    testPresets();
    testEchoTiming();

    if (gFailures == 0)
    {
        std::printf ("All tests passed\n");
        return 0;
    }

    std::printf ("%d tests failed\n", gFailures);
    return 1;
}
