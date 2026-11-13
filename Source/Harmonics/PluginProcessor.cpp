#include "PluginProcessor.h"

#include "Engine/Stages.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "DSP/Utilities/OversamplingStage.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
float loadOf (std::atomic<float>* pointer, float fallback) noexcept
{
    return pointer != nullptr ? pointer->load() : fallback;
}

float energyOf (const juce::AudioBuffer<float>& buffer) noexcept
{
    double energy = 0.0;
    const int n = buffer.getNumSamples();
    for (int channel = 0; channel < 2; ++channel)
    {
        const float* samples = buffer.getReadPointer (channel);
        for (int i = 0; i < n; ++i)
            energy += (double) samples[i] * (double) samples[i];
    }
    return (float) energy;
}

float peakOf (const juce::AudioBuffer<float>& buffer) noexcept
{
    float peak = 0.f;
    for (int channel = 0; channel < 2; ++channel)
    {
        const float* samples = buffer.getReadPointer (channel);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = std::max (peak, std::abs (samples[i]));
    }
    return peak;
}

void sanitise (juce::AudioBuffer<float>& buffer) noexcept
{
    for (int channel = 0; channel < 2; ++channel)
    {
        float* samples = buffer.getWritePointer (channel);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float x = samples[i];
            if (! std::isfinite (x))
                samples[i] = 0.f;
            else if (std::abs (x) > 8.f)
                samples[i] = std::copysign (8.f, x);
        }
    }
}

struct StereoDelay
{
    std::vector<float> left, right;
    int size = 8;
    int write = 0;
    int delay = 0;

    void prepare (int capacity)
    {
        size = std::max (8, capacity);
        left.assign ((size_t) size, 0.f);
        right.assign ((size_t) size, 0.f);
        write = 0;
        delay = 0;
    }

    void clear() noexcept
    {
        std::fill (left.begin(), left.end(), 0.f);
        std::fill (right.begin(), right.end(), 0.f);
        write = 0;
    }

    void setDelay (int samples) noexcept
    {
        delay = std::clamp (samples, 0, size - 1);
    }

    void process (juce::AudioBuffer<float>& buffer) noexcept
    {
        if (delay <= 0)
            return;
        const int count = buffer.getNumSamples();
        float* l = buffer.getWritePointer (0);
        float* r = buffer.getWritePointer (1);
        for (int i = 0; i < count; ++i)
        {
            left[(size_t) write] = l[i];
            right[(size_t) write] = r[i];
            int read = write - delay;
            if (read < 0)
                read += size;
            l[i] = left[(size_t) read];
            r[i] = right[(size_t) read];
            if (++write >= size)
                write = 0;
        }
    }
};

void applyTrackedGain (juce::AudioBuffer<float>& buffer, float& current, float target, double sampleRate) noexcept
{
    if (current == target)
    {
        if (current != 1.f)
            buffer.applyGain (current);
        return;
    }

    const float coef = 1.f - std::exp (-1.f / (0.003f * (float) std::max (1000.0, sampleRate)));
    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        current += (target - current) * coef;
        if (std::abs (current - target) < 1.0e-7f)
            current = target;
        l[i] *= current;
        r[i] *= current;
    }
}
}

struct BoomBapHarmonicsAudioProcessor::Impl
{
    double sr = 48000.0;
    int maxBlock = 16384;
    int factor = -1;
    int latency = 0;
    float inSm = 1.f;
    float outSm = 1.f;
    float inRms = 0.f;
    float outRms = 0.f;
    bbm::OversamplingStage oversampling;
    StereoDelay delay;
    bbh::SlotState slots[bbh::slotCount];

    void prepare (double sampleRate, int block)
    {
        sr = sampleRate;
        maxBlock = std::max (block, 16384);
        oversampling.prepare (maxBlock);
        delay.prepare (32768);
        factor = -1;
        latency = 0;
        inRms = outRms = 0.f;
        resetSlots();
    }

    void resetSlots() noexcept
    {
        for (auto& slot : slots)
            slot.reset();
    }

