#include "PluginProcessor.h"
#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"

#include <cmath>

namespace
{
float dbToGain (float db) noexcept
{
    return std::pow (10.f, db / 20.f);
}

const char* modePrefix (int mode) noexcept
{
    if (mode == 1)
        return "sample.";
    if (mode == 2)
        return "bass.";
    return "drum.";
}
}

BoomBapMixAudioProcessor::BoomBapMixAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMS", createParameterLayout())
{
    auto bind = [this] (const char* id)
    {
        bound[id] = apvts.getRawParameterValue (id);
        jassert (bound[id] != nullptr);
    };

    using namespace bbm::ids;
    const char* ids[] = {
        mode, inputDb, outputDb, mix, bypass, oversampling, levelMatch,
        drumPunch, drumWeight, drumSnap, drumDust, drumWarmth, drumGlue, drumCrush, drumTight,
        drumHpfHz, drumKickHz, drumKickDb, drumBodyHz, drumBodyDb, drumPresenceHz, drumPresenceDb, drumAirHz, drumAirDb,
        drumXLow, drumXHigh, drumLowAttack, drumLowBody, drumLowDecay, drumMidAttack, drumMidBody, drumMidDecay,
        drumHighAttack, drumHighSustain, drumSamplerMode, drumSamplerRate, drumSamplerBits, drumSamplerMix,
        drumColourMode, drumColourDrive, drumColourMix, drumGlueOn, drumGlueThreshold, drumGlueRatio, drumGlueAttack,
        drumGlueRelease, drumGlueKnee, drumGlueHpf, drumGlueMakeup, drumGlueMix, drumCrushDrive, drumCrushMix, drumCrushTone,
        drumSmashThreshold, drumSmashRatio, drumSmileLow, drumSmileAir, drumBoxHz, drumBoxQ, drumBoxDb,
        drumMagRouting, drumMagOn, drumMagThreshold, drumMagRatio, drumMagTiming, drumMagMakeup, drumMagFlux,
        drumMagIntensity, drumMagTransformer, drumMagOutput, drumMagMix,
        sampleDust, sampleWarmth, sampleFilter, sampleBody, sampleWobble, sampleSpace, sampleWidth, samplePocket,
        sampleBassRole, sampleHpf, sampleLpf, sampleLpfQ, sampleDrift, sampleTilt, samplePresence, sampleBodyDb,
        sampleSnareHz, sampleSnareDb, sampleKickDepth, sampleBassLane, sampleBassLaneHz,
        sampleSamplerMode, sampleSamplerRate, sampleSamplerBits, sampleSamplerMix, sampleColourMode, sampleColourDrive, sampleColourMix,
        sampleModMode, sampleModRate, sampleModDepth, sampleModMix, sampleVinyl, sampleWow, sampleFlutter,
        sampleDynOn, sampleDynThreshold, sampleDynRatio, sampleDynAttack, sampleDynRelease, sampleDynMix,
        sampleMagOn, sampleMagThreshold, sampleMagRatio, sampleMagTiming, sampleMagMakeup, sampleMagFlux,
        sampleMagIntensity, sampleMagTransformer, sampleMagOutput, sampleMagMix,
        sampleStereoWidth, sampleMonoHz, sampleRevMode, sampleRevSend, sampleRevDecay, sampleRevPredelay, sampleRevDamp,
        sampleRevHpf, sampleRevLpf, sampleRevWidth, sampleRevReturn, sampleDelMode, sampleDelSync, sampleDelDivision,
        sampleDelTime, sampleDelFeedback, sampleDelHpf, sampleDelLpf, sampleDelSend, sampleDelReturn, sampleDelPitch,
        sampleRouting, sampleSteps, sampleGateDepth, sampleGateMix, samplePreSend,
        bassWeight, bassWarmth, bassThump, bassTight, bassGrit, bassBody, bassPluck, bassFilter, bassKick, bassBlend,
        bassSource, bassCutoff, bassReso, bassHarm, bassOctave, bassPluckAmt, bassDecayAmt, bassDynOn, bassDynThreshold,
        bassDynRatio, bassDynAttack, bassDynRelease, bassSamplerMode, bassSamplerRate, bassSamplerBits, bassSamplerMix,
        bassColourMode, bassColourDrive, bassColourMix, bassMonoHz, bassKickDepth, bassKickSens,
        bassKickAttack, bassKickRelease, bassKickNoteHz, bassKickNoteDb, bassOut
    };

    for (const char* id : ids)
        bind (id);
}

