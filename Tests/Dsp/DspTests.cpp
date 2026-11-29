#include "DSP/Dynamics/VCACompressor.h"
#include "DSP/Filters/Crossover.h"
#include "DSP/Reverb/ReverbEngine.h"
#include "DSP/Delay/DelayEngine.h"
#include "DSP/Saturation/MagneticDynamics.h"
#include "DSP/Saturation/Saturation.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "PluginProcessor.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <set>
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

void fillSine (juce::AudioBuffer<float>& buffer, float frequency, double sampleRate, float amplitude)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float x = amplitude * std::sin (6.2831853f * frequency * (float) i / (float) sampleRate);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, x);
    }
}

void disableSidechain (BoomBapMixAudioProcessor& processor)
{
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.inputBuses.add (juce::AudioChannelSet::disabled());
    layout.outputBuses.add (juce::AudioChannelSet::stereo());
    processor.setBusesLayout (layout);
}

void setRaw (BoomBapMixAudioProcessor& processor, const char* id, float raw)
{
    if (auto* param = processor.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (raw));
}

float steadyRms (BoomBapMixAudioProcessor& processor, float frequency)
{
    processor.prepareToPlay (48000.0, 1024);
    const int channels = std::max (2, processor.getTotalNumInputChannels());
    juce::AudioBuffer<float> buffer (channels, 8192);
    buffer.clear();
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float x = 0.2f * std::sin (6.2831853f * frequency * (float) i / 48000.f);
        buffer.setSample (0, i, x);
        buffer.setSample (1, i, x);
    }
    juce::MidiBuffer midi;
    processor.processBlock (buffer, midi);
    double energy = 0.0;
    const int start = 2500;
    for (int i = start; i < buffer.getNumSamples(); ++i)
        energy += (double) buffer.getSample (0, i) * buffer.getSample (0, i);
    return (float) std::sqrt (energy / (double) (buffer.getNumSamples() - start));
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    {
        bbm::ThreeBandSplit split;
        split.set (48000.0, 2000.f, 8000.f);
        double inEnergy = 0.0, outEnergy = 0.0;
        const int n = 4800;
        for (int i = 0; i < n; ++i)
        {
            const float x = std::sin (6.2831853f * 200.f * (float) i / 48000.f);
            float low, mid, high;
            split.process (x, low, mid, high);
            if (i > 1000)
            {
                inEnergy += (double) x * x;
                const float y = low + mid + high;
                outEnergy += (double) y * y;
            }
        }
        const float ratio = (float) (outEnergy / std::max (1.0e-9, inEnergy));
        expect (ratio > 0.9f && ratio < 1.1f, "crossover sum stays near unity magnitude");
    }

    {
        bbm::StereoVCA vca;
        vca.prepare (48000.0, 20.f);
        bbm::VCASettings settings;
        settings.enabled = true;
        settings.thresholdDb = -20.f;
        settings.ratio = 4.f;
        settings.attackSec = 0.003f;
        settings.releaseSec = 0.05f;
        settings.kneeDb = 0.f;
        settings.mix = 1.f;
        const float a = bbm::onePoleCoef (settings.attackSec, 48000.f);
        const float r = bbm::onePoleCoef (settings.releaseSec, 48000.f);
        double inSq = 0.0, outSq = 0.0;
        for (int i = 0; i < 48000; ++i)
        {
            float l = 0.9f * std::sin (6.2831853f * 220.f * (float) i / 48000.f);
            float right = l;
            const float before = l;
            vca.process (l, right, settings, a, r);
            if (i > 8000)
            {
                inSq += (double) before * before;
                outSq += (double) l * l;
            }
        }
        expect (vca.grDb > 6.f, "compressor reports gain reduction");
        expect (outSq < inSq * 0.8, "compressor lowers a hot sine");
    }

    {
        bbm::MagneticDynamics mag;
        mag.prepare (48000.0);
        bbm::MagneticSettings settings;
        settings.enabled = true;
        settings.vca = false;
        settings.transformer = true;
        settings.intensity = 0.f;
        settings.makeupDb = 0.f;
        settings.outputDb = 0.f;
        settings.mix = 1.f;
        float maxDiff = 0.f;
        for (int i = 0; i < 1000; ++i)
        {
            float l = 0.2f * std::sin (0.1f * (float) i);
            float r = -0.15f * std::cos (0.07f * (float) i);
            const float inL = l, inR = r;
            mag.process (l, r, settings, 48000.f);
            maxDiff = std::max (maxDiff, std::abs (l - inL) + std::abs (r - inR));
        }
        expect (maxDiff < 1.0e-4f, "flux intensity 0 at unity drive is neutral");
    }

    {
        float tapeState = 0.f;
        double tapeAsym = 0.0, transformerAsym = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            const float x = 0.8f * std::sin (6.2831853f * 220.f * (float) i / 48000.f);
            const float tape = bbm::tapeSample (x, 0.8f, tapeState);
            const float iron = bbm::transformerSample (x, 0.8f);
            tapeAsym += std::abs ((double) tape * tape * tape);
            transformerAsym += std::abs ((double) iron * iron * iron);
        }
        expect (std::abs (tapeAsym - transformerAsym) > 1.0, "tape and transformer transfers differ");
    }

    {
        bbm::ReverbEngine reverb;
        reverb.prepare (48000.0);
        reverb.setMode (1, 48000.0);
        double energy = 0.0;
        float peak = 0.f;
        for (int i = 0; i < 48000; ++i)
        {
            const float in = i == 0 ? 1.f : 0.f;
            float l = 0.f, r = 0.f;
            reverb.process (in, in, l, r, 1.2f, 0.4f, 0.6f, 48000.f);
            energy += (double) l * l + (double) r * r;
            peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
        expect (energy > 0.01 && peak < 8.f, "plate reverb is finite and audible");
    }

    {
        bbm::DelayEngine delay;
        delay.prepare (48000.0);
        float peak = 0.f;
        for (int i = 0; i < 96000; ++i)
        {
            const float in = i < 200 ? 0.8f : 0.f;
            float l = 0.f, r = 0.f;
            delay.process (in, in, l, r, 5, 180.f, 0.9f, 120.f, 4000.f, 0.f, 48000.f);
            peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
        }
        expect (peak < 8.f && peak > 0.05f, "delay feedback stays bounded");
    }

    {
        BoomBapMixAudioProcessor processor;
        disableSidechain (processor);
        if (auto* bypass = processor.apvts.getParameter (bbm::ids::bypass))
            bypass->setValueNotifyingHost (1.f);
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        fillSine (buffer, 440.f, 48000.0, 0.25f);
        juce::AudioBuffer<float> original;
        original.makeCopyOf (buffer);
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        float maxDiff = 0.f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            maxDiff = std::max (maxDiff, std::abs (buffer.getSample (0, i) - original.getSample (0, i)));
        expect (maxDiff < 1.0e-5f, "bypass at zero latency matches the input");
    }

    {
        BoomBapMixAudioProcessor processor;
        disableSidechain (processor);
        processor.prepareToPlay (48000.0, 128);
        juce::AudioBuffer<float> buffer (2, 128);
        buffer.clear();
        buffer.setSample (0, 0, std::nanf (""));
        buffer.setSample (1, 3, std::numeric_limits<float>::infinity());
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        bool finite = true;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                finite = finite && std::isfinite (buffer.getSample (ch, i));
        expect (finite, "non-finite input does not escape");
    }

    {
        BoomBapMixAudioProcessor processor;
        disableSidechain (processor);
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        buffer.clear();
        juce::MidiBuffer midi;
        processor.processBlock (buffer, midi);
        float peak = 0.f;
        for (int i = 0; i < 256; ++i)
            peak = std::max (peak, std::abs (buffer.getSample (0, i)) + std::abs (buffer.getSample (1, i)));
        expect (peak < 1.0e-4f, "silence stays silent in the default drum mode");
    }

    {
        int drum = 0, sample = 0, bass = 0;
        std::set<std::string> names;
        bool unique = true;
        for (const auto& preset : bbm::factoryPresets())
        {
            const std::string key = std::to_string (preset.mode) + ":" + preset.name;
            if (! names.insert (key).second)
                unique = false;
            if (preset.mode == 0) ++drum;
            else if (preset.mode == 1) ++sample;
            else if (preset.mode == 2) ++bass;
        }
        expect (drum >= 16 && sample >= 42 && bass >= 36, "factory preset counts");
        expect (unique, "preset names are unique inside each mode");
        std::cout << "COUNTS drum " << drum << " sample " << sample << " bass " << bass << "\n";
    }

    {
        BoomBapMixAudioProcessor processor;
        auto set = [&processor] (const char* id, float raw)
        {
            if (auto* param = processor.apvts.getParameter (id))
                param->setValueNotifyingHost (param->convertTo0to1 (raw));
        };
        set (bbm::ids::drumPunch, 0.65f);
        set (bbm::ids::sampleDust, 0.4f);
        set (bbm::ids::bassWeight, 0.55f);
        set (bbm::ids::mode, 1.f);
        juce::MemoryBlock state;
        processor.getStateInformation (state);
        BoomBapMixAudioProcessor restored;
        restored.setStateInformation (state.getData(), (int) state.getSize());
        restored.setCurrentProgram (0);
        expect (std::abs (restored.value (bbm::ids::drumPunch) - 0.65f) < 0.02f, "drum state survives reload");
        expect (std::abs (restored.value (bbm::ids::sampleDust) - 0.4f) < 0.02f, "sample state survives reload");
        expect (std::abs (restored.value (bbm::ids::bassWeight) - 0.55f) < 0.02f, "bass state survives reload");
        expect (std::lround (restored.value (bbm::ids::mode)) == 1, "selected mode survives reload");
    }

    {
        BoomBapMixAudioProcessor dry;
        BoomBapMixAudioProcessor ducked;
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        dry.setBusesLayout (layout);
        ducked.setBusesLayout (layout);
        auto engage = [] (BoomBapMixAudioProcessor& p, float depth)
        {
            if (auto* mode = p.apvts.getParameter (bbm::ids::mode))
                mode->setValueNotifyingHost (mode->convertTo0to1 (2.f));
            if (auto* d = p.apvts.getParameter (bbm::ids::bassKickDepth))
                d->setValueNotifyingHost (d->convertTo0to1 (depth));
            if (auto* k = p.apvts.getParameter (bbm::ids::bassKick))
                k->setValueNotifyingHost (k->convertTo0to1 (depth));
        };
        engage (dry, 1.f);
        engage (ducked, 1.f);
        dry.prepareToPlay (48000.0, 256);
        ducked.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> silent (4, 4800);
        juce::AudioBuffer<float> pulsed (4, 4800);
        for (int i = 0; i < 4800; ++i)
        {
            const float bass = 0.4f * std::sin (6.2831853f * 60.f * (float) i / 48000.f);
            silent.setSample (0, i, bass);
            silent.setSample (1, i, bass);
            pulsed.setSample (0, i, bass);
            pulsed.setSample (1, i, bass);
            if ((i / 400) % 2 == 0)
            {
                pulsed.setSample (2, i, 0.9f);
                pulsed.setSample (3, i, 0.9f);
            }
        }
        juce::MidiBuffer midi;
        dry.processBlock (silent, midi);
        ducked.processBlock (pulsed, midi);
        double silentSq = 0.0, pulsedSq = 0.0;
        for (int i = 1000; i < 4800; ++i)
        {
            silentSq += (double) silent.getSample (0, i) * silent.getSample (0, i);
            pulsedSq += (double) pulsed.getSample (0, i) * pulsed.getSample (0, i);
        }
        expect (pulsedSq < silentSq * 0.95, "a real sidechain ducks the bass");
        expect (dry.meters.sidechain.load() == 0, "silent sidechain is reported disconnected");
    }

    {
        auto ratio = [] (float frequency, float boxDb)
        {
            BoomBapMixAudioProcessor cut;
            BoomBapMixAudioProcessor flat;
            disableSidechain (cut);
            disableSidechain (flat);
            for (auto* processor : { &cut, &flat })
            {
                setRaw (*processor, bbm::ids::mode, 0.f);
                setRaw (*processor, bbm::ids::drumBoxHz, 300.f);
                setRaw (*processor, bbm::ids::drumBoxQ, 1.4f);
            }
            setRaw (cut, bbm::ids::drumBoxDb, boxDb);
            const float shaped = steadyRms (cut, frequency);
            const float open = steadyRms (flat, frequency);
            return shaped / std::max (1.0e-6f, open);
        };
        expect (ratio (300.f, -8.f) < ratio (2000.f, -8.f) * 0.75f, "a 300 Hz box cut drops that band more than 2 kHz");
    }

    {
        BoomBapMixAudioProcessor smiled;
        BoomBapMixAudioProcessor dry;
        disableSidechain (smiled);
        disableSidechain (dry);
        setRaw (smiled, bbm::ids::drumCrushMix, 1.f);
        setRaw (smiled, bbm::ids::drumCrushDrive, 0.f);
        setRaw (smiled, bbm::ids::drumSmashRatio, 1.f);
        setRaw (smiled, bbm::ids::drumSmileLow, 6.f);
        setRaw (smiled, bbm::ids::drumSmileAir, 6.f);
        const float wet = steadyRms (smiled, 60.f);
        const float plain = steadyRms (dry, 60.f);
        expect (wet > plain * 1.15f, "smile wet is not a copy of dry");
    }

    {
        auto level = [] (float q)
        {
            BoomBapMixAudioProcessor processor;
            disableSidechain (processor);
            setRaw (processor, bbm::ids::mode, 1.f);
            setRaw (processor, bbm::ids::sampleLpf, 900.f);
            setRaw (processor, bbm::ids::sampleLpfQ, q);
            return steadyRms (processor, 900.f);
        };
        const float soft = level (0.7f);
        const float sharp = level (3.5f);
        expect (std::abs (sharp - soft) / std::max (1.0e-6f, soft) > 0.08f, "raising sample Q changes the low-pass");
    }

    {
        auto ratio = [] (float frequency, float cutDb)
        {
            BoomBapMixAudioProcessor cut;
            BoomBapMixAudioProcessor flat;
            disableSidechain (cut);
            disableSidechain (flat);
            for (auto* processor : { &cut, &flat })
            {
                setRaw (*processor, bbm::ids::mode, 2.f);
                setRaw (*processor, bbm::ids::bassKickNoteHz, 70.f);
            }
            setRaw (cut, bbm::ids::bassKickNoteDb, cutDb);
            return steadyRms (cut, frequency) / std::max (1.0e-6f, steadyRms (flat, frequency));
        };
        expect (ratio (70.f, -8.f) < ratio (400.f, -8.f) * 0.75f, "a bass kick-note cut drops that frequency more than 400 Hz");
    }

    {
        BoomBapMixAudioProcessor open;
        BoomBapMixAudioProcessor ducked;
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        open.setBusesLayout (layout);
        ducked.setBusesLayout (layout);
        setRaw (open, bbm::ids::mode, 1.f);
        setRaw (ducked, bbm::ids::mode, 1.f);
        setRaw (ducked, bbm::ids::sampleKickDepth, 1.f);
        const float dry = steadyRms (open, 440.f);
        const float wet = steadyRms (ducked, 440.f);
        expect (wet > dry * 0.97f && wet < dry * 1.03f, "sample duck stays at unity with a silent sidechain");
        expect (ducked.meters.sidechain.load() == 0, "silent sample sidechain is reported disconnected");
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}
