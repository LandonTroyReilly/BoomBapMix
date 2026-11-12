#include "BassProcessor.h"

#include "../../DSP/Saturation/Saturation.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
namespace
{
float dbToGain (float db) noexcept { return std::pow (10.f, db / 20.f); }

float sane (float x) noexcept
{
    if (! std::isfinite (x))
        return 0.f;
    return std::clamp (x, -2.f, 2.f);
}
}

void BassProcessor::prepare (double sr, int maximumBlock)
{
    sampleRate = sr;
    samplerL.prepare (sr);
    samplerR.prepare (sr);
    dynamics.prepare (sr, 40.f);
    oversampling.prepare (maximumBlock);
    maxBlock = maximumBlock;
    dryL.assign ((size_t) maximumBlock, 0.f);
    dryR.assign ((size_t) maximumBlock, 0.f);
    fastA = onePoleCoef (0.002f, (float) sr);
    fastR = onePoleCoef (0.040f, (float) sr);
    slowA = onePoleCoef (0.030f, (float) sr);
    slowR = onePoleCoef (0.180f, (float) sr);
    reset();
}

void BassProcessor::reset()
{
    lpfL.reset(); lpfR.reset(); lowL.reset(); lowR.reset(); bodyL.reset(); bodyR.reset();
    kickNoteL.reset(); kickNoteR.reset();
    monoL.reset(); monoR.reset(); cabL.reset(); cabR.reset();
    dcL.reset(); dcR.reset();
    envL.reset(); envR.reset();
    samplerL.reset(); samplerR.reset();
    dynamics.reset();
    oversampling.reset();
    sideEnv.reset();
    tapeL = tapeR = 0.f;
    sideHold = 0;
}

int BassProcessor::latencyFor (int factor) const { return oversampling.latencyFor (factor); }
int BassProcessor::maxLatency() const { return oversampling.maxLatency(); }