float BoomBapMixAudioProcessor::value (const char* id, float fallback) const noexcept
{
    const auto it = bound.find (id);
    return it == bound.end() || it->second == nullptr ? fallback : it->second->load();
}

float BoomBapMixAudioProcessor::raw (std::atomic<float>* p, float fallback) const noexcept
{
    return p != nullptr ? p->load() : fallback;
}

int BoomBapMixAudioProcessor::asInt (std::atomic<float>* p, int fallback) const noexcept
{
    return p != nullptr ? (int) std::lround (p->load()) : fallback;
}

bool BoomBapMixAudioProcessor::asBool (std::atomic<float>* p) const noexcept
{
    return p != nullptr && p->load() > 0.5f;
}

bool BoomBapMixAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    const auto side = layouts.getChannelSet (true, 1);
    return side.isDisabled() || side == juce::AudioChannelSet::mono() || side == juce::AudioChannelSet::stereo();
}

void BoomBapMixAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    maxBlock = std::max (samplesPerBlock, 4096);
    drum.prepare (sampleRate, maxBlock);
    sample.prepare (sampleRate, maxBlock);
    bass.prepare (sampleRate, maxBlock);
    const int cap = drum.maxLatency() + 8;
    dryDelay.prepare (cap);
    fadeA.setSize (2, maxBlock, false, false, true);
    fadeB.setSize (2, maxBlock, false, false, true);
    bypassGain.reset (sampleRate, 0.015);
    mixGain.reset (sampleRate, 0.015);
    outGain.reset (sampleRate, 0.015);
    matchGain.reset (sampleRate, 0.15);
    bypassGain.setCurrentAndTargetValue (value (bbm::ids::bypass) > 0.5f ? 1.f : 0.f);
    mixGain.setCurrentAndTargetValue (value (bbm::ids::mix, 1.f));
    outGain.setCurrentAndTargetValue (dbToGain (value (bbm::ids::outputDb)));
    matchGain.setCurrentAndTargetValue (1.f);
    reportedLatency = -1;
    reset();
    fadeTo = std::clamp ((int) std::lround (value (bbm::ids::mode)), 0, 2);
    fadeLeft = 0;
}

void BoomBapMixAudioProcessor::releaseResources() {}

void BoomBapMixAudioProcessor::reset()
{
    drum.reset();
    sample.reset();
    bass.reset();
    dryDelay.clear();
    fadeLeft = 0;
}

