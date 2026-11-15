#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "dsp/FactoryPresets.h"

BoomBapLabAudioProcessor::BoomBapLabAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

void BoomBapLabAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    chain.prepare (sampleRate, juce::jmax (1, getTotalNumInputChannels()));
    levelMatch.prepare (sampleRate);
    prepared = true;
}

void BoomBapLabAudioProcessor::releaseResources() {}

void BoomBapLabAudioProcessor::reset()
{
    chain.reset();
}

bool BoomBapLabAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    if (input != juce::AudioChannelSet::mono() && input != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto sidechain = layouts.getChannelSet (true, 1);
        if (! sidechain.isDisabled()
            && sidechain != juce::AudioChannelSet::mono()
            && sidechain != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

void BoomBapLabAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (! prepared || buffer.getNumSamples() == 0)
        return;

    for (int channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    const auto* sidechainBus = getBus (true, 1);
    juce::AudioBuffer<float> sidechainStorage;
    const juce::AudioBuffer<float>* sidechain = nullptr;
    if (sidechainBus != nullptr && sidechainBus->isEnabled())
    {
        sidechainStorage = getBusBuffer (buffer, true, 1);
        sidechain = &sidechainStorage;
    }

    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    juce::AudioBuffer<float> dry (channels, total);
    for (int channel = 0; channel < channels; ++channel)
        dry.copyFrom (channel, 0, buffer, channel, 0, total);

    auto snapshot = captureSnapshot();
    snapshot.tempoBpm = 90.0f;
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto bpm = position->getBpm())
                if (*bpm >= 40.0 && *bpm <= 240.0)
                    snapshot.tempoBpm = (float) *bpm;
    const LabMeters meters { &gainReductionDb, &outputPeakLinear, &inputPeak, &sidechainActive };
    chain.process (buffer, sidechain, snapshot, meters);

    const bool match = ! snapshot.globalBypass && readFlag (ids::levelMatch);
    const float reference = juce::Decibels::decibelsToGain (snapshot.inputTrimDb)
                          * juce::Decibels::decibelsToGain (snapshot.outputDb);
    levelMatch.apply (buffer.getWritePointer (0),
                      channels > 1 ? buffer.getWritePointer (1) : nullptr,
                      dry.getReadPointer (0),
                      channels > 1 ? dry.getReadPointer (1) : nullptr,
                      total, match, reference);
}

juce::AudioProcessorEditor* BoomBapLabAudioProcessor::createEditor()
{
    return new BoomBapLabAudioProcessorEditor (*this);
}

int BoomBapLabAudioProcessor::getNumPrograms()
{
    return kFactoryPresetCount;
}

int BoomBapLabAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void BoomBapLabAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= kFactoryPresetCount)
        return;

    currentProgram = index;
    applyPresetValues (factoryPresets()[(size_t) index]);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
}

const juce::String BoomBapLabAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= kFactoryPresetCount)
        return {};
    return factoryPresets()[(size_t) index].name;
}

void BoomBapLabAudioProcessor::applyRole (InputRole role)
{
    applyPresetValues (rolePreset (role));
}

void BoomBapLabAudioProcessor::learnThreshold()
{
    const float peak = inputPeak.load();
    if (peak < 1.0e-5f)
        return;

    const float peakDb = juce::Decibels::gainToDecibels (peak);
    const float ratio = ratioFromIndex (readChoice (ids::glueRatio, 4));
    const float target = readRaw (ids::learnGrDb);
    const float threshold = ratio <= 1.01f
        ? peakDb - target
        : peakDb - target / (1.0f - 1.0f / ratio);

    if (auto* bypass = apvts.getParameter (ids::glueBypass))
        bypass->setValueNotifyingHost (0.0f);
    if (auto* parameter = apvts.getParameter (ids::glueThreshold))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (juce::jlimit (-48.0f, 0.0f, threshold)));
}