void BassProcessor::process (juce::AudioBuffer<float>& buffer, const float* sideL, const float* sideR, int sideChannels,
                             const BassSettings& s, BlockMeters& meters)
{
    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    if (n > maxBlock)
        return;
    const float inGain = dbToGain (s.inputDb);
    const float sr = (float) sampleRate;
    const float caps[5] = { 220.f, 5000.f, 1400.f, 200.f, 20000.f };
    const int source = std::clamp (s.source, 0, 4);
    float cut = std::min (s.cutoff, caps[source]);
    cut *= (1.f - 0.75f * std::clamp (s.filter, 0.f, 1.f));
    cut = std::clamp (cut, 40.f, 20000.f);
    const bool useLpf = cut < 16000.f;
    const float q = std::clamp (s.resonance, 0.3f, 8.f);
    if (useLpf)
    {
        lpfL.setLowpass (sampleRate, cut, q);
        lpfR.setLowpass (sampleRate, cut, q);
    }
    const float weightDb = s.weight * 6.f;
    const float bodyDb = s.body * 4.f;
    lowL.setLowShelf (sampleRate, 70.f, 0.7f, weightDb);
    lowR.setLowShelf (sampleRate, 70.f, 0.7f, weightDb);
    bodyL.setPeak (sampleRate, 220.f, 0.8f, bodyDb);
    bodyR.setPeak (sampleRate, 220.f, 0.8f, bodyDb);
    kickNoteL.setPeak (sampleRate, s.kickNoteHz, 2.2f, s.kickNoteDb);
    kickNoteR.setPeak (sampleRate, s.kickNoteHz, 2.2f, s.kickNoteDb);
    monoL.setLowpass (sampleRate, std::max (40.f, s.monoHz), 0.707f);
    monoR.setLowpass (sampleRate, std::max (40.f, s.monoHz), 0.707f);

    const float pluck = std::clamp (s.pluckAmt + s.pluck, -1.f, 1.f);
    const float decay = std::clamp (s.decayAmt - s.tight * 0.8f, -1.f, 1.f);
    int samplerMode = s.samplerMode;
    float samplerMix = s.samplerMix;
    if (s.grit > 0.04f)
    {
        if (samplerMode == 0)
            samplerMode = 2;
        samplerMix = std::max (samplerMix, s.grit * 0.75f);
    }
    samplerL.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);
    samplerR.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);

    for (int i = 0; i < n; ++i)
    {
        float l = dcL.process (sane (L[i]) * inGain);
        float r = dcR.process (sane (R[i]) * inGain);
        dryL[(size_t) i] = l;
        dryR[(size_t) i] = r;
        if (useLpf)
        {
            l = lpfL.process (l);
            r = lpfR.process (r);
        }
        if (std::abs (weightDb) > 0.05f)
        {
            l = lowL.process (l);
            r = lowR.process (r);
        }
        if (std::abs (bodyDb) > 0.05f)
        {
            l = bodyL.process (l);
            r = bodyR.process (r);
        }
        if (s.kickNoteDb < -0.05f)
        {
            l = kickNoteL.process (l);
            r = kickNoteR.process (r);
        }
        l = envL.process (l, pluck, 0.f, decay, fastA, fastR, slowA, slowR);
        r = envR.process (r, pluck, 0.f, decay, fastA, fastR, slowA, slowR);
        L[i] = samplerL.process (l, samplerMode, samplerMix);
        R[i] = samplerR.process (r, samplerMode, samplerMix);
    }

    int colourMode = s.colourMode;
    float colourDrive = std::clamp (s.colourDrive + s.warmth * 0.7f + s.grit * 0.35f, 0.f, 1.f);
    if (colourMode == 0 && (s.warmth > 0.03f || s.grit > 0.2f))
        colourMode = 1;
    const float harm = std::clamp (s.harm + s.thump * 0.85f, 0.f, 1.f);
    const int factor = std::max (1, s.osFactor);
    const float procSr = sr * (float) factor;
    cabL.setBandpass (procSr, 250.f, 0.8f);
    cabR.setBandpass (procSr, 250.f, 0.8f);

    oversampling.process (buffer, factor, [&] (juce::dsp::AudioBlock<float> block)
    {
        auto* l = block.getChannelPointer (0);
        auto* r = block.getChannelPointer (1);
        const int count = (int) block.getNumSamples();
        for (int i = 0; i < count; ++i)
        {
            float a = l[i], b = r[i];
            if (harm > 0.001f)
            {
                const float hA = transformerSample (a, harm) - a;
                const float hB = transformerSample (b, harm) - b;
                const float octA = std::tanh (std::abs (a) * (1.f + s.octave * 3.f)) - std::abs (a);
                const float octB = std::tanh (std::abs (b) * (1.f + s.octave * 3.f)) - std::abs (b);
                a += hA * harm + octA * s.octave * 0.5f;
                b += hB * harm + octB * s.octave * 0.5f;
            }
            float ca = a, cb = b;
            if (colourMode == 1)
            {
                ca = tapeSample (a, colourDrive, tapeL);
                cb = tapeSample (b, colourDrive, tapeR);
            }
            else if (colourMode == 2)
            {
                ca = transformerSample (a, colourDrive);
                cb = transformerSample (b, colourDrive);
            }
            else if (colourMode == 3)
            {
                ca = tubeSample (a, colourDrive);
                cb = tubeSample (b, colourDrive);
            }
            else if (colourMode == 4 && colourDrive > 1.0e-5f)
            {
                ca = cabL.process (ampSample (a, colourDrive));
                cb = cabR.process (ampSample (b, colourDrive));
            }
            a = mixDryWet (a, ca, s.colourMix);
            b = mixDryWet (b, cb, s.colourMix);
            l[i] = sane (a);
            r[i] = sane (b);
        }
    });

    const bool runDyn = s.dynEnabled || s.tight > 0.15f;
    VCASettings ds;
    ds.enabled = runDyn;
    ds.thresholdDb = s.dynThreshold - s.tight * 6.f;
    ds.ratio = s.dynRatio;
    ds.attackSec = std::max (0.001f, s.dynAttackMs * 0.001f);
    ds.releaseSec = std::max (0.02f, s.dynReleaseMs * 0.001f);
    ds.kneeDb = 6.f;
    ds.mix = 1.f;
    const float dA = onePoleCoef (ds.attackSec, sr);
    const float dR = onePoleCoef (ds.releaseSec, sr);
    const float sideCoefA = onePoleCoef (std::max (0.001f, s.kickAttackMs * 0.001f), sr);
    const float sideCoefR = onePoleCoef (std::max (0.02f, s.kickReleaseMs * 0.001f), sr);
    const float depth = std::clamp (s.kickDepth + s.kick, 0.f, 1.f);
    const float outGain = dbToGain (s.outputDb);
    const float blend = std::clamp (s.blend, 0.f, 1.f);
    float sidePeak = 0.f;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i];
        float r = R[i];
        if (runDyn)
            dynamics.process (l, r, ds, dA, dR);

        const float lowLeft = monoL.process (l);
        const float lowRight = monoR.process (r);
        float low = 0.5f * (lowLeft + lowRight);
        float sc = 0.f;
        if (sideChannels > 0 && sideL != nullptr)
        {
            sc = std::abs (sideL[i]);
            if (sideChannels > 1 && sideR != nullptr)
                sc = std::max (sc, std::abs (sideR[i]));
        }
        sidePeak = std::max (sidePeak, sc);
        const float env = sideEnv.process (sc, sideCoefA, sideCoefR);
        if (depth > 0.001f && sideChannels > 0)
        {
            const float duck = 1.f - depth * std::clamp ((env - s.kickSens) * 4.f, 0.f, 1.f);
            low *= duck;
        }
        l = low + (l - lowLeft);
        r = low + (r - lowRight);
        l = dryL[(size_t) i] * (1.f - blend) + l * blend;
        r = dryR[(size_t) i] * (1.f - blend) + r * blend;
        L[i] = sane (l * outGain);
        R[i] = sane (r * outGain);
    }

    if (sidePeak > 0.0001f)
        sideHold = (int) (sampleRate * 0.5);
    else
        sideHold = std::max (0, sideHold - n);
    meters.sidechain = sideHold > 0 ? 1 : 0;
    meters.gr = runDyn ? dynamics.grDb : 0.f;
    meters.low = sidePeak;
}
}
