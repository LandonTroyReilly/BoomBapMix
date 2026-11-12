#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <string>

namespace
{
int failures = 0;

void expect (bool condition, const char* name)
{
    if (condition)
        std::cout << "PASS " << name << "\n";
    else
    {
        std::cout << "FAIL " << name << "\n";
        ++failures;
    }
}

void setRaw (BoomBapMasterAudioProcessor& processor, const char* id, float raw)
{
    if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (processor.apvts.getParameter (id)))
        param->setValueNotifyingHost (param->convertTo0to1 (raw));
}

float readRaw (BoomBapMasterAudioProcessor& processor, const char* id)
{
    return processor.value (id, -999.f);
}

void render (BoomBapMasterAudioProcessor& processor, juce::AudioBuffer<float>& buffer)
{
    juce::MidiBuffer midi;
    processor.processBlock (buffer, midi);
}

float tailRms (const juce::AudioBuffer<float>& buffer, int start)
{
    double energy = 0.0;
    const int n = buffer.getNumSamples() - start;
    for (int i = start; i < buffer.getNumSamples(); ++i)
        energy += (double) buffer.getSample (0, i) * buffer.getSample (0, i);
    return n <= 0 ? 0.f : (float) std::sqrt (energy / (double) n);
}

float tailPeak (const juce::AudioBuffer<float>& buffer, int start)
{
    float peak = 0.f;
    for (int i = start; i < buffer.getNumSamples(); ++i)
        peak = std::max (peak, std::abs (buffer.getSample (0, i)));
    return peak;
}

void fillSine (juce::AudioBuffer<float>& buffer, float frequency, float amplitude, int phase = 0)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float x = amplitude * std::sin (6.2831853f * frequency * (float) (i + phase) / 48000.f);
        buffer.setSample (0, i, x);
        buffer.setSample (1, i, x);
    }
}

bool delayedCopy (const juce::AudioBuffer<float>& input, const juce::AudioBuffer<float>& output, int delay, float tolerance)
{
    if (input.getNumSamples() != output.getNumSamples())
        return false;
    for (int i = 0; i < delay && i < output.getNumSamples(); ++i)
        if (std::abs (output.getSample (0, i)) > 1.0e-5f || std::abs (output.getSample (1, i)) > 1.0e-5f)
            return false;
    for (int i = delay; i < output.getNumSamples(); ++i)
    {
        if (std::abs (output.getSample (0, i) - input.getSample (0, i - delay)) > tolerance)
            return false;
        if (std::abs (output.getSample (1, i) - input.getSample (1, i - delay)) > tolerance)
            return false;
    }
    return true;
}

