#include "PluginProcessor.h"

#include "DSP/Filters/Biquad.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>

namespace
{
struct BandDef
{
    float centre;
    const char* label;
};

const BandDef bands[BoomBapSpectrumAudioProcessor::bandCount] = {
    { 26.f, "20-35" }, { 46.f, "35-60" }, { 77.f, "60-100" }, { 134.f, "100-180" },
    { 250.f, "180-350" }, { 495.f, "350-700" }, { 1025.f, "700-1.5k" }, { 2450.f, "1.5-4k" },
    { 5650.f, "4-8k" }, { 9800.f, "8-12k" }, { 15000.f, "12-20k" }
};

const float defaultRef[BoomBapSpectrumAudioProcessor::bandCount] = {
    0.04f, 0.08f, 0.14f, 0.14f, 0.12f, 0.12f, 0.12f, 0.10f, 0.07f, 0.04f, 0.03f
};

juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout params;
    juce::StringArray listen { "Off" };
    for (const auto& band : bands)
        listen.add (band.label);
    params.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sp.listen", 1 }, "Listen", listen, 0));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sp.input", 1 }, "Input",
        juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sp.mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 1.f, 0.01f), 1.f));
    params.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sp.output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.f, 12.f, 0.1f), 0.f));
    params.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "sp.levelMatch", 1 }, "Level Match", false));
    return params;
}
}

struct BoomBapSpectrumAudioProcessor::Impl
{
    static constexpr int hop = BoomBapSpectrumAudioProcessor::fftSize / 4;

    double sr = 48000.0;
    bbm::Biquad filter[bandCount][2];
    int hold[bandCount] {};

    juce::dsp::FFT fft { BoomBapSpectrumAudioProcessor::fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) BoomBapSpectrumAudioProcessor::fftSize,
                                                 juce::dsp::WindowingFunction<float>::hann, true };
    float fifoL[BoomBapSpectrumAudioProcessor::fftSize] {};
    float fifoR[BoomBapSpectrumAudioProcessor::fftSize] {};
    float work[BoomBapSpectrumAudioProcessor::fftSize * 2] {};
    float shownL[BoomBapSpectrumAudioProcessor::spectrumBins] {};
    float shownR[BoomBapSpectrumAudioProcessor::spectrumBins] {};
    float peakHold[BoomBapSpectrumAudioProcessor::spectrumBins] {};
    BoomBapSpectrumAudioProcessor::SpectrumFrame frame {};
    std::atomic<uint32_t> seq { 0 };
    int write = 0;
    int since = 0;
    bool primed = false;

    static float glide (float shown, float db) noexcept
    {
        return shown + (db - shown) * (db > shown ? 0.72f : 0.22f);
    }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        write = 0;
        since = 0;
        primed = false;
        std::fill (std::begin (fifoL), std::end (fifoL), 0.f);
        std::fill (std::begin (fifoR), std::end (fifoR), 0.f);
        std::fill (std::begin (shownL), std::end (shownL), -100.f);
        std::fill (std::begin (shownR), std::end (shownR), -100.f);
        std::fill (std::begin (peakHold), std::end (peakHold), -100.f);
        seq.store (0);
        for (int i = 0; i < bandCount; ++i)
        {
            hold[i] = 0;
            for (int ch = 0; ch < 2; ++ch)
            {
                filter[i][ch].reset();
                filter[i][ch].setBandpass (sr, bands[i].centre, 0.7f);
            }
        }
    }

    void channelDb (const float* fifo, float* raw) noexcept
    {
        std::fill (std::begin (work), std::end (work), 0.f);
        for (int i = 0; i < BoomBapSpectrumAudioProcessor::fftSize; ++i)
            work[i] = fifo[(write + i) & (BoomBapSpectrumAudioProcessor::fftSize - 1)];
        window.multiplyWithWindowingTable (work, (size_t) BoomBapSpectrumAudioProcessor::fftSize);
        fft.performFrequencyOnlyForwardTransform (work, true);
        const float fftSize = (float) BoomBapSpectrumAudioProcessor::fftSize;
        for (int bin = 0; bin < BoomBapSpectrumAudioProcessor::spectrumBins; ++bin)
        {
            const float mirror = bin == 0 ? 1.f : 2.f;
            raw[bin] = juce::Decibels::gainToDecibels (work[bin] * mirror / fftSize, -100.f);
        }
    }

    void analyse() noexcept
    {
        float rawL[BoomBapSpectrumAudioProcessor::spectrumBins];
        float rawR[BoomBapSpectrumAudioProcessor::spectrumBins];
        channelDb (fifoL, rawL);
        channelDb (fifoR, rawR);

        BoomBapSpectrumAudioProcessor::SpectrumFrame next {};
        for (int bin = 0; bin < BoomBapSpectrumAudioProcessor::spectrumBins; ++bin)
        {
            shownL[bin] = glide (shownL[bin], rawL[bin]);
            shownR[bin] = glide (shownR[bin], rawR[bin]);
            const float hot = std::max (rawL[bin], rawR[bin]);
            peakHold[bin] = hot >= peakHold[bin] ? hot : std::max (-100.f, peakHold[bin] - 0.45f);
            next.left[bin] = shownL[bin];
            next.right[bin] = shownR[bin];
            next.peak[bin] = peakHold[bin];
        }

        const auto ticket = seq.load (std::memory_order_relaxed);
        seq.store (ticket + 1, std::memory_order_release);
        frame = next;
        seq.store (ticket + 2, std::memory_order_release);
    }

    void push (float left, float right) noexcept
    {
        fifoL[write] = left;
        fifoR[write] = right;
        write = (write + 1) & (BoomBapSpectrumAudioProcessor::fftSize - 1);
        if (! primed)
        {
            if (write == 0)
            {
                primed = true;
                analyse();
            }
            return;
        }
        if (++since >= hop)
        {
            since = 0;
            analyse();
        }
    }
};

