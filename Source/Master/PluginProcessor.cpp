#include "PluginProcessor.h"

#include "Parameters/FactoryPresets.h"
#include "Parameters/ParameterIds.h"
#include "DSP/EnvelopeFollowers/EnvelopeFollower.h"
#include "DSP/Filters/Biquad.h"
#include "DSP/Filters/Crossover.h"
#include "DSP/Saturation/Saturation.h"
#include "DSP/Utilities/OversamplingStage.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
float dbToLin (float db) noexcept
{
    return std::pow (10.f, db / 20.f);
}

float sane (float x) noexcept
{
    return std::isfinite (x) ? std::clamp (x, -2.f, 2.f) : 0.f;
}

int wrap (int i, int n) noexcept
{
    while (i < 0)
        i += n;
    while (i >= n)
        i -= n;
    return i;
}

float hermite (float ym1, float y0, float y1, float y2, float t) noexcept
{
    const float c0 = y0;
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

struct Ring
{
    std::vector<float> l, r;
    int n = 8;
    int w = 0;
    int delay = 1;

    void prepare (int capacity, int delaySamples)
    {
        n = std::max (16, capacity);
        delay = std::clamp (delaySamples, 1, n - 2);
        l.assign ((size_t) n, 0.f);
        r.assign ((size_t) n, 0.f);
        w = 0;
    }

    void setDelay (int delaySamples) noexcept
    {
        delay = std::clamp (delaySamples, 1, n - 2);
    }

    void readWrite (float& x, float& y) noexcept
    {
        l[(size_t) w] = x;
        r[(size_t) w] = y;
        const int d = wrap (w - delay, n);
        x = l[(size_t) d];
        y = r[(size_t) d];
        if (++w >= n)
            w = 0;
    }
};

struct BandComp
{
    bbm::EnvelopeFollower env;
    float gr = 0.f;

    float gain (float left, float right, float threshold, float ratio, float attackCoef, float releaseCoef, float capDb) noexcept
    {
        const float det = std::max (std::abs (left), std::abs (right));
        const float level = env.process (det, attackCoef, releaseCoef);
        float over = 20.f * std::log10 (level + 1.0e-8f) - threshold;
        if (over < 0.f)
            over = 0.f;
        const float r = std::max (1.f, ratio);
        gr = std::min (capDb, over * (1.f - 1.f / r));
        return dbToLin (-gr);
    }
};
}

struct BoomBapMasterAudioProcessor::Impl
{
    double sr = 48000.0;
    int pad = 240;
    int osLatency = 0;
    float bpm = 90.f;

    bbm::Biquad inLpL, inLpR, inHpL, inHpR, inB1L, inB1R, inB2L, inB2R, inB3L, inB3R, inB4L, inB4R;
    float dcLx = 0, dcLy = 0, dcRx = 0, dcRy = 0;

    float heldL = 0, heldR = 0;
    int sampStep = 0;
    bbm::Biquad sampLpL, sampLpR, sampBumpL, sampBumpR;

    float tapeMemL = 0, tapeMemR = 0;
    float sampMemL = 0, sampMemR = 0;
    float conMemL = 0, conMemR = 0;
    bbm::Biquad tapeLowL, tapeLowR, tapeAirL, tapeAirR;
    std::vector<float> wowL, wowR;
    int wowN = 32;
    int wowW = 0;
    float wowPhase = 0.f;
    uint32_t hissRng = 0x4D3157u;

    bbm::Biquad lowL, lowR, highL, highR, b1L, b1R, b2L, b2R, boostL, boostR, attenL, attenR, tiltL, tiltR;

    bbm::Biquad glueHpfL, glueHpfR;
    BandComp glue;

    bbm::Biquad dyn1L, dyn1R, dyn2L, dyn2R, deessL, deessR;
    bbm::EnvelopeFollower dyn1Env, dyn2Env, deessEnv;

    bbm::ThreeBandSplit splitL, splitR;
    BandComp mbL, mbM, mbH;

    bbm::Biquad sideHpL, sideHpR;
    float corrLR = 0, corrL = 1.0e-6f, corrR = 1.0e-6f;

    Ring bypassRing, limitRing;
    float limEnv = 1.f;
    int limAbove = 0;

    bbm::OversamplingStage oversampling;
    bbm::Biquad weightL, weightR;
    bbm::Biquad spec[6];
    float specE[6] {};
    float mom = 1.0e-10f, shortE = 1.0e-10f;
    double integ = 0.0;
    int integN = 0;
    float tpHistL[4] {}, tpHistR[4] {};
    uint32_t ditherRng = 0xB00Bu;

    void prepare (double sampleRate, int block)
    {
        sr = sampleRate;
        pad = std::max (8, (int) std::ceil (sampleRate * 0.005));
        oversampling.prepare (std::max (block, 16384));
        osLatency = 0;
        const int cap = pad + oversampling.maxLatency() + 32;
        bypassRing.prepare (cap, pad);
        limitRing.prepare (cap, pad);
        wowN = 64;
        wowL.assign ((size_t) wowN, 0.f);
        wowR.assign ((size_t) wowN, 0.f);
        weightL.setHighShelf (sr, 1500.f, 0.7f, 4.f);
        weightR.setHighpass (sr, 60.f, 0.707f);
        const float bands[6] = { 60.f, 150.f, 400.f, 1000.f, 3000.f, 8000.f };
        for (int i = 0; i < 6; ++i)
            spec[i].setBandpass (sr, bands[i], 0.7f);
        reset();
    }

