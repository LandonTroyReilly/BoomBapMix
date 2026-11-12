#include "SampleProcessor.h"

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

void SampleProcessor::prepare (double sr, int maxBlock)
{
    sampleRate = sr;
    samplerL.prepare (sr);
    samplerR.prepare (sr);
    magnetic.prepare (sr);
    dynamics.prepare (sr, 60.f);
    wow.prepare (sr);
    vinyl.prepare (sr);
    chorus.prepare (sr);
    reverb.prepare (sr);
    delay.prepare (sr);
    oversampling.prepare (maxBlock);
    const int preN = std::max (8, (int) (sr * 0.2));
    preL.assign ((size_t) preN, 0.f);
    preR.assign ((size_t) preN, 0.f);
    reset();
}

void SampleProcessor::reset()
{
    hpfL.reset(); hpfR.reset(); lpfL.reset(); lpfR.reset();
    tiltLoL.reset(); tiltLoR.reset(); tiltHiL.reset(); tiltHiR.reset();
    bodyL.reset(); bodyR.reset(); presL.reset(); presR.reset(); snareL.reset(); snareR.reset();
    laneL.reset(); laneR.reset(); monoL.reset(); monoR.reset(); cabL.reset(); cabR.reset();
    dcL.reset(); dcR.reset();
    samplerL.reset(); samplerR.reset();
    tapeL = tapeR = 0.f;
    magnetic.reset();
    dynamics.reset();
    wow.reset();
    vinyl.reset();
    chorus.reset();
    phaser.reset();
    reverb.reset();
    delay.reset();
    oversampling.reset();
    std::fill (preL.begin(), preL.end(), 0.f);
    std::fill (preR.begin(), preR.end(), 0.f);
    preWrite = 0;
    gateGain = 1.f;
    sampleCursor = 0.0;
    sideEnv.reset();
    sideHold = 0;
    driftPhase = 0.0;
}

int SampleProcessor::latencyFor (int factor) const { return oversampling.latencyFor (factor); }
int SampleProcessor::maxLatency() const { return oversampling.maxLatency(); }