    void processWet (juce::AudioBuffer<float>& buffer, const bbh::SlotRead* settings, const int* order, int oversampleFactor)
    {
        const int count = buffer.getNumSamples();
        int offset = 0;
        while (offset < count)
        {
            const int todo = std::min (maxBlock, count - offset);
            float* pointers[2] = { buffer.getWritePointer (0) + offset, buffer.getWritePointer (1) + offset };
            juce::AudioBuffer<float> slice (pointers, 2, todo);
            const float rate = (float) (sr * (double) std::max (1, oversampleFactor));
            oversampling.process (slice, oversampleFactor, [&] (juce::dsp::AudioBlock<float> block)
            {
                for (int row = 0; row < bbh::slotCount; ++row)
                {
                    const int index = order[row];
                    if (settings[index].audible())
                        bbh::updateSlotFilters (slots[index], settings[index], rate);
                }

                const int n = (int) block.getNumSamples();
                float* left = block.getChannelPointer (0);
                float* right = block.getChannelPointer (1);
                for (int i = 0; i < n; ++i)
                {
                    float l = left[i];
                    float r = right[i];
                    for (int row = 0; row < bbh::slotCount; ++row)
                    {
                        const int index = order[row];
                        if (settings[index].audible())
                            bbh::processSlot (l, r, settings[index], slots[index], rate);
                    }
                    left[i] = l;
                    right[i] = r;
                }
            });
            offset += todo;
        }
    }
};

BoomBapHarmonicsAudioProcessor::BoomBapHarmonicsAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "HM", createHarmonicsParameterLayout()),
      impl (std::make_unique<Impl>())
{
    bindAll();
    int identity[bbh::slotCount];
    for (int i = 0; i < bbh::slotCount; ++i)
        identity[i] = i;
    packedOrder.store (packOrder (identity));
}

BoomBapHarmonicsAudioProcessor::~BoomBapHarmonicsAudioProcessor() = default;

void BoomBapHarmonicsAudioProcessor::bindAll()
{
    inP = apvts.getRawParameterValue (bbh::inGain);
    outP = apvts.getRawParameterValue (bbh::outGain);
    qualityP = apvts.getRawParameterValue (bbh::quality);
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        bound[i].type = apvts.getRawParameterValue (bbh::typeId[i]);
        bound[i].variant = apvts.getRawParameterValue (bbh::variantId[i]);
        bound[i].drive = apvts.getRawParameterValue (bbh::driveId[i]);
        bound[i].mix = apvts.getRawParameterValue (bbh::mixId[i]);
        bound[i].trim = apvts.getRawParameterValue (bbh::trimId[i]);
        bound[i].bypass = apvts.getRawParameterValue (bbh::bypassId[i]);
        bound[i].context = apvts.getRawParameterValue (bbh::contextId[i]);
        bound[i].bass = apvts.getRawParameterValue (bbh::bassId[i]);
        bound[i].hz = apvts.getRawParameterValue (bbh::hzId[i]);
        bound[i].top = apvts.getRawParameterValue (bbh::topId[i]);
        bound[i].focus = apvts.getRawParameterValue (bbh::focusId[i]);
        bound[i].stereo = apvts.getRawParameterValue (bbh::stereoId[i]);
    }
}

bbh::SlotRead BoomBapHarmonicsAudioProcessor::readSlot (int index) const
{
    const Bound& slot = bound[index];
    bbh::SlotRead settings;
    settings.type = (int) std::lround (loadOf (slot.type, 0.f));
    settings.variant = (int) std::lround (loadOf (slot.variant, 0.f));
    settings.bass = (int) std::lround (loadOf (slot.bass, 0.f));
    settings.focus = (int) std::lround (loadOf (slot.focus, 0.f));
    settings.stereo = (int) std::lround (loadOf (slot.stereo, 0.f));
    settings.driveDb = loadOf (slot.drive, 0.5f);
    settings.mix = loadOf (slot.mix, 100.f);
    settings.trimDb = loadOf (slot.trim, 0.f);
    settings.context = loadOf (slot.context, 0.5f);
    settings.hz = loadOf (slot.hz, 80.f);
    settings.top = loadOf (slot.top, 0.f);
    settings.bypass = loadOf (slot.bypass, 0.f) > 0.5f;
    return settings;
}

uint32_t BoomBapHarmonicsAudioProcessor::packOrder (const int* positions) const noexcept
{
    uint32_t packed = 0;
    for (int i = 0; i < bbh::slotCount; ++i)
        packed |= (uint32_t) (positions[i] & 7) << (i * 3);
    return packed;
}