bbm::DrumSettings BoomBapMixAudioProcessor::makeDrum (int os) const
{
    using namespace bbm::ids;
    bbm::DrumSettings s;
    s.inputDb = value (inputDb);
    s.punch = value (drumPunch);
    s.weight = value (drumWeight);
    s.snap = value (drumSnap);
    s.dust = value (drumDust);
    s.warmth = value (drumWarmth);
    s.glue = value (drumGlue);
    s.crush = value (drumCrush);
    s.tight = value (drumTight);
    s.hpfHz = value (drumHpfHz, 20.f);
    s.kickHz = value (drumKickHz, 60.f);
    s.kickDb = value (drumKickDb);
    s.bodyHz = value (drumBodyHz, 250.f);
    s.bodyDb = value (drumBodyDb);
    s.presenceHz = value (drumPresenceHz, 3500.f);
    s.presenceDb = value (drumPresenceDb);
    s.airHz = value (drumAirHz, 12000.f);
    s.airDb = value (drumAirDb);
    s.boxHz = value (drumBoxHz, 320.f);
    s.boxQ = value (drumBoxQ, 1.f);
    s.boxDb = value (drumBoxDb);
    s.xLow = value (drumXLow, 140.f);
    s.xHigh = value (drumXHigh, 2500.f);
    s.lowAttack = value (drumLowAttack);
    s.lowBody = value (drumLowBody);
    s.lowDecay = value (drumLowDecay);
    s.midAttack = value (drumMidAttack);
    s.midBody = value (drumMidBody);
    s.midDecay = value (drumMidDecay);
    s.highAttack = value (drumHighAttack);
    s.highSustain = value (drumHighSustain);
    s.samplerMode = (int) std::lround (value (drumSamplerMode));
    s.samplerRate = value (drumSamplerRate, 48000.f);
    s.samplerBits = value (drumSamplerBits, 16.f);
    s.samplerMix = value (drumSamplerMix);
    s.colourMode = (int) std::lround (value (drumColourMode));
    s.colourDrive = value (drumColourDrive);
    s.colourMix = value (drumColourMix, 1.f);
    s.glueEnabled = value (drumGlueOn) > 0.5f;
    s.glueThreshold = value (drumGlueThreshold, -18.f);
    s.glueRatio = value (drumGlueRatio, 2.f);
    s.glueAttackMs = value (drumGlueAttack, 20.f);
    s.glueReleaseMs = value (drumGlueRelease, 120.f);
    s.glueKnee = value (drumGlueKnee, 6.f);
    s.glueHpf = value (drumGlueHpf, 90.f);
    s.glueMakeup = value (drumGlueMakeup);
    s.glueMix = value (drumGlueMix, 1.f);
    s.crushDrive = value (drumCrushDrive);
    s.crushMix = value (drumCrushMix);
    s.crushTone = value (drumCrushTone, 0.5f);
    s.smashThreshold = value (drumSmashThreshold, -24.f);
    s.smashRatio = value (drumSmashRatio, 1.f);
    s.smileLowDb = value (drumSmileLow);
    s.smileAirDb = value (drumSmileAir);
    s.magEnabled = value (drumMagOn) > 0.5f;
    s.magRouting = (int) std::lround (value (drumMagRouting));
    s.magThreshold = value (drumMagThreshold, -18.f);
    s.magRatio = value (drumMagRatio, 2.f);
    s.magTiming = (int) std::lround (value (drumMagTiming, 3.f));
    s.magMakeup = value (drumMagMakeup);
    s.magFlux = (int) std::lround (value (drumMagFlux, 1.f));
    s.magIntensity = value (drumMagIntensity);
    s.magTransformer = value (drumMagTransformer, 1.f) > 0.5f;
    s.magOutput = value (drumMagOutput);
    s.magMix = value (drumMagMix, 1.f);
    s.osFactor = os;
    return s;
}