    void reset() noexcept
    {
        inLpL.reset(); inLpR.reset(); inHpL.reset(); inHpR.reset();
        inB1L.reset(); inB1R.reset(); inB2L.reset(); inB2R.reset(); inB3L.reset(); inB3R.reset(); inB4L.reset(); inB4R.reset();
        dcLx = dcLy = dcRx = dcRy = 0.f;
        heldL = heldR = 0.f;
        sampStep = 0;
        sampLpL.reset(); sampLpR.reset(); sampBumpL.reset(); sampBumpR.reset();
        tapeMemL = tapeMemR = sampMemL = sampMemR = conMemL = conMemR = 0.f;
        tapeLowL.reset(); tapeLowR.reset(); tapeAirL.reset(); tapeAirR.reset();
        std::fill (wowL.begin(), wowL.end(), 0.f);
        std::fill (wowR.begin(), wowR.end(), 0.f);
        wowW = 0;
        wowPhase = 0.f;
        lowL.reset(); lowR.reset(); highL.reset(); highR.reset();
        b1L.reset(); b1R.reset(); b2L.reset(); b2R.reset();
        boostL.reset(); boostR.reset(); attenL.reset(); attenR.reset(); tiltL.reset(); tiltR.reset();
        glueHpfL.reset(); glueHpfR.reset();
        glue = {};
        dyn1L.reset(); dyn1R.reset(); dyn2L.reset(); dyn2R.reset(); deessL.reset(); deessR.reset();
        dyn1Env.reset(); dyn2Env.reset(); deessEnv.reset();
        splitL.reset(); splitR.reset();
        mbL = {}; mbM = {}; mbH = {};
        sideHpL.reset(); sideHpR.reset();
        corrLR = 0.f;
        corrL = corrR = 1.0e-6f;
        std::fill (bypassRing.l.begin(), bypassRing.l.end(), 0.f);
        std::fill (bypassRing.r.begin(), bypassRing.r.end(), 0.f);
        std::fill (limitRing.l.begin(), limitRing.l.end(), 0.f);
        std::fill (limitRing.r.begin(), limitRing.r.end(), 0.f);
        bypassRing.w = limitRing.w = 0;
        limEnv = 1.f;
        limAbove = 0;
        oversampling.reset();
        weightL.reset();
        weightR.reset();
        for (auto& band : spec)
            band.reset();
        for (float& e : specE)
            e = 0.f;
        mom = shortE = 1.0e-10f;
        integ = 0.0;
        integN = 0;
        for (float& h : tpHistL)
            h = 0.f;
        for (float& h : tpHistR)
            h = 0.f;
    }
};

BoomBapMasterAudioProcessor::BoomBapMasterAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "MASTER", createMasterParameterLayout()),
      impl (std::make_unique<Impl>())
{
    using namespace bbm::master;
    const char* ids[] = {
        bypass, os, inTrim, inDc, inHpfOn, inHpfHz,
        in1On, in1Hz, in1Db, in1Q, in2On, in2Hz, in2Db, in2Q,
        in3On, in3Hz, in3Db, in3Q, in4On, in4Hz, in4Db, in4Q,
        sampOn, sampVoice, sampMix, sampLevel,
        conOn, conVoice, conDrive, conHead, conTrim, conBlend,
        tapeOn, tapeSpeed, tapeDrive, tapeTrim, tapeBlend, tapeHiss, tapeWow,
        toneOn, lowOn, lowHz, lowDb, lowAssign, highOn, highHz, highDb, highAssign,
        bell1On, bell1Hz, bell1Db, bell1Q, bell1Assign, bell2On, bell2Hz, bell2Db, bell2Q, bell2Assign,
        boostDb, attenDb, tiltDb,
        glueOn, gluePos, glueMode, glueThr, glueRatio, glueKnee, glueAtk, glueRel, glueHpf, glueMake, glueMix, glueCap,
        dynOn, dyn1On, dyn1Hz, dyn1Q, dyn1Range, dyn1Thr, dyn1Atk, dyn1Rel,
        dyn2On, dyn2Hz, dyn2Q, dyn2Range, dyn2Thr, dyn2Atk, dyn2Rel, deessOn, deessHz, deessRange,
        mbOn, mbLowHz, mbHighHz, mbSolo,
        mbLOn, mbLThr, mbLRatio, mbLAtk, mbLRel, mbLCap,
        mbMOn, mbMThr, mbMRatio, mbMAtk, mbMRel, mbMCap,
        mbHOn, mbHThr, mbHRatio, mbHAtk, mbHRel, mbHCap,
        stOn, stMid, stSide, stBal, stHpfOn, stHpfHz, stHpfBlend,
        clipOn, clipThr, clipHard, clipComp, finishTrim,
        limOn, limMode, limLook, limRel, limCeil, limDrive, guardOn, guardCeil, dither
    };
    for (const char* id : ids)
        bind (id);
}

BoomBapMasterAudioProcessor::~BoomBapMasterAudioProcessor() = default;

std::atomic<float>* BoomBapMasterAudioProcessor::bind (const char* id)
{
    auto* raw = apvts.getRawParameterValue (id);
    bound[id] = raw;
    jassert (raw != nullptr);
    return raw;
}

float BoomBapMasterAudioProcessor::value (const char* id, float fallback) const noexcept
{
    const auto it = bound.find (id);
    return it == bound.end() || it->second == nullptr ? fallback : it->second->load();
}

float BoomBapMasterAudioProcessor::sixteenthMs() const noexcept
{
    const float bpm = std::max (20.f, meters.bpm.load());
    return 60000.f / bpm / 4.f;
}