void BoomBapHarmonicsAudioProcessor::copyOrder (int* positions) const
{
    const uint32_t packed = packedOrder.load();
    bool used[bbh::slotCount] = {};
    int temp[bbh::slotCount];
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        const int value = (int) ((packed >> (i * 3)) & 7u);
        if (value >= 0 && value < bbh::slotCount && ! used[value])
        {
            temp[i] = value;
            used[value] = true;
        }
        else
            temp[i] = -1;
    }
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        if (temp[i] >= 0)
            continue;
        for (int value = 0; value < bbh::slotCount; ++value)
        {
            if (used[value])
                continue;
            temp[i] = value;
            used[value] = true;
            break;
        }
        if (temp[i] < 0)
            temp[i] = i;
    }
    for (int i = 0; i < bbh::slotCount; ++i)
        positions[i] = temp[i];
}

void BoomBapHarmonicsAudioProcessor::moveSlot (int position, int delta)
{
    int positions[bbh::slotCount];
    copyOrder (positions);
    const int other = position + delta;
    if (position < 0 || position >= bbh::slotCount || other < 0 || other >= bbh::slotCount)
        return;
    std::swap (positions[position], positions[other]);
    packedOrder.store (packOrder (positions));
}

void BoomBapHarmonicsAudioProcessor::applyOrderProperty (const juce::String& text)
{
    int positions[bbh::slotCount];
    bool used[bbh::slotCount] = {};
    int count = 0;
    const auto parts = juce::StringArray::fromTokens (text, ",", "");
    for (const auto& part : parts)
    {
        if (count >= bbh::slotCount)
            break;
        const int value = part.getIntValue();
        if (value < 0 || value >= bbh::slotCount || used[value])
            continue;
        positions[count++] = value;
        used[value] = true;
    }
    for (int value = 0; value < bbh::slotCount && count < bbh::slotCount; ++value)
    {
        if (used[value])
            continue;
        positions[count++] = value;
        used[value] = true;
    }
    packedOrder.store (packOrder (positions));
}

void BoomBapHarmonicsAudioProcessor::writeProperties (juce::ValueTree& state) const
{
    int positions[bbh::slotCount];
    copyOrder (positions);
    juce::String order;
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        if (i > 0)
            order << ",";
        order << positions[i];
    }
    state.setProperty ("hmSchema", 1, nullptr);
    state.setProperty ("hmOrder", order, nullptr);
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        const int type = (int) std::lround (loadOf (bound[i].type, 0.f));
        state.setProperty ("hmType" + juce::String (i), bbh::typeName (type), nullptr);
    }
}

void BoomBapHarmonicsAudioProcessor::updateQuality()
{
    const int choice = (int) std::lround (loadOf (qualityP, 0.f));
    const int factor = choice <= 0 ? 1 : choice == 1 ? 2 : choice == 2 ? 4 : 8;
    const int latency = impl->oversampling.latencyFor (factor);
    if (factor == impl->factor && latency == impl->latency)
        return;
    impl->factor = factor;
    impl->latency = latency;
    impl->oversampling.reset();
    impl->delay.clear();
    impl->delay.setDelay (latency);
    impl->resetSlots();
    setLatencySamples (latency);
}

void BoomBapHarmonicsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    impl->prepare (sampleRate, samplesPerBlock);
    impl->inSm = bbh::dbToGain (loadOf (inP, 0.f));
    impl->outSm = bbh::dbToGain (loadOf (outP, 0.f)) * bbh::dbToGain (compareTrim.load());
    updateQuality();
}

void BoomBapHarmonicsAudioProcessor::releaseResources() {}

bool BoomBapHarmonicsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

int BoomBapHarmonicsAudioProcessor::getNumPrograms()
{
    return (int) bbh::harmonicsPresets().size();
}

void BoomBapHarmonicsAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String BoomBapHarmonicsAudioProcessor::getProgramName (int index)
{
    const auto& presets = bbh::harmonicsPresets();
    if (index < 0 || index >= (int) presets.size())
        return {};
    return presets[(size_t) index].name;
}

void BoomBapHarmonicsAudioProcessor::applyPreset (int index)
{
    const auto& presets = bbh::harmonicsPresets();
    if (index < 0 || index >= (int) presets.size())
        return;
    program = index;
    for (auto* parameter : getParameters())
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
    for (const auto& set : presets[(size_t) index].values)
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (set.id)))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (set.value));

    int identity[bbh::slotCount];
    for (int i = 0; i < bbh::slotCount; ++i)
        identity[i] = i;
    packedOrder.store (packOrder (identity));
    compareTrim.store (0.f);
    loadWarning.store (0);
    if (impl != nullptr)
        impl->resetSlots();
}

