#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace bbm
{
// Six delay modes sharing one write buffer. Feedback is filtered inside the loop and hard-capped.
struct DelayEngine
{
    std::vector<float> bufL, bufR;
    int write = 0;
    int size = 0;
    float lpL = 0.f, lpR = 0.f, hpL = 0.f, hpR = 0.f;
    float timeSamps = 1000.f;
    float mod = 0.f;
    bool holdPitch = false;
    float pitchHold = 0.f;

    void prepare (double sampleRate)
    {
        size = std::max (16, (int) (sampleRate * 2.5));
        bufL.assign ((size_t) size, 0.f);
        bufR.assign ((size_t) size, 0.f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        write = 0;
        lpL = lpR = hpL = hpR = 0.f;
        timeSamps = 1000.f;
        mod = 0.f;
        holdPitch = false;
        pitchHold = 0.f;
    }

    static float divisionMs (int division, double bpm) noexcept
    {
        const double beat = 60000.0 / std::max (20.0, bpm);
        switch (division)
        {
            case 0: return (float) (beat * 0.25);
            case 1: return (float) (beat * 0.5);
            case 2: return (float) (beat * 0.75);
            case 4: return (float) (beat * 2.0);
            default: return (float) beat;
        }
    }

    void process (float inL, float inR, float& outL, float& outR,
                  int mode, float timeMs, float feedback, float hpfHz, float lpfHz,
                  float pitch, float sr) noexcept
    {
        if (size < 8)
        {
            outL = outR = 0.f;
            return;
        }

        float target = std::clamp (timeMs, 1.f, 2000.f) * 0.001f * sr;
        if (mode == 3)
            target = std::clamp (target, 60.f * 0.001f * sr, 145.f * 0.001f * sr);
        timeSamps += (target - timeSamps) * 0.0025f;

        mod += (mode == 0 ? 0.35f : 0.05f) / sr;
        if (mod > 6.2831853f)
            mod -= 6.2831853f;
        const float wobble = (mode == 0 || mode == 1) ? std::sin (mod) * (0.0015f * sr) : 0.f;
        const float delayMain = std::clamp (timeSamps + wobble, 2.f, (float) size - 4.f);

        auto readAt = [&] (const std::vector<float>& buf, float delaySamples)
        {
            float d = std::clamp (delaySamples, 2.f, (float) size - 3.f);
            float pos = (float) write - d;
            while (pos < 0.f)
                pos += (float) size;
            const int i0 = (int) pos;
            const int i1 = (i0 + 1) % size;
            const float frac = pos - (float) i0;
            return buf[(size_t) i0] * (1.f - frac) + buf[(size_t) i1] * frac;
        };

        float rL = readAt (bufL, delayMain);
        float rR = readAt (bufR, delayMain);
        if (mode == 1)
        {
            rL = 0.5f * rL + 0.3f * readAt (bufL, delayMain * 0.66f) + 0.2f * readAt (bufL, delayMain * 0.5f);
            rR = 0.5f * rR + 0.3f * readAt (bufR, delayMain * 0.66f) + 0.2f * readAt (bufR, delayMain * 0.5f);
        }
        else if (mode == 4)
        {
            const float crossL = rL;
            rL = rR;
            rR = crossL;
        }

        const float lpCoef = std::clamp (lpfHz / sr, 0.01f, 0.45f);
        const float hpCoef = std::clamp (hpfHz / sr, 0.0005f, 0.2f);
        auto tone = [&] (float x, float& lp, float& hp)
        {
            lp += lpCoef * (x - lp);
            const float hpIn = lp - hp;
            hp += hpCoef * hpIn;
            return lp - hp;
        };

        float fb = std::clamp (feedback, 0.f, mode == 5 ? 0.92f : 0.85f);
        float loopL = tone (rL, lpL, hpL);
        float loopR = tone (rR, lpR, hpR);

        if (pitch > 0.001f)
        {
            if (! holdPitch)
            {
                pitchHold = loopL;
                holdPitch = true;
            }
            else
            {
                holdPitch = false;
            }
            const float oct = pitchHold;
            loopL = loopL * (1.f - pitch) + oct * pitch;
            loopR = loopR * (1.f - pitch) + oct * pitch;
        }

        if (mode == 0 || mode == 1 || mode == 5)
        {
            const float sat = mode == 5 ? 1.6f : 1.15f;
            loopL = std::tanh (loopL * sat);
            loopR = std::tanh (loopR * sat);
        }
        else if (mode == 2)
        {
            const float steps = 2048.f;
            loopL = std::round (loopL * steps) / steps;
            loopR = std::round (loopR * steps) / steps;
        }

        const float energy = std::max (std::abs (loopL), std::abs (loopR));
        if (energy > 1.25f)
            fb *= 0.85f;

        if (mode == 4)
        {
            bufL[(size_t) write] = inL + loopR * fb;
            bufR[(size_t) write] = inR + loopL * fb;
        }
        else
        {
            bufL[(size_t) write] = inL + loopL * fb;
            bufR[(size_t) write] = inR + loopR * fb;
        }

        if (++write >= size)
            write = 0;

        outL = rL;
        outR = rR;
    }
};
}