BoomBapSpectrumAudioProcessor::BoomBapSpectrumAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "SP", layout()),
      impl (std::make_unique<Impl>())
{
    for (int i = 0; i < bandCount; ++i)
        reference[i] = defaultRef[i];
}

BoomBapSpectrumAudioProcessor::~BoomBapSpectrumAudioProcessor() = default;

const char* BoomBapSpectrumAudioProcessor::bandLabel (int index) noexcept
{
    return index >= 0 && index < bandCount ? bands[index].label : "";
}

void BoomBapSpectrumAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapSpectrumAudioProcessor::loadFactoryPreset (int index)
{
    program = std::clamp (index, 0, getFactoryPresetCount() - 1);
    const float listen[] = { 0.f, 1.f, 3.f, 5.f, 6.f, 8.f, 10.f };
    setRaw ("sp.listen", listen[program]);
}

const juce::String BoomBapSpectrumAudioProcessor::getProgramName (int index)
{
    static const char* names[] = {
        "Full mix", "Sub 20-35", "Kick 60-100", "Low mid 180-350",
        "Box 350-700", "Presence 1.5-4k", "Air 8-12k"
    };
    if (index < 0 || index >= getFactoryPresetCount())
        return {};
    return names[index];
}

void BoomBapSpectrumAudioProcessor::prepareToPlay (double sampleRate, int)
{
    impl->prepare (sampleRate);
    levelMatch.prepare (sampleRate);
}

bool BoomBapSpectrumAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BoomBapSpectrumAudioProcessor::captureReference()
{
    for (int i = 0; i < bandCount; ++i)
    {
        reference[i] = std::max (share[i], 1.0e-5f);
        impl->hold[i] = 0;
        red[i].store (0);
    }
}

float BoomBapSpectrumAudioProcessor::bandShare (int index) const noexcept
{
    return index >= 0 && index < bandCount ? share[index] : 0.f;
}