void BoomBapHarmonicsAudioProcessor::toggleAB()
{
    auto state = apvts.copyState();
    writeProperties (state);
    scenes[scene] = state;
    scene ^= 1;
    if (scenes[scene].isValid())
    {
        apvts.replaceState (scenes[scene]);
        applyOrderProperty (scenes[scene].getProperty ("hmOrder").toString());
    }
    else
        scenes[scene] = state;
    compareTrim.store (0.f);
    if (impl != nullptr)
        impl->resetSlots();
}

void BoomBapHarmonicsAudioProcessor::captureCompare()
{
    const float inRms = meters.inRms.load();
    const float outRms = meters.outRms.load();
    if (inRms < 1.0e-5f || outRms < 1.0e-5f)
        return;
    const float correction = 20.f * std::log10 (inRms / outRms);
    compareTrim.store (std::clamp (compareTrim.load() + correction, -18.f, 18.f));
}

void BoomBapHarmonicsAudioProcessor::commitCompare()
{
    const float extra = compareTrim.load();
    compareTrim.store (0.f);
    if (std::abs (extra) < 0.05f)
        return;
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (bbh::outGain)))
    {
        const float current = loadOf (outP, 0.f);
        const float next = std::clamp (current + extra, -24.f, 24.f);
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (next));
    }
}

float BoomBapHarmonicsAudioProcessor::raw (const char* id) const
{
    if (auto* pointer = apvts.getRawParameterValue (id))
        return pointer->load();
    return 0.f;
}

void BoomBapHarmonicsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeProperties (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapHarmonicsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.isValid())
        return;

    apvts.replaceState (state);
    applyOrderProperty (state.getProperty ("hmOrder").toString());

    int warning = 0;
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        const auto name = state.getProperty ("hmType" + juce::String (i)).toString();
        if (name.isEmpty() || bbh::knownTypeName (name.toRawUTF8()))
            continue;
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (bbh::typeId[i])))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (0.f));
        warning = 1;
    }
    loadWarning.store (warning);
    compareTrim.store (0.f);
    if (impl != nullptr)
        impl->resetSlots();
}

void BoomBapHarmonicsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midi);
    if (buffer.getNumChannels() < 2 || buffer.getNumSamples() <= 0 || impl == nullptr)
        return;

    bbh::SlotRead settings[bbh::slotCount];
    int order[bbh::slotCount];
    copyOrder (order);
    bool wet = false;
    for (int i = 0; i < bbh::slotCount; ++i)
    {
        settings[i] = readSlot (i);
        if (settings[i].audible())
            wet = true;
    }

    updateQuality();
    for (auto& slot : impl->slots)
        slot.inPeak = slot.outPeak = 0.f;

    const float inTarget = bbh::dbToGain (loadOf (inP, 0.f));
    applyTrackedGain (buffer, impl->inSm, inTarget, impl->sr);
    const float inEnergy = energyOf (buffer);
    const float inPeak = peakOf (buffer);

    if (! wet)
        impl->delay.process (buffer);
    else
        impl->processWet (buffer, settings, order, impl->factor);

    const float outTarget = bbh::dbToGain (loadOf (outP, 0.f)) * bbh::dbToGain (compareTrim.load());
    applyTrackedGain (buffer, impl->outSm, outTarget, impl->sr);
    sanitise (buffer);

    const int n = buffer.getNumSamples();
    const float blockIn = std::sqrt (inEnergy / (float) std::max (1, n * 2));
    const float blockOut = std::sqrt (energyOf (buffer) / (float) std::max (1, n * 2));
    impl->inRms += (blockIn - impl->inRms) * 0.45f;
    impl->outRms += (blockOut - impl->outRms) * 0.45f;
    meters.inRms.store (impl->inRms);
    meters.outRms.store (impl->outRms);
    meters.inPeak.store (std::max (inPeak, meters.inPeak.load() * 0.82f));
    meters.outPeak.store (std::max (peakOf (buffer), meters.outPeak.load() * 0.82f));

    for (int i = 0; i < bbh::slotCount; ++i)
    {
        const float slotIn = settings[i].audible() ? impl->slots[i].inPeak : 0.f;
        const float slotOut = settings[i].audible() ? impl->slots[i].outPeak : 0.f;
        meters.slotIn[i].store (std::max (slotIn, meters.slotIn[i].load() * 0.82f));
        meters.slotOut[i].store (std::max (slotOut, meters.slotOut[i].load() * 0.82f));
        meters.slotEven[i].store (impl->slots[i].evenGuide());
    }
}