bbm::SampleSettings BoomBapMixAudioProcessor::makeSample (int os) const
{
    using namespace bbm::ids;
    bbm::SampleSettings s;
    s.inputDb = value (inputDb);
    s.dust = value (sampleDust);
    s.warmth = value (sampleWarmth);
    s.filter = value (sampleFilter);
    s.body = value (sampleBody);
    s.wobble = value (sampleWobble);
    s.space = value (sampleSpace);
    s.width = value (sampleWidth);
    s.pocket = value (samplePocket);
    s.bassRole = (int) std::lround (value (sampleBassRole, 2.f));
    s.hpfHz = value (sampleHpf, 20.f);
    s.lpfHz = value (sampleLpf, 20000.f);
    s.lpfQ = value (sampleLpfQ, 0.7f);
    s.drift = value (sampleDrift);
    s.tilt = value (sampleTilt);
    s.presenceDb = value (samplePresence);
    s.bodyDb = value (sampleBodyDb);
    s.snareHz = value (sampleSnareHz, 3200.f);
    s.snareDb = value (sampleSnareDb);
    s.kickDepth = value (sampleKickDepth);
    s.bassLane = value (sampleBassLane);
    s.bassLaneHz = value (sampleBassLaneHz, 120.f);
    s.samplerMode = (int) std::lround (value (sampleSamplerMode));
    s.samplerRate = value (sampleSamplerRate, 48000.f);
    s.samplerBits = value (sampleSamplerBits, 16.f);
    s.samplerMix = value (sampleSamplerMix);
    s.colourMode = (int) std::lround (value (sampleColourMode));
    s.colourDrive = value (sampleColourDrive);
    s.colourMix = value (sampleColourMix, 1.f);
    s.modMode = (int) std::lround (value (sampleModMode));
    s.modRate = value (sampleModRate, 0.4f);
    s.modDepth = value (sampleModDepth, 0.3f);
    s.modMix = value (sampleModMix);
    s.vinyl = value (sampleVinyl);
    s.wow = value (sampleWow);
    s.flutter = value (sampleFlutter);
    s.dynEnabled = value (sampleDynOn) > 0.5f;
    s.dynThreshold = value (sampleDynThreshold, -18.f);
    s.dynRatio = value (sampleDynRatio, 1.5f);
    s.dynAttackMs = value (sampleDynAttack, 25.f);
    s.dynReleaseMs = value (sampleDynRelease, 150.f);
    s.dynMix = value (sampleDynMix, 1.f);
    s.magEnabled = value (sampleMagOn) > 0.5f;
    s.magThreshold = value (sampleMagThreshold, -18.f);
    s.magRatio = value (sampleMagRatio, 2.f);
    s.magTiming = (int) std::lround (value (sampleMagTiming, 3.f));
    s.magMakeup = value (sampleMagMakeup);
    s.magFlux = (int) std::lround (value (sampleMagFlux, 1.f));
    s.magIntensity = value (sampleMagIntensity);
    s.magTransformer = value (sampleMagTransformer, 1.f) > 0.5f;
    s.magOutput = value (sampleMagOutput);
    s.magMix = value (sampleMagMix, 1.f);
    s.stereoWidth = value (sampleStereoWidth, 1.f);
    s.monoHz = value (sampleMonoHz, 20.f);
    s.revMode = (int) std::lround (value (sampleRevMode));
    s.revSend = value (sampleRevSend);
    s.revDecay = value (sampleRevDecay, 0.6f);
    s.revPredelayMs = value (sampleRevPredelay, 10.f);
    s.revDamp = value (sampleRevDamp, 0.4f);
    s.revHpf = value (sampleRevHpf, 180.f);
    s.revLpf = value (sampleRevLpf, 7000.f);
    s.revWidth = value (sampleRevWidth, 0.6f);
    s.revReturn = value (sampleRevReturn, 0.5f);
    s.delMode = (int) std::lround (value (sampleDelMode));
    s.delSync = value (sampleDelSync, 1.f) > 0.5f;
    s.delDivision = (int) std::lround (value (sampleDelDivision, 3.f));
    s.delTimeMs = value (sampleDelTime, 250.f);
    s.delFeedback = value (sampleDelFeedback, 0.25f);
    s.delHpf = value (sampleDelHpf, 180.f);
    s.delLpf = value (sampleDelLpf, 5000.f);
    s.delSend = value (sampleDelSend);
    s.delReturn = value (sampleDelReturn, 0.4f);
    s.delPitch = value (sampleDelPitch);
    s.routing = (int) std::lround (value (sampleRouting));
    s.steps = (int) std::lround (value (sampleSteps, 65535.f));
    s.gateDepth = value (sampleGateDepth);
    s.gateMix = value (sampleGateMix);
    s.preSend = value (samplePreSend) > 0.5f;
    s.osFactor = os;
    return s;
}