bool BoomBapMasterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BoomBapMasterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    impl->prepare (sampleRate, samplesPerBlock);
    const int factor = value (bbm::master::os) > 1.5f ? 4 : value (bbm::master::os) > 0.5f ? 2 : 1;
    impl->osLatency = impl->oversampling.latencyFor (factor);
    impl->bypassRing.setDelay (impl->pad + impl->osLatency);
    impl->limitRing.setDelay (impl->pad);
    setLatencySamples (impl->pad + impl->osLatency);
}

void BoomBapMasterAudioProcessor::releaseResources() {}

int BoomBapMasterAudioProcessor::getNumPrograms()
{
    return (int) bbm::master::masterPresets().size();
}

void BoomBapMasterAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String BoomBapMasterAudioProcessor::getProgramName (int index)
{
    const auto& presets = bbm::master::masterPresets();
    if (index < 0 || index >= (int) presets.size())
        return {};
    return presets[(size_t) index].name;
}

void BoomBapMasterAudioProcessor::applyPreset (int index)
{
    const auto& presets = bbm::master::masterPresets();
    if (index < 0 || index >= (int) presets.size())
        return;
    program = index;
    for (auto* param : getParameters())
        param->setValueNotifyingHost (param->getDefaultValue());
    for (const auto& set : presets[(size_t) index].values)
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (set.id)))
            param->setValueNotifyingHost (param->convertTo0to1 (set.value));
}

void BoomBapMasterAudioProcessor::toggleAB()
{
    auto state = apvts.copyState();
    slots[ab] = state;
    ab ^= 1;
    if (slots[ab].isValid())
        apvts.replaceState (slots[ab]);
    else
        slots[ab] = state;
}

void BoomBapMasterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapMasterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

void BoomBapMasterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midi);
    if (buffer.getNumChannels() < 2)
        return;

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto bpm = pos->getBpm())
                impl->bpm = (float) *bpm;
    meters.bpm.store (impl->bpm);

    using namespace bbm::master;
    const int n = buffer.getNumSamples();
    const float sr = (float) impl->sr;
    const bool bypassed = value (bypass) > 0.5f;
    const int factor = value (os) > 1.5f ? 4 : value (os) > 0.5f ? 2 : 1;
    const int osLat = impl->oversampling.latencyFor (factor);
    if (osLat != impl->osLatency)
    {
        impl->osLatency = osLat;
        impl->bypassRing.setDelay (impl->pad + osLat);
        setLatencySamples (impl->pad + osLat);
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    float inPeak = 0.f;

    const float trim = dbToLin (value (inTrim));
    const bool dc = value (inDc) > 0.5f;
    const bool hpfOn = value (inHpfOn) > 0.5f;
    const bool b1 = value (in1On) > 0.5f && std::abs (value (in1Db)) > 0.05f;
    const bool b2 = value (in2On) > 0.5f && std::abs (value (in2Db)) > 0.05f;
    const bool b3 = value (in3On) > 0.5f && std::abs (value (in3Db)) > 0.05f;
    const bool b4 = value (in4On) > 0.5f && std::abs (value (in4Db)) > 0.05f;
    if (hpfOn)
    {
        impl->inHpL.setHighpass (impl->sr, value (inHpfHz, 22.f), 0.707f);
        impl->inHpR.setHighpass (impl->sr, value (inHpfHz, 22.f), 0.707f);
    }
    if (b1)
    {
        impl->inB1L.setLowShelf (impl->sr, value (in1Hz, 80.f), value (in1Q, 0.7f), value (in1Db));
        impl->inB1R.setLowShelf (impl->sr, value (in1Hz, 80.f), value (in1Q, 0.7f), value (in1Db));
    }
    if (b2)
    {
        impl->inB2L.setPeak (impl->sr, value (in2Hz, 250.f), value (in2Q, 0.7f), value (in2Db));
        impl->inB2R.setPeak (impl->sr, value (in2Hz, 250.f), value (in2Q, 0.7f), value (in2Db));
    }
    if (b3)
    {
        impl->inB3L.setPeak (impl->sr, value (in3Hz, 3000.f), value (in3Q, 0.7f), value (in3Db));
        impl->inB3R.setPeak (impl->sr, value (in3Hz, 3000.f), value (in3Q, 0.7f), value (in3Db));
    }
    if (b4)
    {
        impl->inB4L.setHighShelf (impl->sr, value (in4Hz, 10000.f), value (in4Q, 0.7f), value (in4Db));
        impl->inB4R.setHighShelf (impl->sr, value (in4Hz, 10000.f), value (in4Q, 0.7f), value (in4Db));
    }

    const bool sampOnFlag = value (sampOn) > 0.5f && value (sampMix) > 0.001f;
    const int voice = (int) std::lround (value (sampVoice));
    const float sampWet = value (sampMix);
    const float sampGain = dbToLin (value (sampLevel));
    const float rates[3] = { 26040.f, 40000.f, 32000.f };
    const int bits[3] = { 12, 12, 16 };
    const float lpfHz[3] = { 9000.f, 14000.f, 12000.f };
    const float bumpDb[3] = { 1.6f, 0.6f, 0.4f };
    const int holdN = std::max (1, (int) std::lround (sr / rates[std::clamp (voice, 0, 2)]));
    if (sampOnFlag)
    {
        const int v = std::clamp (voice, 0, 2);
        impl->sampLpL.setLowpass (impl->sr, lpfHz[v], 0.7f);
        impl->sampLpR.setLowpass (impl->sr, lpfHz[v], 0.7f);
        impl->sampBumpL.setLowShelf (impl->sr, 120.f, 0.7f, bumpDb[v]);
        impl->sampBumpR.setLowShelf (impl->sr, 120.f, 0.7f, bumpDb[v]);
    }

    for (int i = 0; i < n; ++i)
    {
        float l = L[i];
        float r = R[i];
        inPeak = std::max (inPeak, std::max (std::abs (l), std::abs (r)));
        if (bypassed)
        {
            impl->bypassRing.readWrite (l, r);
            L[i] = l;
            R[i] = r;
            continue;
        }

        l *= trim;
        r *= trim;
        if (dc)
        {
            const float ly = l - impl->dcLx + 0.995f * impl->dcLy;
            const float ry = r - impl->dcRx + 0.995f * impl->dcRy;
            impl->dcLx = l;
            impl->dcRx = r;
            impl->dcLy = ly;
            impl->dcRy = ry;
            l = ly;
            r = ry;
        }
        if (hpfOn)
        {
            l = impl->inHpL.process (l);
            r = impl->inHpR.process (r);
        }
        if (b1) { l = impl->inB1L.process (l); r = impl->inB1R.process (r); }
        if (b2) { l = impl->inB2L.process (l); r = impl->inB2R.process (r); }
        if (b3) { l = impl->inB3L.process (l); r = impl->inB3R.process (r); }
        if (b4) { l = impl->inB4L.process (l); r = impl->inB4R.process (r); }

        if (sampOnFlag)
        {
            if (++impl->sampStep >= holdN)
            {
                impl->sampStep = 0;
                const float levels = (float) ((1 << (bits[std::clamp (voice, 0, 2)] - 1)) - 1);
                impl->heldL = std::round (l * levels) / levels;
                impl->heldR = std::round (r * levels) / levels;
            }
            float wl = impl->sampBumpL.process (impl->sampLpL.process (impl->heldL));
            float wr = impl->sampBumpR.process (impl->sampLpR.process (impl->heldR));
            if (voice == 2)
            {
                wl = bbm::tapeSample (wl, 0.15f, impl->sampMemL);
                wr = bbm::tapeSample (wr, 0.15f, impl->sampMemR);
            }
            l = bbm::mixDryWet (l, wl * sampGain, sampWet);
            r = bbm::mixDryWet (r, wr * sampGain, sampWet);
        }
        L[i] = l;
        R[i] = r;
    }

    float glueGr = 0.f, dynGr = 0.f, mbGr = 0.f, clipGr = 0.f;

    if (! bypassed)
    {
        const bool conOnFlag = value (conOn) > 0.5f;
        const bool tapeOnFlag = value (tapeOn) > 0.5f;
        const bool toneOnFlag = value (toneOn) > 0.5f;
        const bool glueOnFlag = value (glueOn) > 0.5f;
        const bool mixBus = std::lround (value (gluePos)) == 1;
        const bool dynOnFlag = value (dynOn) > 0.5f;
        const bool mbOnFlag = value (mbOn) > 0.5f;
        const bool stOnFlag = value (stOn) > 0.5f;
        const bool clipOnFlag = value (clipOn) > 0.5f;

        impl->oversampling.process (buffer, factor, [&] (juce::dsp::AudioBlock<float> block)
        {
            const double procSr = impl->sr * (double) std::max (1, factor);
            const float proc = (float) procSr;
            auto* lCh = block.getChannelPointer (0);
            auto* rCh = block.getChannelPointer (1);
            const int count = (int) block.getNumSamples();

            const int gMode = (int) std::lround (value (glueMode));
            const float gThr = value (glueThr, -18.f);
            const float gRatio = value (glueRatio, 2.f);
            const float gCap = value (glueCap, 6.f);
            const float gAtk = bbm::onePoleCoef (std::max (0.0005f, value (glueAtk, 30.f) * 0.001f * (gMode == 1 ? 1.15f : 1.f)), proc);
            const float gRel = bbm::onePoleCoef (std::max (0.01f, value (glueRel, 100.f) * 0.001f * (gMode == 1 ? 1.25f : 1.f)), proc);
            const float gMake = dbToLin (value (glueMake));
            const float gMix = value (glueMix, 1.f);
            if (glueOnFlag)
            {
                impl->glueHpfL.setHighpass (procSr, value (glueHpf, 80.f), 0.707f);
                impl->glueHpfR.setHighpass (procSr, value (glueHpf, 80.f), 0.707f);
            }

            const float deskDrive = value (conDrive);
            const float deskHead = dbToLin (value (conHead));
            const float deskTrim = dbToLin (value (conTrim));
            const float deskBlend = value (conBlend, 1.f);
            const int deskVoice = (int) std::lround (value (conVoice));
            const bool fastTape = std::lround (value (tapeSpeed)) == 1;
            const float tapeDriveAmt = value (tapeDrive);
            const float tapeTrimGain = dbToLin (value (tapeTrim));
            const float tapeBlendAmt = value (tapeBlend, 0.2f);
            const bool hiss = value (tapeHiss) > 0.5f;
            const bool wow = value (tapeWow) > 0.5f;
            if (tapeOnFlag)
            {
                const float bump = fastTape ? 0.8f : 2.4f;
                const float air = fastTape ? 0.5f : -1.4f;
                impl->tapeLowL.setLowShelf (procSr, fastTape ? 45.f : 55.f, 0.7f, bump);
                impl->tapeLowR.setLowShelf (procSr, fastTape ? 45.f : 55.f, 0.7f, bump);
                impl->tapeAirL.setHighShelf (procSr, fastTape ? 12000.f : 8000.f, 0.7f, air);
                impl->tapeAirR.setHighShelf (procSr, fastTape ? 12000.f : 8000.f, 0.7f, air);
            }

            auto applyGlue = [&] (float& l, float& r)
            {
                const float detL = impl->glueHpfL.process (l);
                const float detR = impl->glueHpfR.process (r);
                float ratio = gRatio;
                if (gMode == 2)
                    ratio = ratio / (1.f + 0.12f * std::max (0.f, 20.f * std::log10 (std::max (std::abs (detL), std::abs (detR)) + 1.0e-8f) - gThr));
                const float g = impl->glue.gain (detL, detR, gThr, std::max (1.f, ratio), gAtk, gRel, gCap) * gMake;
                glueGr = std::max (glueGr, impl->glue.gr);
                l = bbm::mixDryWet (l, l * g, gMix);
                r = bbm::mixDryWet (r, r * g, gMix);
            };

            if (toneOnFlag)
            {
                auto setShelf = [&] (bbm::Biquad& a, bbm::Biquad& b, bool high, float hz, float db)
                {
                    if (high) { a.setHighShelf (procSr, hz, 0.7f, db); b.setHighShelf (procSr, hz, 0.7f, db); }
                    else { a.setLowShelf (procSr, hz, 0.7f, db); b.setLowShelf (procSr, hz, 0.7f, db); }
                };
                if (value (lowOn) > 0.5f && std::abs (value (lowDb)) > 0.04f)
                    setShelf (impl->lowL, impl->lowR, false, value (lowHz, 80.f), value (lowDb));
                if (value (highOn) > 0.5f && std::abs (value (highDb)) > 0.04f)
                    setShelf (impl->highL, impl->highR, true, value (highHz, 10000.f), value (highDb));
                if (value (bell1On) > 0.5f && std::abs (value (bell1Db)) > 0.04f)
                {
                    impl->b1L.setPeak (procSr, value (bell1Hz, 250.f), value (bell1Q, 0.7f), value (bell1Db));
                    impl->b1R.setPeak (procSr, value (bell1Hz, 250.f), value (bell1Q, 0.7f), value (bell1Db));
                }
                if (value (bell2On) > 0.5f && std::abs (value (bell2Db)) > 0.04f)
                {
                    impl->b2L.setPeak (procSr, value (bell2Hz, 3500.f), value (bell2Q, 0.7f), value (bell2Db));
                    impl->b2R.setPeak (procSr, value (bell2Hz, 3500.f), value (bell2Q, 0.7f), value (bell2Db));
                }
                if (value (boostDb) > 0.04f)
                {
                    impl->boostL.setLowShelf (procSr, 60.f, 0.6f, value (boostDb));
                    impl->boostR.setLowShelf (procSr, 60.f, 0.6f, value (boostDb));
                }
                if (value (attenDb) < -0.04f)
                {
                    impl->attenL.setPeak (procSr, 180.f, 0.6f, value (attenDb));
                    impl->attenR.setPeak (procSr, 180.f, 0.6f, value (attenDb));
                }
                if (std::abs (value (tiltDb)) > 0.04f)
                {
                    impl->tiltL.setHighShelf (procSr, 8000.f, 0.7f, value (tiltDb));
                    impl->tiltR.setHighShelf (procSr, 8000.f, 0.7f, value (tiltDb));
                }
            }

            if (dynOnFlag || value (deessOn) > 0.5f)
            {
                impl->dyn1L.setBandpass (procSr, value (dyn1Hz, 180.f), value (dyn1Q, 1.f));
                impl->dyn1R.setBandpass (procSr, value (dyn1Hz, 180.f), value (dyn1Q, 1.f));
                impl->dyn2L.setBandpass (procSr, value (dyn2Hz, 3500.f), value (dyn2Q, 1.f));
                impl->dyn2R.setBandpass (procSr, value (dyn2Hz, 3500.f), value (dyn2Q, 1.f));
                impl->deessL.setBandpass (procSr, value (deessHz, 7000.f), 1.2f);
                impl->deessR.setBandpass (procSr, value (deessHz, 7000.f), 1.2f);
            }
            if (mbOnFlag)
            {
                impl->splitL.set (procSr, value (mbLowHz, 110.f), value (mbHighHz, 3000.f));
                impl->splitR.set (procSr, value (mbLowHz, 110.f), value (mbHighHz, 3000.f));
            }
            if (stOnFlag && value (stHpfOn) > 0.5f)
            {
                impl->sideHpL.setHighpass (procSr, value (stHpfHz, 90.f), 0.707f);
                impl->sideHpR.setHighpass (procSr, value (stHpfHz, 90.f), 0.707f);
            }

            const float clipLevel = dbToLin (value (clipThr, -1.f));
            const float clipShape = value (clipHard);
            const float clipMake = dbToLin (value (clipComp));

            auto toneBand = [&] (float& l, float& r, bool enabled, int assign, bbm::Biquad& a, bbm::Biquad& b)
            {
                if (! enabled)
                    return;
                if (assign == 1)
                {
                    const float mid = 0.5f * (l + r);
                    const float side = 0.5f * (l - r);
                    const float m = a.process (mid);
                    l = m + side;
                    r = m - side;
                }
                else if (assign == 2)
                {
                    const float mid = 0.5f * (l + r);
                    const float side = 0.5f * (l - r);
                    const float s = a.process (side);
                    l = mid + s;
                    r = mid - s;
                }
                else
                {
                    l = a.process (l);
                    r = b.process (r);
                }
            };

            auto dynCut = [&] (float& l, float& r, bbm::Biquad& a, bbm::Biquad& b, bbm::EnvelopeFollower& env,
                               float thr, float range, float atk, float rel)
            {
                const float bl = a.process (l);
                const float br = b.process (r);
                const float e = env.process (std::max (std::abs (bl), std::abs (br)), atk, rel);
                float over = 20.f * std::log10 (e + 1.0e-8f) - thr;
                if (over < 0.f)
                    over = 0.f;
                const float cut = std::min (range, over);
                dynGr = std::max (dynGr, cut);
                const float k = 1.f - dbToLin (-cut);
                l -= bl * k;
                r -= br * k;
            };

            for (int i = 0; i < count; ++i)
            {
                float l = lCh[i];
                float r = rCh[i];

                if (conOnFlag && deskDrive > 1.0e-5f)
                {
                    float cl = l * deskHead;
                    float cr = r * deskHead;
                    if (deskVoice == 2)
                    {
                        cl = bbm::transformerSample (cl, deskDrive);
                        cr = bbm::transformerSample (cr, deskDrive);
                    }
                    else if (deskVoice == 1)
                    {
                        cl = bbm::tubeSample (cl, deskDrive);
                        cr = bbm::tubeSample (cr, deskDrive);
                    }
                    else
                    {
                        cl = bbm::tapeSample (cl, deskDrive * 0.45f, impl->conMemL);
                        cr = bbm::tapeSample (cr, deskDrive * 0.45f, impl->conMemR);
                    }
                    l = bbm::mixDryWet (l, cl * deskTrim, deskBlend);
                    r = bbm::mixDryWet (r, cr * deskTrim, deskBlend);
                }

                if (glueOnFlag && mixBus)
                    applyGlue (l, r);

                if (tapeOnFlag)
                {
                    float tl = impl->tapeAirL.process (impl->tapeLowL.process (l));
                    float tr = impl->tapeAirR.process (impl->tapeLowR.process (r));
                    if (tapeDriveAmt > 1.0e-5f)
                    {
                        tl = bbm::tapeSample (tl, tapeDriveAmt, impl->tapeMemL);
                        tr = bbm::tapeSample (tr, tapeDriveAmt, impl->tapeMemR);
                    }
                    tl *= tapeTrimGain;
                    tr *= tapeTrimGain;
                    if (wow && impl->wowN > 8)
                    {
                        impl->wowL[(size_t) impl->wowW] = tl;
                        impl->wowR[(size_t) impl->wowW] = tr;
                        impl->wowPhase += 6.2831853f * 0.45f / proc;
                        const float depth = 1.5f + 0.8f * std::sin (impl->wowPhase);
                        const int d = wrap (impl->wowW - (int) depth, impl->wowN);
                        tl = bbm::mixDryWet (tl, impl->wowL[(size_t) d], 0.35f);
                        tr = bbm::mixDryWet (tr, impl->wowR[(size_t) d], 0.35f);
                        if (++impl->wowW >= impl->wowN)
                            impl->wowW = 0;
                    }
                    if (hiss)
                    {
                        impl->hissRng = impl->hissRng * 1664525u + 1013904223u;
                        const float nse = ((impl->hissRng >> 8) & 65535) / 65535.f * 2.f - 1.f;
                        tl += nse * 0.0004f;
                        tr += nse * 0.0004f;
                    }
                    l = bbm::mixDryWet (l, tl, tapeBlendAmt);
                    r = bbm::mixDryWet (r, tr, tapeBlendAmt);
                }

                if (toneOnFlag)
                {
                    toneBand (l, r, value (lowOn) > 0.5f && std::abs (value (lowDb)) > 0.04f, (int) std::lround (value (lowAssign)), impl->lowL, impl->lowR);
                    toneBand (l, r, value (boostDb) > 0.04f, 0, impl->boostL, impl->boostR);
                    toneBand (l, r, value (attenDb) < -0.04f, 0, impl->attenL, impl->attenR);
                    toneBand (l, r, value (bell1On) > 0.5f && std::abs (value (bell1Db)) > 0.04f, (int) std::lround (value (bell1Assign)), impl->b1L, impl->b1R);
                    toneBand (l, r, value (bell2On) > 0.5f && std::abs (value (bell2Db)) > 0.04f, (int) std::lround (value (bell2Assign)), impl->b2L, impl->b2R);
                    toneBand (l, r, value (highOn) > 0.5f && std::abs (value (highDb)) > 0.04f, (int) std::lround (value (highAssign)), impl->highL, impl->highR);
                    toneBand (l, r, std::abs (value (tiltDb)) > 0.04f, 0, impl->tiltL, impl->tiltR);
                }

                if (glueOnFlag && ! mixBus)
                    applyGlue (l, r);

                if (dynOnFlag && value (dyn1On) > 0.5f)
                    dynCut (l, r, impl->dyn1L, impl->dyn1R, impl->dyn1Env, value (dyn1Thr, -18.f), value (dyn1Range, 1.5f),
                            bbm::onePoleCoef (value (dyn1Atk, 15.f) * 0.001f, proc), bbm::onePoleCoef (value (dyn1Rel, 120.f) * 0.001f, proc));
                if (dynOnFlag && value (dyn2On) > 0.5f)
                    dynCut (l, r, impl->dyn2L, impl->dyn2R, impl->dyn2Env, value (dyn2Thr, -18.f), value (dyn2Range, 1.5f),
                            bbm::onePoleCoef (value (dyn2Atk, 8.f) * 0.001f, proc), bbm::onePoleCoef (value (dyn2Rel, 80.f) * 0.001f, proc));
                if (value (deessOn) > 0.5f)
                    dynCut (l, r, impl->deessL, impl->deessR, impl->deessEnv, -16.f, value (deessRange, 1.5f),
                            bbm::onePoleCoef (0.004f, proc), bbm::onePoleCoef (0.06f, proc));

                if (mbOnFlag)
                {
                    float ll, lm, lh, rl, rm, rh;
                    impl->splitL.process (l, ll, lm, lh);
                    impl->splitR.process (r, rl, rm, rh);
                    auto band = [&] (BandComp& comp, float& a, float& b, bool on, float thr, float ratio, float atkMs, float relMs, float cap)
                    {
                        if (! on || ratio <= 1.01f)
                            return;
                        const float g = comp.gain (a, b, thr, ratio,
                                                   bbm::onePoleCoef (std::max (0.0005f, atkMs * 0.001f), proc),
                                                   bbm::onePoleCoef (std::max (0.01f, relMs * 0.001f), proc), cap);
                        mbGr = std::max (mbGr, comp.gr);
                        a *= g;
                        b *= g;
                    };
                    band (impl->mbL, ll, rl, value (mbLOn) > 0.5f, value (mbLThr, -20.f), value (mbLRatio, 1.f), value (mbLAtk, 45.f), value (mbLRel, 180.f), value (mbLCap, 1.f));
                    band (impl->mbM, lm, rm, value (mbMOn) > 0.5f, value (mbMThr, -20.f), value (mbMRatio, 1.f), value (mbMAtk, 25.f), value (mbMRel, 120.f), value (mbMCap, 1.f));
                    band (impl->mbH, lh, rh, value (mbHOn) > 0.5f, value (mbHThr, -20.f), value (mbHRatio, 1.f), value (mbHAtk, 12.f), value (mbHRel, 80.f), value (mbHCap, 1.f));
                    const int solo = (int) std::lround (value (mbSolo));
                    if (solo == 1) { l = ll; r = rl; }
                    else if (solo == 2) { l = lm; r = rm; }
                    else if (solo == 3) { l = lh; r = rh; }
                    else { l = ll + lm + lh; r = rl + rm + rh; }
                }

                if (stOnFlag)
                {
                    const float midG = dbToLin (value (stMid));
                    const float sideG = dbToLin (value (stSide));
                    const float bal = value (stBal);
                    float mid = 0.5f * (l + r) * midG;
                    float side = 0.5f * (l - r) * sideG;
                    if (value (stHpfOn) > 0.5f)
                    {
                        const float blend = value (stHpfBlend, 1.f);
                        const float fl = impl->sideHpL.process (side);
                        const float fr = impl->sideHpR.process (side);
                        juce::ignoreUnused (fr);
                        side = bbm::mixDryWet (side, fl, blend);
                    }
                    l = (mid + side) * (bal > 0.f ? 1.f - bal : 1.f);
                    r = (mid - side) * (bal < 0.f ? 1.f + bal : 1.f);
                }

                if (clipOnFlag)
                {
                    auto shave = [&] (float x)
                    {
                        const float ax = std::abs (x);
                        if (ax <= clipLevel)
                            return x;
                        const float over = ax - clipLevel;
                        const float soft = clipLevel + over / (1.f + over * (1.5f + clipShape * 12.f));
                        const float y = std::copysign (soft, x);
                        clipGr = std::max (clipGr, 20.f * std::log10 ((ax + 1.0e-8f) / (std::abs (y) + 1.0e-8f)));
                        return y;
                    };
                    l = shave (l) * clipMake;
                    r = shave (r) * clipMake;
                }

                lCh[i] = sane (l);
                rCh[i] = sane (r);
            }
        });

        const float finish = dbToLin (value (finishTrim));
        const float drive = dbToLin (value (limDrive));
        const bool limOnFlag = value (limOn) > 0.5f;
        const bool guardOnFlag = value (guardOn) > 0.5f;
        const bool adaptive = std::lround (value (limMode)) == 1;
        const float ceiling = dbToLin (value (limCeil, -0.3f));
        const float guardLevel = dbToLin (value (guardCeil, -1.f));
        const int look = std::clamp ((int) std::lround (sr * value (limLook, 1.5f) * 0.001f), 1, impl->pad);
        const float relSec = std::max (0.02f, value (limRel, 100.f) * 0.001f);
        const float relCoef = bbm::onePoleCoef (adaptive ? relSec : relSec, sr);
        const float fastCoef = bbm::onePoleCoef (std::max (0.008f, relSec * 0.35f), sr);
        const int ditherMode = (int) std::lround (value (dither));
        float limGr = 0.f, guardGr = 0.f, samplePeak = 0.f, truePeak = 0.f;

        for (int i = 0; i < n; ++i)
        {
            float l = L[i] * finish * drive;
            float r = R[i] * finish * drive;
            auto& ring = impl->limitRing;
            ring.l[(size_t) ring.w] = l;
            ring.r[(size_t) ring.w] = r;
            const int d = wrap (ring.w - impl->pad, ring.n);
            float peak = 0.f;
            for (int k = 0; k <= look; ++k)
            {
                const int id = wrap (d + k, ring.n);
                peak = std::max (peak, std::max (std::abs (ring.l[(size_t) id]), std::abs (ring.r[(size_t) id])));
            }
            const int dm1 = wrap (d - 1, ring.n);
            const int dp1 = wrap (d + 1, ring.n);
            const int dp2 = wrap (d + 2, ring.n);
            const float hpL = hermite (ring.l[(size_t) dm1], ring.l[(size_t) d], ring.l[(size_t) dp1], ring.l[(size_t) dp2], 0.5f);
            const float hpR = hermite (ring.r[(size_t) dm1], ring.r[(size_t) d], ring.r[(size_t) dp1], ring.r[(size_t) dp2], 0.5f);
            const float inter = std::max (peak, std::max (std::abs (hpL), std::abs (hpR)));
            float desired = 1.f;
            if (limOnFlag && peak > ceiling && peak > 1.0e-8f)
                desired = ceiling / peak;
            const float afterLim = desired;
            if (guardOnFlag && inter * desired > guardLevel && inter > 1.0e-8f)
                desired = guardLevel / inter;
            if (desired < impl->limEnv)
            {
                impl->limEnv = desired;
                ++impl->limAbove;
            }
            else
            {
                const float coef = (adaptive && impl->limAbove < (int) (0.03f * sr)) ? fastCoef : relCoef;
                impl->limEnv = coef * impl->limEnv + (1.f - coef) * desired;
                if (impl->limEnv > 0.999f)
                    impl->limAbove = 0;
            }
            if (afterLim < 0.999f)
                limGr = std::max (limGr, -20.f * std::log10 (std::max (afterLim, 1.0e-6f)));
            if (desired + 1.0e-5f < afterLim)
                guardGr = std::max (guardGr, -20.f * std::log10 (std::max (desired, 1.0e-6f)) + 20.f * std::log10 (std::max (afterLim, 1.0e-6f)));

            l = ring.l[(size_t) d] * impl->limEnv;
            r = ring.r[(size_t) d] * impl->limEnv;
            if (++ring.w >= ring.n)
                ring.w = 0;

            if (ditherMode > 0)
            {
                const float q = ditherMode == 1 ? (1.f / 32768.f) : (1.f / 8388608.f);
                auto unit = [&] ()
                {
                    impl->ditherRng = impl->ditherRng * 1664525u + 1013904223u;
                    return ((impl->ditherRng >> 8) & 65535) / 65535.f;
                };
                const float noise = (unit() - unit()) * q;
                l = std::round ((l + noise) / q) * q;
                r = std::round ((r + noise) / q) * q;
            }

            l = sane (l);
            r = sane (r);
            L[i] = l;
            R[i] = r;
            samplePeak = std::max (samplePeak, std::max (std::abs (l), std::abs (r)));
            for (int h = 3; h > 0; --h)
            {
                impl->tpHistL[h] = impl->tpHistL[h - 1];
                impl->tpHistR[h] = impl->tpHistR[h - 1];
            }
            impl->tpHistL[0] = l;
            impl->tpHistR[0] = r;
            truePeak = std::max (truePeak, std::max (std::abs (l), std::abs (r)));
            truePeak = std::max (truePeak, std::abs (hermite (impl->tpHistL[3], impl->tpHistL[2], impl->tpHistL[1], impl->tpHistL[0], 0.5f)));
            truePeak = std::max (truePeak, std::abs (hermite (impl->tpHistR[3], impl->tpHistR[2], impl->tpHistR[1], impl->tpHistR[0], 0.5f)));

            const float mid = 0.5f * (l + r);
            const float weighted = impl->weightL.process (impl->weightR.process (mid));
            const float e = weighted * weighted + 1.0e-12f;
            const float mCoef = bbm::onePoleCoef (0.4f, sr);
            const float sCoef = bbm::onePoleCoef (3.f, sr);
            impl->mom = mCoef * impl->mom + (1.f - mCoef) * e;
            impl->shortE = sCoef * impl->shortE + (1.f - sCoef) * e;
            impl->integ += (double) e;
            ++impl->integN;
            impl->corrLR = 0.999f * impl->corrLR + l * r;
            impl->corrL = 0.999f * impl->corrL + l * l;
            impl->corrR = 0.999f * impl->corrR + r * r;
            for (int b = 0; b < 6; ++b)
            {
                const float y = impl->spec[b].process (mid);
                impl->specE[b] = 0.99f * impl->specE[b] + 0.01f * y * y;
            }
        }

        auto lufs = [] (float energy)
        {
            return energy < 1.0e-12f ? -70.f : -0.691f + 10.f * std::log10 (energy);
        };
        meters.glueGr.store (glueOnFlag ? glueGr : 0.f);
        meters.dynGr.store (dynGr);
        meters.mbGr.store (mbOnFlag ? mbGr : 0.f);
        meters.clipGr.store (clipOnFlag ? clipGr : 0.f);
        meters.limGr.store (limOnFlag ? limGr : 0.f);
        meters.guardGr.store (guardOnFlag ? guardGr : 0.f);
        meters.samplePeak.store (samplePeak);
        meters.truePeak.store (truePeak);
        meters.outPeak.store (samplePeak);
        meters.lufsM.store (lufs (impl->mom));
        meters.lufsS.store (lufs (impl->shortE));
        meters.lufsI.store (lufs ((float) (impl->integ / std::max (1, impl->integN))));
        const float corr = impl->corrLR / std::sqrt (std::max (1.0e-12f, impl->corrL * impl->corrR));
        meters.correlation.store (std::clamp (corr, -1.f, 1.f));
        for (int b = 0; b < 6; ++b)
            meters.spectrum[b].store (std::sqrt (impl->specE[b]));
    }
    else
    {
        float outPeak = 0.f;
        for (int i = 0; i < n; ++i)
            outPeak = std::max (outPeak, std::max (std::abs (L[i]), std::abs (R[i])));
        meters.outPeak.store (outPeak);
        meters.samplePeak.store (outPeak);
        meters.glueGr.store (0.f);
        meters.limGr.store (0.f);
        meters.guardGr.store (0.f);
    }

    meters.inPeak.store (inPeak);
}