float BoomBapSpectrumAudioProcessor::bandDiffDb (int index) const noexcept
{
    return index >= 0 && index < bandCount ? diffDb[index] : 0.f;
}

bool BoomBapSpectrumAudioProcessor::copySpectrum (SpectrumFrame& dest) const noexcept
{
    if (impl == nullptr)
        return false;
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const auto before = impl->seq.load (std::memory_order_acquire);
        if ((before & 1u) != 0u)
            continue;
        dest = impl->frame;
        const auto after = impl->seq.load (std::memory_order_acquire);
        if (before == after && before != 0)
            return true;
    }
    return false;
}

double BoomBapSpectrumAudioProcessor::spectrumSampleRate() const noexcept
{
    return impl != nullptr ? impl->sr : 48000.0;
}

void BoomBapSpectrumAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2 || impl == nullptr)
        return;

    const int nSamples = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (2, nSamples);
    dry.copyFrom (0, 0, buffer, 0, 0, nSamples);
    dry.copyFrom (1, 0, buffer, 1, 0, nSamples);
    const int listen = (int) std::lround (apvts.getRawParameterValue ("sp.listen")->load());
    const float inGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sp.input")->load());
    const float mix = apvts.getRawParameterValue ("sp.mix")->load();
    const float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("sp.output")->load());
    const int n = buffer.getNumSamples();
    const bool solo = listen > 0 && listen <= bandCount;
    const bool pass = ! solo && inGain == 1.f && outGain == 1.f;
    double energy[bandCount] = {};

    for (int i = 0; i < n; ++i)
    {
        const float inL = buffer.getSample (0, i) * inGain;
        const float inR = buffer.getSample (1, i) * inGain;
        float monitored = 0.f;
        for (int b = 0; b < bandCount; ++b)
        {
            const float y = 0.5f * (impl->filter[b][0].process (inL) + impl->filter[b][1].process (inR));
            energy[b] += (double) y * (double) y;
            if (solo && b == listen - 1)
                monitored = y;
        }
        impl->push (inL, inR);
        if (pass)
            continue;
        float outL = inL;
        float outR = inR;
        if (solo)
        {
            outL = inL + mix * (monitored - inL);
            outR = inR + mix * (monitored - inR);
        }
        buffer.setSample (0, i, outL * outGain);
        buffer.setSample (1, i, outR * outGain);
    }

    double total = 0.0;
    for (double e : energy)
        total += e;
    const bool audible = total > 1.0e-8 * (double) std::max (1, n);
    for (int b = 0; b < bandCount; ++b)
    {
        share[b] = audible ? (float) (energy[b] / total) : 0.f;
        if (! audible)
        {
            impl->hold[b] = 0;
            diffDb[b] = 0.f;
            red[b].store (0);
            continue;
        }
        const float diff = 10.f * std::log10 ((share[b] + 1.0e-6f) / (reference[b] + 1.0e-6f));
        diffDb[b] = diff;
        if (diff > 2.f)
            impl->hold[b] += n;
        else if (diff < 1.f)
            impl->hold[b] = 0;
        red[b].store (impl->hold[b] >= (int) std::lround (impl->sr * 2.0) ? 1 : 0);
    }

    const bool match = apvts.getRawParameterValue ("sp.levelMatch")->load() > 0.5f;
    levelMatch.apply (buffer.getWritePointer (0), buffer.getWritePointer (1),
                      dry.getReadPointer (0), dry.getReadPointer (1),
                      nSamples, match, inGain * outGain);
}

void BoomBapSpectrumAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    for (int i = 0; i < bandCount; ++i)
        state.setProperty ("spRef" + juce::String (i), reference[i], nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapSpectrumAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        program = juce::jlimit (0, getFactoryPresetCount() - 1, (int) state.getProperty ("program", program));
        apvts.replaceState (state);
        for (int i = 0; i < bandCount; ++i)
            if (state.hasProperty ("spRef" + juce::String (i)))
                reference[i] = (float) state.getProperty ("spRef" + juce::String (i));
    }
}