bbm::BassSettings BoomBapMixAudioProcessor::makeBass (int os) const
{
    using namespace bbm::ids;
    bbm::BassSettings s;
    s.inputDb = value (inputDb);
    s.weight = value (bassWeight);
    s.warmth = value (bassWarmth);
    s.thump = value (bassThump);
    s.tight = value (bassTight);
    s.grit = value (bassGrit);
    s.body = value (bassBody);
    s.pluck = value (bassPluck);
    s.filter = value (bassFilter);
    s.kick = value (bassKick);
    s.blend = value (bassBlend, 1.f);
    s.source = (int) std::lround (value (bassSource, 4.f));
    s.cutoff = value (bassCutoff, 20000.f);
    s.resonance = value (bassReso, 0.7f);
    s.harm = value (bassHarm);
    s.octave = value (bassOctave);
    s.pluckAmt = value (bassPluckAmt);
    s.decayAmt = value (bassDecayAmt);
    s.dynEnabled = value (bassDynOn) > 0.5f;
    s.dynThreshold = value (bassDynThreshold, -18.f);
    s.dynRatio = value (bassDynRatio, 2.f);
    s.dynAttackMs = value (bassDynAttack, 20.f);
    s.dynReleaseMs = value (bassDynRelease, 140.f);
    s.samplerMode = (int) std::lround (value (bassSamplerMode));
    s.samplerRate = value (bassSamplerRate, 48000.f);
    s.samplerBits = value (bassSamplerBits, 16.f);
    s.samplerMix = value (bassSamplerMix);
    s.colourMode = (int) std::lround (value (bassColourMode));
    s.colourDrive = value (bassColourDrive);
    s.colourMix = value (bassColourMix, 1.f);
    s.monoHz = value (bassMonoHz, 120.f);
    s.kickDepth = value (bassKickDepth);
    s.kickSens = value (bassKickSens, 0.2f);
    s.kickAttackMs = value (bassKickAttack, 3.f);
    s.kickReleaseMs = value (bassKickRelease, 120.f);
    s.kickNoteHz = value (bassKickNoteHz, 70.f);
    s.kickNoteDb = value (bassKickNoteDb);
    s.outputDb = value (bassOut);
    s.osFactor = os;
    return s;
}

void BoomBapMixAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midi);
    const auto started = juce::Time::getMillisecondCounterHiRes();

    auto main = getBusBuffer (buffer, true, 0);
    auto side = getBusBuffer (buffer, true, 1);
    auto output = getBusBuffer (buffer, false, 0);
    if (main.getNumChannels() < 2 || output.getNumChannels() < 2)
        return;

    if (output.getWritePointer (0) != main.getReadPointer (0))
    {
        output.copyFrom (0, 0, main, 0, 0, main.getNumSamples());
        output.copyFrom (1, 0, main, 1, 0, main.getNumSamples());
    }

    const int os = bbm::oversamplingFactorFromIndex ((int) std::lround (value (bbm::ids::oversampling)));
    const int latency = drum.latencyFor (os);
    if (latency != reportedLatency)
    {
        setLatencySamples (latency);
        reportedLatency = latency;
        dryDelay.clear();
    }
    dryDelay.setDelay (latency);

    const int requested = std::clamp ((int) std::lround (value (bbm::ids::mode)), 0, 2);
    if (fadeLeft == 0 && requested != fadeTo)
    {
        fadeFrom = fadeTo;
        fadeTo = requested;
        fadeTotal = std::max (1, (int) (0.05 * currentSampleRate));
        fadeLeft = fadeTotal;
    }
    else if (fadeLeft > 0 && requested != fadeTo)
    {
        fadeFrom = fadeTo;
        fadeTo = requested;
        fadeTotal = std::max (1, fadeLeft);
    }

    bbm::HostClock clock;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto bpm = pos->getBpm())
                clock.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
            {
                clock.ppq = *ppq;
                clock.hasPpq = true;
            }
        }

    bypassGain.setTargetValue (value (bbm::ids::bypass) > 0.5f ? 1.f : 0.f);
    mixGain.setTargetValue (value (bbm::ids::mix, 1.f));
    outGain.setTargetValue (dbToGain (value (bbm::ids::outputDb)));
    const bool levelMatch = value (bbm::ids::levelMatch) > 0.5f;

    const int total = output.getNumSamples();
    int offset = 0;
    bbm::BlockMeters blockMeters;

    while (offset < total)
    {
        const int count = std::min (maxBlock, total - offset);
        fadeA.copyFrom (0, 0, output, 0, offset, count);
        fadeA.copyFrom (1, 0, output, 1, offset, count);
        float* aCh[2] = { fadeA.getWritePointer (0), fadeA.getWritePointer (1) };
        juce::AudioBuffer<float> viewA (aCh, 2, count);

        const float* scL = nullptr;
        const float* scR = nullptr;
        int scCh = 0;
        if (side.getNumChannels() > 0)
        {
            scL = side.getReadPointer (0) + offset;
            scCh = 1;
            if (side.getNumChannels() > 1)
            {
                scR = side.getReadPointer (1) + offset;
                scCh = 2;
            }
        }

        auto render = [&] (juce::AudioBuffer<float>& view, int mode, bbm::BlockMeters& meters)
        {
            if (mode == 0)
                drum.process (view, makeDrum (os), meters);
            else if (mode == 1)
                sample.process (view, makeSample (os), clock, scL, scR, scCh, meters);
            else
                bass.process (view, scL, scR, scCh, makeBass (os), meters);
        };

        if (fadeLeft > 0)
        {
            fadeB.copyFrom (0, 0, output, 0, offset, count);
            fadeB.copyFrom (1, 0, output, 1, offset, count);
            float* bCh[2] = { fadeB.getWritePointer (0), fadeB.getWritePointer (1) };
            juce::AudioBuffer<float> viewB (bCh, 2, count);
            bbm::BlockMeters ignored;
            render (viewA, fadeFrom, ignored);
            render (viewB, fadeTo, blockMeters);
            auto* aL = viewA.getWritePointer (0);
            auto* aR = viewA.getWritePointer (1);
            auto* bL = viewB.getWritePointer (0);
            auto* bR = viewB.getWritePointer (1);
            for (int i = 0; i < count; ++i)
            {
                const float t = 1.f - (float) fadeLeft / (float) fadeTotal;
                aL[i] = aL[i] * (1.f - t) + bL[i] * t;
                aR[i] = aR[i] * (1.f - t) + bR[i] * t;
                if (fadeLeft > 0)
                    --fadeLeft;
            }
        }
        else
        {
            render (viewA, fadeTo, blockMeters);
        }

        auto* wetL = viewA.getWritePointer (0);
        auto* wetR = viewA.getWritePointer (1);
        auto* outL = output.getWritePointer (0);
        auto* outR = output.getWritePointer (1);
        double wetSq = 0.0, drySq = 0.0;
        float inPeakL = 0.f, inPeakR = 0.f;
        for (int i = 0; i < count; ++i)
        {
            const float rawL = outL[offset + i];
            const float rawR = outR[offset + i];
            inPeakL = std::max (inPeakL, std::abs (rawL));
            inPeakR = std::max (inPeakR, std::abs (rawR));
            float dL = rawL;
            float dR = rawR;
            dryDelay.process (dL, dR);
            wetSq += (double) wetL[i] * wetL[i] + (double) wetR[i] * wetR[i];
            drySq += (double) dL * dL + (double) dR * dR;
            const float b = bypassGain.getNextValue();
            const float m = juce::jlimit (0.f, 1.f, mixGain.getNextValue());
            const float g = outGain.getNextValue();
            float match = 1.f;
            if (levelMatch)
                match = matchGain.getNextValue();
            const float mixedL = m * wetL[i] * match + (1.f - m) * dL;
            const float mixedR = m * wetR[i] * match + (1.f - m) * dR;
            float yL = b * dL + (1.f - b) * mixedL * g;
            float yR = b * dR + (1.f - b) * mixedR * g;
            if (! std::isfinite (yL))
                yL = 0.f;
            if (! std::isfinite (yR))
                yR = 0.f;
            outL[offset + i] = yL;
            outR[offset + i] = yR;
        }
        auto holdPeak = [] (std::atomic<float>& dest, float peak)
        {
            dest.store (std::max (peak, dest.load() * 0.9f));
        };
        holdPeak (meters.inL, inPeakL);
        holdPeak (meters.inR, inPeakR);

        if (levelMatch)
        {
            const float wetRms = std::sqrt ((float) (wetSq / std::max (1, count * 2)));
            const float dryRms = std::sqrt ((float) (drySq / std::max (1, count * 2)));
            const float target = wetRms > 1.0e-5f ? juce::jlimit (0.25f, 4.f, dryRms / wetRms) : 1.f;
            matchGain.setTargetValue (target);
        }

        offset += count;
    }

    auto hold = [] (std::atomic<float>& dest, float peak)
    {
        dest.store (std::max (peak, dest.load() * 0.9f));
    };
    float outPeakL = 0.f, outPeakR = 0.f;
    for (int i = 0; i < total; ++i)
    {
        outPeakL = std::max (outPeakL, std::abs (output.getReadPointer (0)[i]));
        outPeakR = std::max (outPeakR, std::abs (output.getReadPointer (1)[i]));
    }
    hold (meters.outL, outPeakL);
    hold (meters.outR, outPeakR);
    hold (meters.gr, blockMeters.gr);
    hold (meters.flux, blockMeters.fluxVu);
    hold (meters.low, blockMeters.low);
    hold (meters.mid, blockMeters.mid);
    hold (meters.high, blockMeters.high);
    hold (meters.reverb, blockMeters.reverb);
    hold (meters.delay, blockMeters.delay);
    meters.sidechain.store (blockMeters.sidechain);
    meters.mode.store (fadeLeft > 0 ? fadeTo : fadeTo);

    const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - started;
    const double bufferMs = 1000.0 * (double) total / currentSampleRate;
    meters.cpu.store (bufferMs > 0.0 ? (float) (elapsedMs / bufferMs) : 0.f);
}

