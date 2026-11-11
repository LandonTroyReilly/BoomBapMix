#pragma once

#include "../Filters/Biquad.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace bbm
{
// Original FDN reverb. Not a renamed juce::Reverb.
// Mode 6 (Reverse Bloom) is a causal rising envelope, not a true look-ahead reverse.
struct ReverbEngine
{
    static constexpr int kLines = 8;
    std::array<std::vector<float>, kLines> buf;
    std::array<int, kLines> write {};
    std::array<int, kLines> delay {};
    std::array<float, kLines> damp {};
    std::vector<float> early;
    int earlyWrite = 0;
    int mode = 0;
    int fade = 0;
    int fadeTotal = 1;
    float env = 0.f;
    float bloom = 0.f;
    bool blooming = false;
    Biquad hpfL, hpfR, lpfL, lpfR;
    double sampleRate = 48000.0;

    void prepare (double sr)
    {
        sampleRate = sr;
        const int n = (int) std::min (96000.0, sr * 0.2);
        for (auto& line : buf)
            line.assign ((size_t) n, 0.f);
        early.assign ((size_t) std::min (48000.0, sr * 0.12), 0.f);
        setMode (0, sr);
        hpfL.setHighpass (sr, 180.f, 0.707f);
        hpfR.setHighpass (sr, 180.f, 0.707f);
        lpfL.setLowpass (sr, 7000.f, 0.707f);
        lpfR.setLowpass (sr, 7000.f, 0.707f);
        reset();
    }

    void reset() noexcept
    {
        for (auto& line : buf)
            std::fill (line.begin(), line.end(), 0.f);
        std::fill (early.begin(), early.end(), 0.f);
        write.fill (0);
        damp.fill (0.f);
        earlyWrite = 0;
        env = 0.f;
        bloom = 0.f;
        blooming = false;
        fade = 0;
        hpfL.reset();
        hpfR.reset();
        lpfL.reset();
        lpfR.reset();
    }

    void setMode (int newMode, double sr)
    {
        if (newMode != mode)
        {
            mode = newMode;
            fadeTotal = std::max (1, (int) (0.02 * sr));
            fade = fadeTotal;
            for (auto& line : buf)
                std::fill (line.begin(), line.end(), 0.f);
            damp.fill (0.f);
        }

        const float scale = (float) sr / 48000.f;
        const float lengths[7][8] = {
            { 11, 13, 17, 19, 23, 29, 31, 37 },
            { 23, 29, 37, 43, 53, 61, 71, 79 },
            { 9, 11, 13, 17, 19, 23, 29, 31 },
            { 31, 37, 43, 53, 61, 71, 83, 97 },
            { 17, 19, 23, 29, 37, 41, 47, 53 },
            { 13, 19, 23, 29, 37, 43, 47, 59 },
            { 15, 21, 27, 33, 39, 45, 51, 57 }
        };
        const int m = std::clamp (newMode, 0, 6);
        const int cap = (int) buf[0].size() - 2;
        for (int i = 0; i < kLines; ++i)
            delay[i] = std::clamp ((int) (lengths[m][i] * scale), 4, cap);
    }

    void updateTone (double sr, float hpfHz, float lpfHz)
    {
        hpfL.setHighpass (sr, hpfHz, 0.707f);
        hpfR.setHighpass (sr, hpfHz, 0.707f);
        lpfL.setLowpass (sr, lpfHz, 0.707f);
        lpfR.setLowpass (sr, lpfHz, 0.707f);
    }

    void process (float inL, float inR, float& outL, float& outR, float decaySec, float dampAmount, float width, float sr) noexcept
    {
        const float in = 0.5f * (inL + inR);
        const int m = std::clamp (mode, 0, 6);
        const bool earlyOnly = m == 2;
        float tank = 0.f;

        if (! earlyOnly && ! buf[0].empty())
        {
            float taps[kLines];
            float sum = 0.f;
            const float rt = std::clamp (decaySec, 0.12f, 4.f);
            const float dampCoef = std::clamp (0.15f + dampAmount * 0.8f, 0.05f, 0.98f);
            if (m == 3)
                dampAmount = std::min (1.f, dampAmount + 0.35f);

            for (int i = 0; i < kLines; ++i)
            {
                auto& line = buf[(size_t) i];
                const int n = (int) line.size();
                int ri = write[(size_t) i] - delay[(size_t) i];
                if (ri < 0)
                    ri += n;
                const float x = line[(size_t) ri];
                damp[(size_t) i] += dampCoef * (x - damp[(size_t) i]);
                taps[i] = damp[(size_t) i];
                sum += taps[i];
            }

            sum *= 0.25f;
            const float excite = m == 5 ? std::tanh (in * 1.4f) : in;
            for (int i = 0; i < kLines; ++i)
            {
                const float delaySec = (float) delay[(size_t) i] / sr;
                float fb = std::pow (10.f, -3.f * delaySec / rt);
                fb = std::min (fb, 0.965f);
                if (m == 5)
                    fb = std::min (0.99f, fb + 0.03f);
                const float mixed = std::tanh (taps[i] - sum);
                auto& line = buf[(size_t) i];
                line[(size_t) write[(size_t) i]] = excite * 0.22f + mixed * fb;
                if (++write[(size_t) i] >= (int) line.size())
                    write[(size_t) i] = 0;
            }

            tank = (taps[0] + taps[2] + taps[4] + taps[6]) * 0.18f;
            if (m == 4)
            {
                const float trig = std::abs (in);
                const float c = trig > env ? 0.2f : 0.9992f;
                env = c * env + (1.f - c) * trig;
                const float gate = env > 0.02f ? 1.f : env / 0.02f;
                const float hold = std::clamp (decaySec / 4.f, 0.f, 1.f);
                tank *= std::clamp (gate * (0.35f + hold), 0.f, 1.f);
            }
            else if (m == 6)
            {
                if (std::abs (in) > 0.08f && bloom < 0.05f)
                    blooming = true;
                if (blooming)
                    bloom += 1.f / (sr * 0.18f);
                if (bloom >= 1.f)
                {
                    bloom = 1.f;
                    blooming = false;
                }
                if (! blooming)
                    bloom *= 0.9995f;
                tank *= bloom;
            }
        }

        float earlyL = 0.f;
        float earlyR = 0.f;
        if (! early.empty())
        {
            early[(size_t) earlyWrite] = in;
            const int n = (int) early.size();
            const int tapsMs[6] = { 7, 11, 17, 23, 31, 43 };
            const float gains[6] = { 0.42f, 0.34f, 0.26f, 0.2f, 0.15f, 0.11f };
            const float density = m == 2 ? 1.f : 0.45f;
            for (int i = 0; i < 6; ++i)
            {
                int d = (int) (tapsMs[i] * 0.001f * sr);
                d = std::clamp (d, 1, n - 1);
                int ri = earlyWrite - d;
                if (ri < 0)
                    ri += n;
                const float tap = early[(size_t) ri] * gains[i] * density;
                if ((i & 1) == 0)
                    earlyL += tap;
                else
                    earlyR += tap;
            }
            if (++earlyWrite >= n)
                earlyWrite = 0;
        }

        float wl = earlyL + tank;
        float wr = earlyR + tank * (0.75f + 0.25f * std::clamp (width, 0.f, 1.f));
        if (width < 0.15f)
        {
            const float mid = 0.5f * (wl + wr);
            wl = wr = mid;
        }

        wl = lpfL.process (hpfL.process (wl));
        wr = lpfR.process (hpfR.process (wr));

        if (fade > 0)
        {
            const float g = 1.f - (float) fade / (float) fadeTotal;
            wl *= g;
            wr *= g;
            --fade;
        }

        outL = wl;
        outR = wr;
    }
};
}