void BoomBapLabAudioProcessor::applyPresetValues (const FactoryPreset& preset)
{
    auto set = [this] (const char* parameterId, float raw)
    {
        if (auto* parameter = apvts.getParameter (parameterId))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
    };

    set (ids::inputTrim, preset.inputTrimDb);
    set (ids::repairBypass, preset.repairBypass ? 1.0f : 0.0f);
    set (ids::hpHz, preset.hpHz);
    set (ids::hpSlope, (float) preset.hpSlope);
    set (ids::lpEnabled, preset.lpEnabled ? 1.0f : 0.0f);
    set (ids::lpHz, preset.lpHz);
    set (ids::lpSlope, (float) preset.lpSlope);
    set (ids::shelfHz, preset.shelfHz);
    set (ids::shelfDb, preset.shelfDb);
    set (ids::bellHz, preset.bellHz);
    set (ids::bellDb, preset.bellDb);
    set (ids::bellQ, preset.bellQ);
    set (ids::dynHz, preset.dynHz);
    set (ids::dynQ, preset.dynQ);
    set (ids::dynMaxCutDb, preset.dynMaxCutDb);
    set (ids::attackDb, preset.attackDb);
    set (ids::bodyDb, preset.bodyDb);
    set (ids::expanderRangeDb, preset.expanderRangeDb);
    set (ids::expanderThresholdDb, preset.expanderThresholdDb);
    set (ids::expanderHoldMs, preset.expanderHoldMs);
    set (ids::expanderReleaseMs, preset.expanderReleaseMs);
    set (ids::samplerProfile, (float) preset.samplerProfile);
    set (ids::replayLpHz, preset.replayLpHz);
    set (ids::glueBypass, preset.glueBypass ? 1.0f : 0.0f);
    set (ids::glueThreshold, preset.glueThresholdDb);
    set (ids::glueRatio, (float) preset.glueRatio);
    set (ids::glueAttackMs, preset.glueAttackMs);
    set (ids::glueReleaseMs, preset.glueReleaseMs);
    set (ids::glueKneeDb, preset.glueKneeDb);
    set (ids::glueBlend, preset.glueBlend);
    set (ids::learnGrDb, preset.learnGrDb);
    set (ids::crushBypass, preset.crushBypass ? 1.0f : 0.0f);
    set (ids::crushRatio, (float) preset.crushRatio);
    set (ids::crushAttackMs, preset.crushAttackMs);
    set (ids::crushReleaseMs, preset.crushReleaseMs);
    set (ids::crushReturnDb, preset.crushReturnDb);
    set (ids::driveDb, preset.driveDb);
    set (ids::clipDriveDb, preset.clipDriveDb);
    set (ids::lowRoute, (float) preset.lowRoute);
    set (ids::bassLpHz, preset.bassLpHz);
    set (ids::bassResonance, preset.bassResonance);
    set (ids::bassDriveDb, preset.bassDriveDb);
    set (ids::bassLevelDb, preset.bassLevelDb);
    set (ids::topHpHz, preset.topHpHz);
    set (ids::harmonicReturnDb, preset.harmonicReturnDb);
    set (ids::monoHz, preset.monoHz);
    set (ids::monoAmount, preset.monoAmount);
    set (ids::duckDepthDb, preset.duckDepthDb);
    set (ids::duckAttackMs, preset.duckAttackMs);
    set (ids::duckReleaseMs, preset.duckReleaseMs);
    set (ids::virtualRateHz, preset.virtualRateHz);
    set (ids::vinylBedDb, preset.vinylBedDb);
    set (ids::tickRate, preset.tickRate);
    set (ids::hissDb, preset.hissDb);
    set (ids::wowCents, preset.wowCents);
    set (ids::wowHz, preset.wowHz);
    set (ids::flutterCents, preset.flutterCents);
    set (ids::flutterHz, preset.flutterHz);
    set (ids::dropoutRate, preset.dropoutRate);
    set (ids::dropoutDepthDb, preset.dropoutDepthDb);
    set (ids::chorusCents, preset.chorusCents);
    set (ids::tremoloDepth, preset.tremoloDepth);
    set (ids::tremoloHz, preset.tremoloHz);
    set (ids::echoMode, (float) preset.echoMode);
    set (ids::echoTimeMs, preset.echoTimeMs);
    set (ids::echoFeedback, preset.echoFeedback);
    set (ids::echoReturnDb, preset.echoReturnDb);
    set (ids::echoHpHz, preset.echoHpHz);
    set (ids::echoLpHz, preset.echoLpHz);
    set (ids::echoDriveDb, preset.echoDriveDb);
    set (ids::spaceType, (float) preset.spaceType);
    set (ids::spaceDecaySec, preset.spaceDecaySec);
    set (ids::spacePredelayMs, preset.spacePredelayMs);
    set (ids::spaceReturnDb, preset.spaceReturnDb);
    set (ids::spaceHpHz, preset.spaceHpHz);
    set (ids::spaceLpHz, preset.spaceLpHz);
    set (ids::spaceGateMs, preset.spaceGateMs);
    set (ids::width, preset.width);
    set (ids::amount, 100.0f);
    set (ids::outputDb, preset.outputDb);
    set (ids::globalBypass, 0.0f);
}

void BoomBapLabAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state = apvts.copyState();
    state.setProperty ("stateVersion", ids::stateVersion, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("uiZoom", uiZoomPercent, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapLabAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto restored = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (restored);
            currentProgram = juce::jlimit (0, kFactoryPresetCount - 1, (int) restored.getProperty ("program", 0));
            uiZoomPercent = juce::jlimit (50, 100, (int) restored.getProperty ("uiZoom", 75));
        }
    }
}

ParameterSnapshot BoomBapLabAudioProcessor::captureSnapshot() const
{
    ParameterSnapshot snapshot;
    snapshot.inputTrimDb = readRaw (ids::inputTrim);
    snapshot.repairBypass = readFlag (ids::repairBypass);
    snapshot.hpHz = readRaw (ids::hpHz);
    snapshot.hpSlope = readChoice (ids::hpSlope, 1);
    snapshot.lpEnabled = readFlag (ids::lpEnabled);
    snapshot.lpHz = readRaw (ids::lpHz);
    snapshot.lpSlope = readChoice (ids::lpSlope, 1);
    snapshot.shelfHz = readRaw (ids::shelfHz);
    snapshot.shelfDb = readRaw (ids::shelfDb);
    snapshot.bellHz = readRaw (ids::bellHz);
    snapshot.bellDb = readRaw (ids::bellDb);
    snapshot.bellQ = readRaw (ids::bellQ);
    snapshot.dynHz = readRaw (ids::dynHz);
    snapshot.dynQ = readRaw (ids::dynQ);
    snapshot.dynMaxCutDb = readRaw (ids::dynMaxCutDb);
    snapshot.attackDb = readRaw (ids::attackDb);
    snapshot.bodyDb = readRaw (ids::bodyDb);
    snapshot.expanderRangeDb = readRaw (ids::expanderRangeDb);
    snapshot.expanderThresholdDb = readRaw (ids::expanderThresholdDb);
    snapshot.expanderHoldMs = readRaw (ids::expanderHoldMs);
    snapshot.expanderReleaseMs = readRaw (ids::expanderReleaseMs);
    snapshot.samplerProfile = readChoice (ids::samplerProfile, 5);
    snapshot.replayLpHz = readRaw (ids::replayLpHz);
    snapshot.glueBypass = readFlag (ids::glueBypass);
    snapshot.glueThresholdDb = readRaw (ids::glueThreshold);
    snapshot.glueRatio = ratioFromIndex (readChoice (ids::glueRatio, 4));
    snapshot.glueAttackMs = readRaw (ids::glueAttackMs);
    snapshot.glueReleaseMs = readRaw (ids::glueReleaseMs);
    snapshot.glueKneeDb = readRaw (ids::glueKneeDb);
    snapshot.glueBlend = readRaw (ids::glueBlend) / 100.0f;
    snapshot.crushBypass = readFlag (ids::crushBypass);
    snapshot.crushRatio = ratioFromIndex (readChoice (ids::crushRatio, 4));
    snapshot.crushAttackMs = readRaw (ids::crushAttackMs);
    snapshot.crushReleaseMs = readRaw (ids::crushReleaseMs);
    snapshot.crushReturnDb = readRaw (ids::crushReturnDb);
    snapshot.crushHpHz = readRaw (ids::crushHpHz);
    snapshot.driveDb = readRaw (ids::driveDb);
    snapshot.clipDriveDb = readRaw (ids::clipDriveDb);
    snapshot.lowRoute = readChoice (ids::lowRoute, 3);
    snapshot.bassLpHz = readRaw (ids::bassLpHz);
    snapshot.bassResonance = readRaw (ids::bassResonance);
    snapshot.bassDriveDb = readRaw (ids::bassDriveDb);
    snapshot.bassLevelDb = readRaw (ids::bassLevelDb);
    snapshot.topHpHz = readRaw (ids::topHpHz);
    snapshot.harmonicReturnDb = readRaw (ids::harmonicReturnDb);
    snapshot.monoHz = readRaw (ids::monoHz);
    snapshot.monoAmount = readRaw (ids::monoAmount) / 100.0f;
    snapshot.duckDepthDb = readRaw (ids::duckDepthDb);
    snapshot.duckAttackMs = readRaw (ids::duckAttackMs);
    snapshot.duckReleaseMs = readRaw (ids::duckReleaseMs);
    snapshot.amount = readRaw (ids::amount) / 100.0f;
    snapshot.outputDb = readRaw (ids::outputDb);
    snapshot.globalBypass = readFlag (ids::globalBypass);
    snapshot.virtualRateHz = readRaw (ids::virtualRateHz);
    snapshot.vinylBedDb = readRaw (ids::vinylBedDb);
    snapshot.tickRate = readRaw (ids::tickRate);
    snapshot.hissDb = readRaw (ids::hissDb);
    snapshot.wowCents = readRaw (ids::wowCents);
    snapshot.wowHz = readRaw (ids::wowHz);
    snapshot.flutterCents = readRaw (ids::flutterCents);
    snapshot.flutterHz = readRaw (ids::flutterHz);
    snapshot.dropoutRate = readRaw (ids::dropoutRate);
    snapshot.dropoutDepthDb = readRaw (ids::dropoutDepthDb);
    snapshot.chorusCents = readRaw (ids::chorusCents);
    snapshot.tremoloDepth = readRaw (ids::tremoloDepth) / 100.0f;
    snapshot.tremoloHz = readRaw (ids::tremoloHz);
    snapshot.echoMode = readChoice (ids::echoMode, 6);
    snapshot.echoTimeMs = readRaw (ids::echoTimeMs);
    snapshot.echoFeedback = readRaw (ids::echoFeedback) / 100.0f;
    snapshot.echoReturnDb = readRaw (ids::echoReturnDb);
    snapshot.echoHpHz = readRaw (ids::echoHpHz);
    snapshot.echoLpHz = readRaw (ids::echoLpHz);
    snapshot.echoDriveDb = readRaw (ids::echoDriveDb);
    snapshot.spaceType = readChoice (ids::spaceType, 4);
    snapshot.spaceDecaySec = readRaw (ids::spaceDecaySec);
    snapshot.spacePredelayMs = readRaw (ids::spacePredelayMs);
    snapshot.spaceReturnDb = readRaw (ids::spaceReturnDb);
    snapshot.spaceHpHz = readRaw (ids::spaceHpHz);
    snapshot.spaceLpHz = readRaw (ids::spaceLpHz);
    snapshot.spaceGateMs = readRaw (ids::spaceGateMs);
    snapshot.width = readRaw (ids::width) / 100.0f;
    return snapshot;
}

float BoomBapLabAudioProcessor::readRaw (const char* parameterId) const
{
    if (auto* value = apvts.getRawParameterValue (parameterId))
        return value->load();
    return 0.0f;
}

int BoomBapLabAudioProcessor::readChoice (const char* parameterId, int maxIndex) const
{
    return juce::jlimit (0, maxIndex, (int) std::lround (readRaw (parameterId)));
}

bool BoomBapLabAudioProcessor::readFlag (const char* parameterId) const
{
    return readRaw (parameterId) >= 0.5f;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapLabAudioProcessor();
}