int BoomBapMixAudioProcessor::getNumPrograms()
{
    return (int) bbm::factoryPresets().size();
}

int BoomBapMixAudioProcessor::getCurrentProgram() { return currentProgram; }

void BoomBapMixAudioProcessor::setCurrentProgram (int index) { applyFactoryPreset (index); }

const juce::String BoomBapMixAudioProcessor::getProgramName (int index)
{
    const auto& presets = bbm::factoryPresets();
    if (index < 0 || index >= (int) presets.size())
        return {};
    return presets[(size_t) index].name;
}

int BoomBapMixAudioProcessor::getSelectedPreset (int mode) const
{
    if (mode < 0 || mode > 2)
        return -1;
    return selectedPreset[mode];
}

juce::String BoomBapMixAudioProcessor::getPresetDescription() const
{
    const int mode = std::clamp ((int) std::lround (value (bbm::ids::mode)), 0, 2);
    const int index = selectedPreset[mode];
    const auto& presets = bbm::factoryPresets();
    if (index < 0 || index >= (int) presets.size())
        return "Manual settings";
    return presets[(size_t) index].description;
}

void BoomBapMixAudioProcessor::applyFactoryPreset (int index)
{
    const auto& presets = bbm::factoryPresets();
    if (index < 0 || index >= (int) presets.size())
        return;

    const auto& preset = presets[(size_t) index];
    const juce::String prefix (modePrefix (preset.mode));
    applying = true;

    for (auto* param : getParameters())
    {
        auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param);
        if (withId == nullptr)
            continue;
        const auto id = withId->paramID;
        if (id.startsWith (prefix) || id.startsWith ("global."))
            param->setValueNotifyingHost (param->getDefaultValue());
    }

    for (const auto& set : preset.values)
        if (auto* param = apvts.getParameter (set.id))
            param->setValueNotifyingHost (param->convertTo0to1 (set.value));

    if (auto* param = apvts.getParameter (bbm::ids::mode))
        param->setValueNotifyingHost (param->convertTo0to1 ((float) preset.mode));

    selectedPreset[preset.mode] = index;
    currentProgram = index;
    dirty = false;
    applying = false;
    fadeTo = preset.mode;
    fadeLeft = 0;
}

