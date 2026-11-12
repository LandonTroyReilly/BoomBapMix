#include "DrumProcessor.h"

#include "../../DSP/Dynamics/TransientShaper.h"
#include "../../DSP/Dynamics/VCACompressor.h"
#include "../../DSP/Filters/Biquad.h"
#include "../../DSP/Filters/Crossover.h"
#include "../../DSP/Sampler/ConverterColour.h"
#include "../../DSP/Saturation/MagneticDynamics.h"
#include "../../DSP/Saturation/Saturation.h"
#include "../../DSP/Utilities/Modulation.h"
#include "../../DSP/Utilities/OversamplingStage.h"

#include <algorithm>
#include <cmath>

namespace bbm
{
namespace
{
float dbToGain (float db) noexcept
{
    return std::pow (10.f, db / 20.f);
}

float sane (float x) noexcept
{
    if (! std::isfinite (x))
        return 0.f;
    return std::clamp (x, -2.f, 2.f);
}
}

void DrumProcessor::prepare (double sr, int maxBlock)
{
    sampleRate = sr;
    left.sampler.prepare (sr);
    right.sampler.prepare (sr);
    glue.prepare (sr, 90.f);
    magnetic.prepare (sr);
    oversampling.prepare (maxBlock);
    fastA = onePoleCoef (0.0015f, (float) sr);
    fastR = onePoleCoef (0.030f, (float) sr);
    slowA = onePoleCoef (0.025f, (float) sr);
    slowR = onePoleCoef (0.160f, (float) sr);
    reset();
}

void DrumProcessor::reset()
{
    left = ChannelFilters {};
    right = ChannelFilters {};
    left.sampler.prepare (sampleRate);
    right.sampler.prepare (sampleRate);
    glue.reset();
    smash.reset();
    magnetic.reset();
    smileLowL.reset(); smileLowR.reset(); smileAirL.reset(); smileAirR.reset();
    oversampling.reset();
}

int DrumProcessor::latencyFor (int factor) const { return oversampling.latencyFor (factor); }
int DrumProcessor::maxLatency() const { return oversampling.maxLatency(); }

void DrumProcessor::updateCoeffs (const DrumSettings& s)
{
    const float kickDb = s.kickDb + s.weight * 5.f;
    const float bodyDb = s.bodyDb + s.weight * 1.5f;
    const float presenceDb = s.presenceDb + s.snap * 3.f;
    const float airDb = s.airDb - s.dust * 4.f;
    auto set = [&] (ChannelFilters& ch)
    {
        ch.hpf.setHighpass (sampleRate, std::max (20.f, s.hpfHz), 0.707f);
        ch.kick.setLowShelf (sampleRate, s.kickHz, 0.7f, kickDb);
        ch.body.setPeak (sampleRate, s.bodyHz, 0.9f, bodyDb);
        ch.box.setPeak (sampleRate, s.boxHz, std::clamp (s.boxQ, 0.5f, 2.f), s.boxDb);
        ch.presence.setPeak (sampleRate, s.presenceHz, 0.8f, presenceDb);
        ch.air.setHighShelf (sampleRate, s.airHz, 0.7f, airDb);
        ch.split.set (sampleRate, s.xLow, s.xHigh);
    };
    set (left);
    set (right);
}

void DrumProcessor::process (juce::AudioBuffer<float>& buffer, const DrumSettings& s, BlockMeters& meters)
{
    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    updateCoeffs (s);
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    const float inGain = dbToGain (s.inputDb);
    const float lowA = std::clamp (s.lowAttack + s.punch * 0.8f, -1.f, 1.f);
    const float lowB = std::clamp (s.lowBody + s.weight * 0.25f, -1.f, 1.f);
    const float lowD = std::clamp (s.lowDecay - s.tight * 0.8f, -1.f, 1.f);
    const float midA = std::clamp (s.midAttack + s.punch * 0.45f, -1.f, 1.f);
    const float midB = std::clamp (s.midBody, -1.f, 1.f);
    const float midD = std::clamp (s.midDecay - s.tight * 0.35f, -1.f, 1.f);
    const float highA = std::clamp (s.highAttack + s.snap * 0.9f, -1.f, 1.f);
    const float highS = std::clamp (s.highSustain, -1.f, 1.f);

    int samplerMode = s.samplerMode;
    float samplerMix = s.samplerMix;
    if (s.dust > 0.03f)
    {
        if (samplerMode == 0)
            samplerMode = 2;
        samplerMix = std::max (samplerMix, s.dust * 0.85f);
    }
    left.sampler.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);
    right.sampler.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);

    float eLow = 0.f, eMid = 0.f, eHigh = 0.f;
    for (int i = 0; i < n; ++i)
    {
        float l = sane (L[i]) * inGain;
        float r = sane (R[i]) * inGain;
        l = left.dc.process (l);
        r = right.dc.process (r);
        if (s.hpfHz > 21.f)
        {
            l = left.hpf.process (l);
            r = right.hpf.process (r);
        }
        if (std::abs (s.kickDb + s.weight * 5.f) > 0.05f)
        {
            l = left.kick.process (l);
            r = right.kick.process (r);
        }
        if (std::abs (s.bodyDb + s.weight * 1.5f) > 0.05f)
        {
            l = left.body.process (l);
            r = right.body.process (r);
        }
        if (std::abs (s.boxDb) > 0.05f)
        {
            l = left.box.process (l);
            r = right.box.process (r);
        }
        if (std::abs (s.presenceDb + s.snap * 3.f) > 0.05f)
        {
            l = left.presence.process (l);
            r = right.presence.process (r);
        }
        if (std::abs (s.airDb - s.dust * 4.f) > 0.05f)
        {
            l = left.air.process (l);
            r = right.air.process (r);
        }

        const bool shape = std::abs (lowA) > 1.0e-4f || std::abs (lowB) > 1.0e-4f || std::abs (lowD) > 1.0e-4f
                        || std::abs (midA) > 1.0e-4f || std::abs (midB) > 1.0e-4f || std::abs (midD) > 1.0e-4f
                        || std::abs (highA) > 1.0e-4f || std::abs (highS) > 1.0e-4f;
        float ll = l, lm = 0.f, lh = 0.f, rl = r, rm = 0.f, rh = 0.f;
        if (shape)
        {
            left.split.process (l, ll, lm, lh);
            right.split.process (r, rl, rm, rh);
            ll = left.low.process (ll, lowA, lowB, lowD, fastA, fastR, slowA, slowR);
            lm = left.mid.process (lm, midA, midB, midD, fastA, fastR, slowA, slowR);
            lh = left.high.process (lh, highA, 0.f, highS, fastA, fastR, slowA, slowR);
            rl = right.low.process (rl, lowA, lowB, lowD, fastA, fastR, slowA, slowR);
            rm = right.mid.process (rm, midA, midB, midD, fastA, fastR, slowA, slowR);
            rh = right.high.process (rh, highA, 0.f, highS, fastA, fastR, slowA, slowR);
            l = ll + lm + lh;
            r = rl + rm + rh;
        }
        eLow += shape ? (ll * ll + rl * rl) : (l * l + r * r);
        eMid += lm * lm + rm * rm;
        eHigh += lh * lh + rh * rh;
        L[i] = left.sampler.process (l, samplerMode, samplerMix);
        R[i] = right.sampler.process (r, samplerMode, samplerMix);
    }

    const float denom = (float) std::max (1, n);
    meters.low = std::sqrt (eLow / denom);
    meters.mid = std::sqrt (eMid / denom);
    meters.high = std::sqrt (eHigh / denom);

    int colourMode = s.colourMode;
    float colourDrive = std::clamp (s.colourDrive + s.warmth * 0.75f, 0.f, 1.f);
    if (colourMode == 0 && s.warmth > 0.03f)
        colourMode = 1;

    const bool magOn = s.magEnabled;
    bool runGlue = s.glueEnabled || s.glue > 0.02f;
    bool magVca = true;
    if (magOn && s.magRouting == 0)
        runGlue = false;
    if (s.magRouting == 1)
        magVca = false;

    const float crushDrive = std::clamp (s.crushDrive + s.crush * 0.8f, 0.f, 1.f);
    const float crushMix = std::clamp (std::max (s.crushMix, s.crush * 0.7f), 0.f, 1.f);
    const int factor = std::max (1, s.osFactor);
    const float procSr = (float) sampleRate * (float) factor;

    MagneticSettings ms;
    ms.enabled = magOn;
    ms.vca = magVca;
    ms.transformer = s.magTransformer;
    ms.thresholdDb = s.magThreshold;
    ms.ratio = s.magRatio;
    magneticTiming (s.magTiming, ms.attackSec, ms.releaseSec);
    ms.makeupDb = s.magMakeup;
    ms.intensity = s.magIntensity;
    ms.outputDb = s.magOutput;
    ms.mix = s.magMix;
    ms.fluxMode = s.magFlux;

    VCASettings gs;
    gs.enabled = runGlue;
    gs.thresholdDb = s.glueThreshold - s.glue * 14.f;
    gs.ratio = std::clamp (s.glueRatio + s.glue * 2.f, 1.f, 20.f);
    gs.attackSec = std::max (0.0005f, s.glueAttackMs * 0.001f);
    gs.releaseSec = std::max (0.01f, s.glueReleaseMs * 0.001f);
    gs.kneeDb = s.glueKnee;
    gs.makeupDb = s.glueMakeup + s.glue * 2.f;
    gs.mix = s.glueMix;
    const float gA = onePoleCoef (gs.attackSec, procSr);
    const float gR = onePoleCoef (gs.releaseSec, procSr);

    glue.prepare (procSr, s.glueHpf);
    magnetic.prepare (procSr);
    left.crushTone.setHighpass (procSr, 400.f + s.crushTone * 8000.f, 0.707f);
    right.crushTone.setHighpass (procSr, 400.f + s.crushTone * 8000.f, 0.707f);

    const bool smileOn = s.smileLowDb > 0.05f || s.smileAirDb > 0.05f;
    const bool smashOn = s.smashRatio > 1.02f;
    const bool parallel = crushMix > 0.001f && (crushDrive > 0.001f || smileOn || smashOn);
    VCASettings smashSettings;
    smashSettings.enabled = smashOn;
    smashSettings.thresholdDb = s.smashThreshold;
    smashSettings.ratio = std::clamp (s.smashRatio, 1.f, 10.f);
    smashSettings.attackSec = 0.005f;
    smashSettings.releaseSec = 0.14f;
    smashSettings.kneeDb = 3.f;
    smashSettings.mix = 1.f;
    const float smashA = onePoleCoef (smashSettings.attackSec, procSr);
    const float smashR = onePoleCoef (smashSettings.releaseSec, procSr);
    smash.prepare (procSr, 40.f);
    if (smileOn)
    {
        smileLowL.setLowShelf (procSr, 80.f, 0.7f, s.smileLowDb);
        smileLowR.setLowShelf (procSr, 80.f, 0.7f, s.smileLowDb);
        smileAirL.setPeak (procSr, 3200.f, 0.55f, s.smileAirDb);
        smileAirR.setPeak (procSr, 3200.f, 0.55f, s.smileAirDb);
    }

    oversampling.process (buffer, factor, [&] (juce::dsp::AudioBlock<float> block)
    {
        auto* l = block.getChannelPointer (0);
        auto* r = block.getChannelPointer (1);
        const int count = (int) block.getNumSamples();
        for (int i = 0; i < count; ++i)
        {
            float a = l[i];
            float b = r[i];
            float ca = a, cb = b;
            if (colourMode == 1)
            {
                ca = tapeSample (a, colourDrive, left.tape);
                cb = tapeSample (b, colourDrive, right.tape);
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
            a = mixDryWet (a, ca, s.colourMix);
            b = mixDryWet (b, cb, s.colourMix);

            if (magOn)
                magnetic.process (a, b, ms, procSr);
            if (runGlue)
                glue.process (a, b, gs, gA, gR);

            if (parallel)
            {
                float wa = a;
                float wb = b;
                if (smashOn)
                    smash.process (wa, wb, smashSettings, smashA, smashR);
                if (smileOn)
                {
                    wa = smileAirL.process (smileLowL.process (wa));
                    wb = smileAirR.process (smileLowR.process (wb));
                }
                if (crushDrive > 0.001f)
                {
                    const float fa = left.crushTone.process (wa);
                    const float fb = right.crushTone.process (wb);
                    wa = crushSample (wa * (0.65f + 0.35f * s.crushTone) + fa * (1.f - s.crushTone), crushDrive);
                    wb = crushSample (wb * (0.65f + 0.35f * s.crushTone) + fb * (1.f - s.crushTone), crushDrive);
                }
                a = mixDryWet (a, wa, crushMix);
                b = mixDryWet (b, wb, crushMix);
            }

            l[i] = sane (a);
            r[i] = sane (b);
        }
    });

    meters.gr = runGlue ? glue.grDb : (magOn && magVca ? magnetic.vca.grDb : 0.f);
    meters.fluxVu = magOn ? magnetic.fluxVu : 0.f;
    meters.sidechain = 0;
}
}
