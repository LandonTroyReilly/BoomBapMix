#pragma once

#include "../Filters/Biquad.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace bbm
{
struct WowFlutter
{
    std::vector<float> bufL, bufR;
    int write = 0;
    int size = 0;
    float wowPhase = 0.f;
    float flutterPhase = 0.f;

    void prepare (double sampleRate)
    {
        size = std::max (32, (int) (sampleRate * 0.05));
        bufL.assign ((size_t) size, 0.f);
        bufR.assign ((size_t) size, 0.f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        write = 0;
    }

    void process (float& l, float& r, float wow, float flutter, float sr) noexcept
    {
        if (size < 8 || (wow < 1.0e-4f && flutter < 1.0e-4f))
            return;

        bufL[(size_t) write] = l;
        bufR[(size_t) write] = r;
        wowPhase += 6.2831853f * (0.35f + wow) / sr;
        flutterPhase += 6.2831853f * (5.5f + flutter * 4.f) / sr;
        if (wowPhase > 6.2831853f)
            wowPhase -= 6.2831853f;
        if (flutterPhase > 6.2831853f)
            flutterPhase -= 6.2831853f;

        const float base = 0.012f * sr;
        const float mod = wow * 0.004f * sr * std::sin (wowPhase) + flutter * 0.0008f * sr * std::sin (flutterPhase);
        float d = std::clamp (base + mod, 2.f, (float) size - 3.f);
        float pos = (float) write - d;
        while (pos < 0.f)
            pos += (float) size;
        const int i0 = (int) pos % size;
        const int i1 = (i0 + 1) % size;
        const float frac = pos - std::floor (pos);
        auto tap = [&] (const std::vector<float>& buf)
        {
            return buf[(size_t) i0] * (1.f - frac) + buf[(size_t) i1] * frac;
        };
        const float wetL = tap (bufL);
        const float wetR = tap (bufR);
        const float m = std::clamp (std::max (wow, flutter), 0.f, 1.f);
        l = l * (1.f - m) + wetL * m;
        r = r * (1.f - m) + wetR * m;
        if (++write >= size)
            write = 0;
    }
};

struct VinylNoise
{
    uint32_t state = 0xB00B1E5u;
    float hiss = 0.f;
    float crack = 0.f;
    Biquad dust;

    void prepare (double sampleRate)
    {
        dust.setBandpass (sampleRate, 1800.f, 0.7f);
        reset();
    }

    void reset() noexcept
    {
        state = 0xB00B1E5u;
        hiss = 0.f;
        crack = 0.f;
        dust.reset();
    }

    float next (float amount) noexcept
    {
        if (amount <= 1.0e-5f)
            return 0.f;

        state = state * 1664525u + 1013904223u;
        const float white = ((state >> 8) & 0x00FFFFFFu) / 16777215.f * 2.f - 1.f;
        hiss = hiss * 0.97f + white * 0.03f;
        if ((state & 0xFFFFu) < (uint32_t) (amount * 90.f))
            crack = white * amount;
        crack *= 0.94f;
        return dust.process (hiss * 0.25f + crack) * amount * 0.35f;
    }
};

struct Chorus
{
    std::vector<float> bufL, bufR;
    int write = 0;
    int size = 0;
    float phase = 0.f;

    void prepare (double sampleRate)
    {
        size = std::max (32, (int) (sampleRate * 0.05));
        bufL.assign ((size_t) size, 0.f);
        bufR.assign ((size_t) size, 0.f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        write = 0;
        phase = 0.f;
    }

    void process (float& l, float& r, float rateHz, float depth, float mix, float sr) noexcept
    {
        if (mix <= 1.0e-5f || size < 8)
            return;

        bufL[(size_t) write] = l;
        bufR[(size_t) write] = r;
        phase += 6.2831853f * std::clamp (rateHz, 0.05f, 5.f) / sr;
        if (phase > 6.2831853f)
            phase -= 6.2831853f;
        const float d = (0.014f + 0.006f * std::clamp (depth, 0.f, 1.f) * std::sin (phase)) * sr;
        auto tap = [&] (const std::vector<float>& buf)
        {
            float pos = (float) write - std::clamp (d, 2.f, (float) size - 3.f);
            while (pos < 0.f)
                pos += (float) size;
            const int i0 = (int) pos % size;
            const int i1 = (i0 + 1) % size;
            const float frac = pos - std::floor (pos);
            return buf[(size_t) i0] * (1.f - frac) + buf[(size_t) i1] * frac;
        };
        const float m = std::clamp (mix, 0.f, 1.f);
        l = l * (1.f - m) + tap (bufL) * m;
        r = r * (1.f - m) + tap (bufR) * m;
        if (++write >= size)
            write = 0;
    }
};

struct Phaser
{
    struct Stage
    {
        float a = 0.5f;
        float z = 0.f;
        float process (float x) noexcept
        {
            const float y = -a * x + z;
            z = x + a * y;
            return y;
        }
        void reset() noexcept { z = 0.f; }
    };

    Stage l[4], r[4];
    float phase = 0.f;

    void reset() noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            l[i].reset();
            r[i].reset();
        }
        phase = 0.f;
    }

    void process (float& xL, float& xR, float rateHz, float depth, float mix, float sr) noexcept
    {
        if (mix <= 1.0e-5f)
            return;

        phase += 6.2831853f * std::clamp (rateHz, 0.02f, 2.f) / sr;
        if (phase > 6.2831853f)
            phase -= 6.2831853f;
        const float a = 0.2f + 0.65f * (0.5f + 0.5f * std::sin (phase)) * std::clamp (depth, 0.f, 1.f);
        float yL = xL;
        float yR = xR;
        for (int i = 0; i < 4; ++i)
        {
            l[i].a = a;
            r[i].a = a;
            yL = l[i].process (yL);
            yR = r[i].process (yR);
        }
        const float m = std::clamp (mix, 0.f, 1.f);
        xL = xL * (1.f - m) + (0.5f * xL + 0.5f * yL) * m;
        xR = xR * (1.f - m) + (0.5f * xR + 0.5f * yR) * m;
    }
};

struct DcBlock
{
    float x1 = 0.f, y1 = 0.f;
    void reset() noexcept { x1 = y1 = 0.f; }
    inline float process (float x) noexcept
    {
        const float y = x - x1 + 0.995f * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

struct StereoDelayLine
{
    std::vector<float> l, r;
    int write = 0;
    int size = 0;
    int delay = 0;

    void prepare (int maxDelay)
    {
        size = std::max (8, maxDelay + 8);
        l.assign ((size_t) size, 0.f);
        r.assign ((size_t) size, 0.f);
        write = 0;
        delay = 0;
    }

    void clear() noexcept
    {
        std::fill (l.begin(), l.end(), 0.f);
        std::fill (r.begin(), r.end(), 0.f);
        write = 0;
    }

    void setDelay (int samples) noexcept
    {
        delay = std::clamp (samples, 0, size - 2);
    }

    void process (float& x, float& y) noexcept
    {
        if (size < 2)
            return;
        l[(size_t) write] = x;
        r[(size_t) write] = y;
        int ri = write - delay;
        if (ri < 0)
            ri += size;
        x = l[(size_t) ri];
        y = r[(size_t) ri];
        if (++write >= size)
            write = 0;
    }
};
}