juce::ValueTree BoomBapMixAudioProcessor::captureModeTree (int mode) const
{
    juce::ValueTree tree ("Slot");
    tree.setProperty ("mode", mode, nullptr);
    const juce::String prefix (modePrefix (mode));
    for (auto* param : getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            if (withId->paramID.startsWith (prefix))
                tree.setProperty (withId->paramID, param->getValue(), nullptr);
    return tree;
}

void BoomBapMixAudioProcessor::restoreModeTree (int mode, const juce::ValueTree& tree)
{
    const juce::String prefix (modePrefix (mode));
    for (auto* param : getParameters())
    {
        auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param);
        if (withId == nullptr)
            continue;
        const auto id = withId->paramID;
        if (id.startsWith (prefix) && tree.hasProperty (id))
            param->setValueNotifyingHost ((float) tree.getProperty (id));
    }
}

void BoomBapMixAudioProcessor::captureSlot (int mode, int slot) { abState[mode][slot] = captureModeTree (mode); }
void BoomBapMixAudioProcessor::restoreSlot (int mode, int slot) { restoreModeTree (mode, abState[mode][slot]); }

void BoomBapMixAudioProcessor::toggleAB()
{
    const int mode = std::clamp ((int) std::lround (value (bbm::ids::mode)), 0, 2);
    const int slot = abSlot[mode];
    abState[mode][slot] = captureModeTree (mode);
    const int next = 1 - slot;
    if (abState[mode][next].isValid() && abState[mode][next].getNumProperties() > 1)
        restoreModeTree (mode, abState[mode][next]);
    else
        abState[mode][next] = captureModeTree (mode);
    abSlot[mode] = next;
}

void BoomBapMixAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("BoomBapMix");
    root.setProperty ("schema", 1, nullptr);
    root.setProperty ("editorW", editorWidth.load(), nullptr);
    root.setProperty ("editorH", editorHeight.load(), nullptr);
    root.setProperty ("program", currentProgram, nullptr);
    root.setProperty ("sub0", subTab[0].load(), nullptr);
    root.setProperty ("sub1", subTab[1].load(), nullptr);
    root.setProperty ("sub2", subTab[2].load(), nullptr);
    root.setProperty ("ab0", abSlot[0], nullptr);
    root.setProperty ("ab1", abSlot[1], nullptr);
    root.setProperty ("ab2", abSlot[2], nullptr);
    root.addChild (apvts.copyState(), -1, nullptr);

    for (int mode = 0; mode < 3; ++mode)
        for (int slot = 0; slot < 2; ++slot)
            if (abState[mode][slot].isValid())
            {
                auto child = abState[mode][slot].createCopy();
                child.setProperty ("slot", slot, nullptr);
                root.addChild (child, -1, nullptr);
            }

    juce::MemoryOutputStream stream (destData, false);
    root.writeToStream (stream);
}

void BoomBapMixAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto root = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! root.isValid())
        return;

    auto params = root.getChildWithName ("PARAMS");
    if (params.isValid())
        apvts.replaceState (params);
    else if (root.hasType ("PARAMS"))
        apvts.replaceState (root);

    editorWidth = juce::jlimit (1000, 2200, (int) root.getProperty ("editorW", 1320));
    editorHeight = juce::jlimit (670, 1400, (int) root.getProperty ("editorH", 840));
    currentProgram = (int) root.getProperty ("program", 0);
    subTab[0] = (int) root.getProperty ("sub0", 0);
    subTab[1] = (int) root.getProperty ("sub1", 0);
    subTab[2] = (int) root.getProperty ("sub2", 0);
    abSlot[0] = (int) root.getProperty ("ab0", 0);
    abSlot[1] = (int) root.getProperty ("ab1", 0);
    abSlot[2] = (int) root.getProperty ("ab2", 0);

    for (int i = 0; i < root.getNumChildren(); ++i)
    {
        auto child = root.getChild (i);
        if (! child.hasType ("Slot"))
            continue;
        const int mode = (int) child.getProperty ("mode", 0);
        const int slot = (int) child.getProperty ("slot", 0);
        if (mode >= 0 && mode < 3 && slot >= 0 && slot < 2)
            abState[mode][slot] = child;
    }

    fadeTo = std::clamp ((int) std::lround (value (bbm::ids::mode)), 0, 2);
    fadeLeft = 0;
    reset();
}