juce::AudioBuffer<float> shaped (int samples)
{
    juce::AudioBuffer<float> buffer (2, samples);
    for (int i = 0; i < samples; ++i)
    {
        const float x = 0.31f * std::sin (0.17f * (float) i) + 0.11f * std::sin (0.043f * (float) i + 0.4f);
        buffer.setSample (0, i, x);
        buffer.setSample (1, i, x * 0.8f - 0.05f * std::sin (0.09f * (float) i));
    }
    return buffer;
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    using namespace bbm::master;

    expect (masterPresets().size() == 7, "seven factory presets");
    {
        std::string names;
        bool unique = true;
        for (const auto& preset : masterPresets())
        {
            if (names.find (std::string ("|") + preset.name + "|") != std::string::npos)
                unique = false;
            names += "|" + std::string (preset.name) + "|";
        }
        expect (unique, "preset names are unique");
    }

    {
        BoomBapMasterAudioProcessor processor;
        expect (processor.getBusCount (true) == 1, "stereo input and no sidechain");
        expect (processor.getBusCount (false) == 1, "stereo output only");
        expect (! processor.acceptsMidi(), "no midi input");
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        expect (! processor.isBusesLayoutSupported (mono), "mono is rejected");
        juce::AudioProcessor::BusesLayout stereo;
        stereo.inputBuses.add (juce::AudioChannelSet::stereo());
        stereo.outputBuses.add (juce::AudioChannelSet::stereo());
        expect (processor.isBusesLayoutSupported (stereo), "stereo is the supported layout");
        processor.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> silent (2, 2048);
        silent.clear();
        render (processor, silent);
        expect (tailPeak (silent, 0) < 1.0e-5f, "silence stays silent");
    }

    {
        BoomBapMasterAudioProcessor dry;
        dry.prepareToPlay (48000.0, 1024);
        const int delay = dry.getLatencySamples();
        auto input = shaped (8192);
        auto output = input;
        render (dry, output);
        expect (delay > 0 && delayedCopy (input, output, delay, 1.0e-5f), "unity bypass nulls a delayed copy");

        BoomBapMasterAudioProcessor bypassed;
        setRaw (bypassed, bypass, 1.f);
        bypassed.prepareToPlay (48000.0, 1024);
        auto bypassOut = input;
        render (bypassed, bypassOut);
        expect (delayedCopy (input, bypassOut, bypassed.getLatencySamples(), 1.0e-5f), "global bypass nulls the same delay");

        BoomBapMasterAudioProcessor glue;
        setRaw (glue, glueOn, 1.f);
        setRaw (glue, glueRatio, 1.f);
        setRaw (glue, glueThr, 0.f);
        glue.prepareToPlay (48000.0, 1024);
        auto glueOut = input;
        render (glue, glueOut);
        expect (delayedCopy (input, glueOut, glue.getLatencySamples(), 1.0e-4f), "glue at unity ratio stays a delayed copy");

        BoomBapMasterAudioProcessor image;
        setRaw (image, stOn, 1.f);
        setRaw (image, stMid, 0.f);
        setRaw (image, stSide, 0.f);
        setRaw (image, stBal, 0.f);
        image.prepareToPlay (48000.0, 1024);
        auto imageOut = input;
        render (image, imageOut);
        expect (delayedCopy (input, imageOut, image.getLatencySamples(), 1.0e-4f), "flat mid side trim stays a delayed copy");
    }

    {
        auto tone = [] (BoomBapMasterAudioProcessor& processor, float frequency)
        {
            processor.prepareToPlay (48000.0, 1024);
            juce::AudioBuffer<float> buffer (2, 8192);
            fillSine (buffer, frequency, 0.2f);
            render (processor, buffer);
            return tailRms (buffer, 3000);
        };

        BoomBapMasterAudioProcessor flat;
        BoomBapMasterAudioProcessor corrective;
        setRaw (corrective, in1On, 1.f);
        setRaw (corrective, in1Hz, 60.f);
        setRaw (corrective, in1Db, 6.f);
        const float lowBoost = tone (corrective, 40.f) / std::max (1.0e-6f, tone (flat, 40.f));
        const float highBoost = tone (corrective, 4000.f) / std::max (1.0e-6f, tone (flat, 4000.f));
        expect (lowBoost > 1.35f && highBoost < 1.2f, "corrective low shelf lifts bass more than 4 kHz");

        BoomBapMasterAudioProcessor tonal;
        setRaw (tonal, toneOn, 1.f);
        setRaw (tonal, bell1On, 1.f);
        setRaw (tonal, bell1Hz, 250.f);
        setRaw (tonal, bell1Db, -6.f);
        setRaw (tonal, bell1Q, 0.7f);
        const float cut = tone (tonal, 250.f) / std::max (1.0e-6f, tone (flat, 250.f));
        const float away = tone (tonal, 4000.f) / std::max (1.0e-6f, tone (flat, 4000.f));
        expect (cut < 0.75f && away > 0.85f, "tonal bell cuts 250 Hz more than 4 kHz");

        BoomBapMasterAudioProcessor shelf;
        setRaw (shelf, toneOn, 1.f);
        setRaw (shelf, lowOn, 1.f);
        setRaw (shelf, lowHz, 80.f);
        setRaw (shelf, lowDb, 6.f);
        const float shelfLow = tone (shelf, 40.f) / std::max (1.0e-6f, tone (flat, 40.f));
        const float shelfHigh = tone (shelf, 4000.f) / std::max (1.0e-6f, tone (flat, 4000.f));
        expect (shelfLow > shelfHigh * 1.2f, "tonal low shelf lifts 40 Hz more than 4 kHz");
    }

    {
        BoomBapMasterAudioProcessor processor;
        setRaw (processor, glueOn, 1.f);
        setRaw (processor, glueThr, -30.f);
        setRaw (processor, glueRatio, 4.f);
        setRaw (processor, glueAtk, 2.f);
        setRaw (processor, glueRel, 80.f);
        setRaw (processor, glueHpf, 20.f);
        setRaw (processor, glueCap, 12.f);
        setRaw (processor, glueMake, 0.f);
        processor.prepareToPlay (48000.0, 1024);
        juce::AudioBuffer<float> hot (2, 8192);
        fillSine (hot, 200.f, 0.6f);
        render (processor, hot);
        BoomBapMasterAudioProcessor plain;
        plain.prepareToPlay (48000.0, 1024);
        juce::AudioBuffer<float> dry (2, 8192);
        fillSine (dry, 200.f, 0.6f);
        render (plain, dry);
        expect (processor.meters.glueGr.load() > 1.f, "glue reports gain reduction");
        expect (tailRms (hot, 3000) < tailRms (dry, 3000) * 0.8f, "glue lowers a hot sine");
    }

    {
        BoomBapMasterAudioProcessor processor;
        setRaw (processor, limOn, 1.f);
        setRaw (processor, limMode, 0.f);
        setRaw (processor, limLook, 5.f);
        setRaw (processor, limRel, 100.f);
        setRaw (processor, limCeil, -6.f);
        setRaw (processor, limDrive, 0.f);
        processor.prepareToPlay (48000.0, 1024);
        juce::AudioBuffer<float> hot (2, 8192);
        fillSine (hot, 1000.f, 0.95f);
        render (processor, hot);
        const float ceiling = std::pow (10.f, -6.f / 20.f);
        expect (tailPeak (hot, 2000) <= ceiling * 1.12f && tailPeak (hot, 2000) < 0.75f, "classic limiter holds a hot peak to the ceiling");
        expect (processor.meters.limGr.load() > 1.f, "classic limiter reports gain reduction");
    }

    {
        auto quarter = [] (BoomBapMasterAudioProcessor& processor)
        {
            processor.prepareToPlay (48000.0, 1024);
            int phase = 0;
            for (int block = 0; block < 2; ++block)
            {
                juce::AudioBuffer<float> buffer (2, 4096);
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                {
                    const float x = std::sin (1.5707963f * (float) (phase + i) + 0.78539816f);
                    buffer.setSample (0, i, x);
                    buffer.setSample (1, i, x);
                }
                phase += buffer.getNumSamples();
                render (processor, buffer);
            }
        };

        BoomBapMasterAudioProcessor open;
        quarter (open);
        const float sample = open.meters.samplePeak.load();
        const float openTrue = open.meters.truePeak.load();
        expect (openTrue > sample * 1.12f, "unguarded true-peak estimate sits above the sample peak");

        BoomBapMasterAudioProcessor guarded;
        setRaw (guarded, guardOn, 1.f);
        setRaw (guarded, guardCeil, -6.f);
        quarter (guarded);
        expect (guarded.meters.truePeak.load() < openTrue * 0.8f, "true-peak guard pulls an intersample tone down");
        expect (guarded.meters.guardGr.load() > 0.2f, "true-peak guard reports its own reduction");
    }

    {
        BoomBapMasterAudioProcessor bands;
        setRaw (bands, mbOn, 1.f);
        setRaw (bands, mbLRatio, 1.f);
        setRaw (bands, mbMRatio, 1.f);
        setRaw (bands, mbHRatio, 1.f);
        bands.prepareToPlay (48000.0, 1024);
        juce::AudioBuffer<float> split (2, 8192);
        fillSine (split, 1000.f, 0.25f);
        render (bands, split);
        BoomBapMasterAudioProcessor plain;
        plain.prepareToPlay (48000.0, 1024);
        juce::AudioBuffer<float> dry (2, 8192);
        fillSine (dry, 1000.f, 0.25f);
        render (plain, dry);
        const float ratio = tailRms (split, 4000) / std::max (1.0e-6f, tailRms (dry, 4000));
        expect (ratio > 0.85f && ratio < 1.15f, "multiband recombination stays near unity");
    }

    {
        BoomBapMasterAudioProcessor processor;
        processor.setCurrentProgram (1);
        expect (std::abs (readRaw (processor, lowDb) - 0.5f) < 0.05f, "90s punch low shelf is +0.5 dB");
        expect (std::abs (readRaw (processor, bell1Db) + 0.5f) < 0.05f, "90s punch bell is -0.5 dB");
        expect (std::abs (readRaw (processor, bell1Hz) - 250.f) < 1.f, "90s punch bell sits at 250 Hz");
        expect (std::abs (readRaw (processor, bell1Q) - 0.7f) < 0.02f, "90s punch bell Q is 0.7");
        expect (readRaw (processor, glueOn) > 0.5f, "90s punch glue is on");
        expect (std::abs (readRaw (processor, glueRatio) - 2.f) < 0.05f, "90s punch glue ratio is 2");
        expect (std::abs (readRaw (processor, glueAtk) - 30.f) < 0.2f, "90s punch glue attack is 30 ms");
        expect (std::abs (readRaw (processor, glueRel) - 100.f) < 0.2f, "90s punch glue release is 100 ms");
        expect (std::abs (readRaw (processor, glueHpf) - 80.f) < 0.5f, "90s punch detector high-pass is 80 Hz");
        expect (readRaw (processor, limOn) > 0.5f, "90s punch limiter is on");
        expect (std::abs (readRaw (processor, limLook) - 1.5f) < 0.02f, "90s punch lookahead is 1.5 ms");
        expect (std::abs (readRaw (processor, limRel) - 100.f) < 0.2f, "90s punch limiter release is 100 ms");
        expect (std::abs (readRaw (processor, limCeil) + 0.3f) < 0.05f, "90s punch ceiling is -0.3 dBFS");
        expect (readRaw (processor, sampOn) < 0.5f && readRaw (processor, guardOn) < 0.5f, "90s punch leaves other stages off");
        expect (processor.getProgramName (1) == "'90s Punch", "90s punch program name");

        juce::MemoryBlock state;
        processor.getStateInformation (state);
        BoomBapMasterAudioProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());
        expect (std::abs (readRaw (restored, lowDb) - readRaw (processor, lowDb)) < 0.01f, "90s punch state recalls the low shelf");
        expect (std::abs (readRaw (restored, limCeil) - readRaw (processor, limCeil)) < 0.01f, "90s punch state recalls the ceiling");
    }

    if (failures == 0)
        std::cout << "ALL MASTER TESTS PASSED\n";
    else
        std::cout << failures << " MASTER TESTS FAILED\n";
    return failures == 0 ? 0 : 1;
}