void SampleProcessor::process (juce::AudioBuffer<float>& buffer, const SampleSettings& s, const HostClock& clock,
                               const float* sideL, const float* sideR, int sideChannels, BlockMeters& meters)
{
    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() < 2)
        return;

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    const float inGain = dbToGain (s.inputDb);
    const float sr = (float) sampleRate;

    float hpf = s.hpfHz;
    if (s.bassRole == 0)
        hpf = std::max (hpf, 110.f + s.filter * 70.f);
    else if (s.bassRole == 1)
        hpf = std::max (hpf, 32.f);

    const float lpf = std::clamp (s.lpfHz * (1.f - 0.82f * s.filter), 800.f, 20000.f);
    const float lpfQ = std::clamp (s.lpfQ, 0.5f, 4.f);
    const bool useHpf = hpf > 21.f;
    const bool useLpf = lpf < 17000.f || s.drift > 0.001f;
    const float tilt = std::clamp (s.tilt + (s.filter - 0.2f) * 0.f, -6.f, 6.f);
    const float bodyDb = s.bodyDb + s.body * 4.f;
    hpfL.setHighpass (sampleRate, hpf, 0.707f);
    hpfR.setHighpass (sampleRate, hpf, 0.707f);
    lpfL.setLowpass (sampleRate, lpf, lpfQ);
    lpfR.setLowpass (sampleRate, lpf, lpfQ);
    tiltLoL.setLowShelf (sampleRate, 180.f, 0.7f, -tilt);
    tiltLoR.setLowShelf (sampleRate, 180.f, 0.7f, -tilt);
    tiltHiL.setHighShelf (sampleRate, 6000.f, 0.7f, tilt);
    tiltHiR.setHighShelf (sampleRate, 6000.f, 0.7f, tilt);
    bodyL.setPeak (sampleRate, 280.f, 0.8f, bodyDb);
    bodyR.setPeak (sampleRate, 280.f, 0.8f, bodyDb);
    presL.setPeak (sampleRate, 3200.f, 0.8f, s.presenceDb);
    presR.setPeak (sampleRate, 3200.f, 0.8f, s.presenceDb);
    snareL.setPeak (sampleRate, s.snareHz, 1.4f, s.snareDb);
    snareR.setPeak (sampleRate, s.snareHz, 1.4f, s.snareDb);
    laneL.setLowpass (sampleRate, s.bassLaneHz, 0.7f);
    laneR.setLowpass (sampleRate, s.bassLaneHz, 0.7f);
    if (s.monoHz > 30.f)
    {
        monoL.setLowpass (sampleRate, s.monoHz, 0.707f);
        monoR.setLowpass (sampleRate, s.monoHz, 0.707f);
    }

    int samplerMode = s.samplerMode;
    float samplerMix = s.samplerMix;
    if (s.dust > 0.03f)
    {
        if (samplerMode == 0)
            samplerMode = 2;
        samplerMix = std::max (samplerMix, s.dust * 0.8f);
    }
    samplerL.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);
    samplerR.update (sampleRate, samplerMode, s.samplerRate, s.samplerBits);

    for (int i = 0; i < n; ++i)
    {
        float l = dcL.process (sane (L[i]) * inGain);
        float r = dcR.process (sane (R[i]) * inGain);
        if (useHpf)
        {
            l = hpfL.process (l);
            r = hpfR.process (r);
        }
        if (std::abs (tilt) > 0.05f)
        {
            l = tiltHiL.process (tiltLoL.process (l));
            r = tiltHiR.process (tiltLoR.process (r));
        }
        if (std::abs (bodyDb) > 0.05f)
        {
            l = bodyL.process (l);
            r = bodyR.process (r);
        }
        if (std::abs (s.presenceDb) > 0.05f)
        {
            l = presL.process (l);
            r = presR.process (r);
        }
        if (std::abs (s.snareDb) > 0.05f)
        {
            l = snareL.process (l);
            r = snareR.process (r);
        }
        if (useLpf)
        {
            if (s.drift > 0.001f)
            {
                const float moved = std::clamp (lpf + s.drift * 350.f * std::sin ((float) driftPhase), 800.f, 20000.f);
                lpfL.setLowpass (sampleRate, moved, lpfQ);
                lpfR.setLowpass (sampleRate, moved, lpfQ);
                driftPhase += 6.28318530718 / sampleRate * 0.33;
                if (driftPhase > 6.28318530718)
                    driftPhase -= 6.28318530718;
            }
            l = lpfL.process (l);
            r = lpfR.process (r);
        }
        if (s.bassLane > 0.001f)
        {
            const float ll = laneL.process (l);
            const float rr = laneR.process (r);
            l = (l - ll) + ll * (1.f + s.bassLane);
            r = (r - rr) + rr * (1.f + s.bassLane);
        }
        L[i] = samplerL.process (l, samplerMode, samplerMix);
        R[i] = samplerR.process (r, samplerMode, samplerMix);
    }

    int colourMode = s.colourMode;
    float colourDrive = std::clamp (s.colourDrive + s.warmth * 0.7f, 0.f, 1.f);
    if (colourMode == 0 && s.warmth > 0.03f)
        colourMode = 1;
    const int factor = std::max (1, s.osFactor);
    const float procSr = sr * (float) factor;
    cabL.setBandpass (procSr, 900.f, 0.8f);
    cabR.setBandpass (procSr, 900.f, 0.8f);
    magnetic.prepare (procSr);

    MagneticSettings ms;
    ms.enabled = s.magEnabled;
    ms.vca = true;
    ms.transformer = s.magTransformer;
    ms.thresholdDb = s.magThreshold - s.pocket * 4.f;
    ms.ratio = s.magRatio;
    magneticTiming (s.magTiming, ms.attackSec, ms.releaseSec);
    ms.makeupDb = s.magMakeup;
    ms.intensity = s.magIntensity;
    ms.outputDb = s.magOutput;
    ms.mix = s.magMix;
    ms.fluxMode = s.magFlux;

    oversampling.process (buffer, factor, [&] (juce::dsp::AudioBlock<float> block)
    {
        auto* l = block.getChannelPointer (0);
        auto* r = block.getChannelPointer (1);
        const int count = (int) block.getNumSamples();
        for (int i = 0; i < count; ++i)
        {
            float a = l[i], b = r[i];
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
            else if (colourMode == 3 || colourMode == 4)
            {
                ca = colourMode == 4 ? ampSample (a, colourDrive) : tubeSample (a, colourDrive);
                cb = colourMode == 4 ? ampSample (b, colourDrive) : tubeSample (b, colourDrive);
                if (colourMode == 4 && colourDrive > 0.001f)
                {
                    ca = cabL.process (ca);
                    cb = cabR.process (cb);
                }
            }
            a = mixDryWet (a, ca, s.colourMix);
            b = mixDryWet (b, cb, s.colourMix);
            if (s.magEnabled)
                magnetic.process (a, b, ms, procSr);
            l[i] = sane (a);
            r[i] = sane (b);
        }
    });

    const float wowAmt = std::clamp (s.wow + s.wobble * 0.8f, 0.f, 1.f);
    const float flutterAmt = std::clamp (s.flutter + s.wobble * 0.4f, 0.f, 1.f);
    const bool runDyn = s.dynEnabled || s.pocket > 0.03f;
    VCASettings ds;
    ds.enabled = runDyn;
    ds.thresholdDb = s.dynThreshold - s.pocket * 10.f;
    ds.ratio = std::clamp (s.dynRatio + s.pocket, 1.f, 10.f);
    ds.attackSec = std::max (0.001f, s.dynAttackMs * 0.001f);
    ds.releaseSec = std::max (0.02f, s.dynReleaseMs * 0.001f);
    ds.kneeDb = 6.f;
    ds.mix = s.dynMix;
    const float dA = onePoleCoef (ds.attackSec, sr);
    const float dR = onePoleCoef (ds.releaseSec, sr);
    const float width = std::clamp (s.stereoWidth + s.width * 0.55f, 0.f, 2.f);
    const float revSend = std::clamp (s.revSend + s.space * 0.4f, 0.f, 1.f);
    const float delSend = std::clamp (s.delSend + s.space * 0.28f, 0.f, 1.f);
    reverb.setMode (s.revMode, sampleRate);
    reverb.updateTone (sampleRate, s.revHpf, s.revLpf);

    float timeMs = s.delTimeMs;
    if (s.delSync)
        timeMs = DelayEngine::divisionMs (s.delDivision, clock.bpm);
    if (s.revPredelayMs > 1.f)
        timeMs += 0.f;

    float revMeter = 0.f, delMeter = 0.f, sidePeak = 0.f;
    const float sideA = onePoleCoef (0.005f, sr);
    const float sideRcoef = onePoleCoef (0.08f, sr);
    const int stepMask = std::clamp (s.steps, 0, 65535);
    const double samplesPerStep = sampleRate * 60.0 / std::max (20.0, clock.bpm) / 4.0;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i];
        float r = R[i];
        wow.process (l, r, wowAmt, flutterAmt, sr);
        if (s.vinyl > 0.001f)
        {
            const float noise = vinyl.next (s.vinyl + s.dust * 0.15f);
            l += noise;
            r += noise;
        }
        if (s.modMode == 1)
            chorus.process (l, r, s.modRate, s.modDepth, std::max (s.modMix, s.wobble * 0.15f), sr);
        else if (s.modMode == 2)
            phaser.process (l, r, s.modRate, s.modDepth, std::max (s.modMix, s.width * 0.1f), sr);

        if (runDyn)
            dynamics.process (l, r, ds, dA, dR);

        if (s.monoHz > 30.f)
        {
            const float lowL = monoL.process (l);
            const float lowR = monoR.process (r);
            const float low = 0.5f * (lowL + lowR);
            l = low + (l - lowL);
            r = low + (r - lowR);
        }

        const float mid = 0.5f * (l + r);
        const float side = 0.5f * (l - r) * width;
        l = mid + side;
        r = mid - side;

        int step = 0;
        if (clock.hasPpq)
            step = (int) std::floor (clock.ppq * 4.0 + (double) i / samplesPerStep);
        else
            step = (int) std::floor (sampleCursor / samplesPerStep);
        step = ((step % 16) + 16) % 16;
        const bool on = (stepMask & (1 << step)) != 0;
        const float target = (s.gateMix <= 0.001f || s.gateDepth <= 0.001f) ? 1.f : (on ? 1.f : 1.f - s.gateDepth);
        gateGain += (target - gateGain) * 0.05f;
        const float gatedL = l * gateGain;
        const float gatedR = r * gateGain;
        const float sendL = s.preSend ? l : gatedL;
        const float sendR = s.preSend ? r : gatedR;

        float revInL = sendL * revSend;
        float revInR = sendR * revSend;
        if (s.revPredelayMs > 1.f && ! preL.empty())
        {
            preL[(size_t) preWrite] = revInL;
            preR[(size_t) preWrite] = revInR;
            const int d = std::clamp ((int) (s.revPredelayMs * 0.001f * sr), 0, (int) preL.size() - 1);
            int ri = preWrite - d;
            if (ri < 0)
                ri += (int) preL.size();
            revInL = preL[(size_t) ri];
            revInR = preR[(size_t) ri];
            if (++preWrite >= (int) preL.size())
                preWrite = 0;
        }

        float rl = 0.f, rr = 0.f, dl = 0.f, dr = 0.f;
        if (s.routing == 1)
        {
            reverb.process (revInL, revInR, rl, rr, s.revDecay, s.revDamp, s.revWidth, sr);
            delay.process (rl, rr, dl, dr, s.delMode, timeMs, s.delFeedback, s.delHpf, s.delLpf, s.delPitch, sr);
            l = gatedL + dl * s.delReturn;
            r = gatedR + dr * s.delReturn;
        }
        else if (s.routing == 2)
        {
            delay.process (sendL * delSend, sendR * delSend, dl, dr, s.delMode, timeMs, s.delFeedback, s.delHpf, s.delLpf, s.delPitch, sr);
            reverb.process (dl, dr, rl, rr, s.revDecay, s.revDamp, s.revWidth, sr);
            l = gatedL + rl * s.revReturn;
            r = gatedR + rr * s.revReturn;
        }
        else
        {
            reverb.process (revInL, revInR, rl, rr, s.revDecay, s.revDamp, s.revWidth, sr);
            delay.process (sendL * delSend, sendR * delSend, dl, dr, s.delMode, timeMs, s.delFeedback, s.delHpf, s.delLpf, s.delPitch, sr);
            l = gatedL + rl * s.revReturn + dl * s.delReturn;
            r = gatedR + rr * s.revReturn + dr * s.delReturn;
        }

        float sc = 0.f;
        if (sideChannels > 0 && sideL != nullptr)
        {
            sc = std::abs (sideL[i]);
            if (sideChannels > 1 && sideR != nullptr)
                sc = std::max (sc, std::abs (sideR[i]));
        }
        sidePeak = std::max (sidePeak, sc);
        const float env = sideEnv.process (sc, sideA, sideRcoef);
        if (s.kickDepth > 0.001f && sideChannels > 0)
        {
            const float duck = 1.f - s.kickDepth * 0.3f * std::clamp ((env - 0.02f) * 8.f, 0.f, 1.f);
            l *= duck;
            r *= duck;
        }
        L[i] = sane (l);
        R[i] = sane (r);
        revMeter = std::max (revMeter, std::max (std::abs (rl), std::abs (rr)));
        delMeter = std::max (delMeter, std::max (std::abs (dl), std::abs (dr)));
        sampleCursor += 1.0;
    }

    meters.gr = runDyn ? dynamics.grDb : (s.magEnabled ? magnetic.vca.grDb : 0.f);
    meters.fluxVu = s.magEnabled ? magnetic.fluxVu : 0.f;
    meters.reverb = revMeter;
    meters.delay = delMeter;
    if (sidePeak > 0.0001f)
        sideHold = (int) (sampleRate * 0.5);
    else
        sideHold = std::max (0, sideHold - n);
    meters.sidechain = sideHold > 0 ? 1 : 0;
    meters.low = 0.f;
    meters.mid = 0.f;
    meters.high = 0.f;
}
}
