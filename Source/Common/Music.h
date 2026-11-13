#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace boom
{
inline float dbToGain (float db) noexcept
{
    return std::pow (10.f, db * 0.05f);
}

inline int wrapPc (int pc) noexcept
{
    int v = pc % 12;
    return v < 0 ? v + 12 : v;
}

inline float midiToHz (float note) noexcept
{
    return 440.f * std::pow (2.f, (note - 69.f) / 12.f);
}

inline float hzToMidi (float hz) noexcept
{
    if (! (hz > 1.f))
        return 0.f;
    return 69.f + 12.f * std::log2 (hz / 440.f);
}

inline const char* pitchName (int pc) noexcept
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[wrapPc (pc)];
}

struct Rng
{
    uint32_t state = 1;

    explicit Rng (uint32_t seed) noexcept : state (seed == 0 ? 1u : seed) {}

    uint32_t next() noexcept
    {
        state = state * 1664525u + 1013904223u;
        return state;
    }

    float uni() noexcept
    {
        return (float) ((next() >> 8) & 0x00ffffffu) / 16777216.f;
    }
};

inline float white (uint32_t& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    if (state == 0)
        state = 1u;
    return ((int) (state & 65535u) - 32768) / 32768.f;
}

struct Pitch
{
    float hz = 0.f;
    float confidence = 0.f;
};

inline Pitch estimateYin (const float* x, int n, double sr) noexcept
{
    Pitch est;
    if (x == nullptr || sr < 8000.0 || n < 128)
        return est;
    const int minTau = std::max (2, (int) std::floor (sr / 1000.0));
    const int maxTau = std::min (n / 2, std::max (minTau + 2, (int) std::floor (sr / 40.0)));
    const int window = std::min (n - maxTau - 1, std::max (maxTau, (int) std::lround (sr * 0.040)));
    if (window < 32)
        return est;

    int best = -1;
    float bestCmnd = 1.f;
    double running = 0.0;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        double sum = 0.0;
        for (int j = 0; j < window; ++j)
        {
            const double d = (double) x[j] - (double) x[j + tau];
            sum += d * d;
        }
        running += sum;
        if (tau < minTau)
            continue;
        const float cmnd = running > 0.0 ? (float) (sum * (double) tau / running) : 1.f;
        if (cmnd < 0.15f)
        {
            best = tau;
            bestCmnd = cmnd;
            break;
        }
        if (cmnd < bestCmnd)
        {
            bestCmnd = cmnd;
            best = tau;
        }
    }
    if (best < minTau || bestCmnd > 0.45f)
        return est;

    float tau = (float) best;
    if (best > minTau && best < maxTau)
    {
        double y0 = 0, y1 = 0, y2 = 0;
        auto diffAt = [&] (int t)
        {
            double sum = 0.0;
            for (int j = 0; j < window; ++j)
            {
                const double d = (double) x[j] - (double) x[j + t];
                sum += d * d;
            }
            return sum;
        };
        y0 = diffAt (best - 1);
        y1 = diffAt (best);
        y2 = diffAt (best + 1);
        const double denom = y0 - 2.0 * y1 + y2;
        if (std::abs (denom) > 1.0e-12)
            tau = (float) (best + 0.5 * (y0 - y2) / denom);
    }
    est.hz = (float) (sr / (double) std::max (1.f, tau));
    est.confidence = std::clamp (1.f - bestCmnd, 0.f, 1.f);
    return est;
}

struct KeyGuess
{
    int pitchClass = 0;
    float confidence = 0.f;
};

inline KeyGuess estimateKey (const float* x, int n, double sr)
{
    KeyGuess key;
    if (x == nullptr || n < 256)
        return key;
    int hist[12] = {};
    const int hop = std::max (256, (int) std::lround (sr * 0.020));
    int frames = 0;
    for (int pos = 0; pos + hop * 2 < n; pos += hop)
    {
        const auto pitch = estimateYin (x + pos, std::min (hop * 4, n - pos), sr);
        if (pitch.hz < 40.f || pitch.confidence < 0.2f)
            continue;
        ++hist[wrapPc ((int) std::lround (hzToMidi (pitch.hz)))];
        ++frames;
    }
    if (frames == 0)
        return key;
    int best = 0;
    for (int i = 1; i < 12; ++i)
        if (hist[i] > hist[best])
            best = i;
    key.pitchClass = best;
    key.confidence = (float) hist[best] / (float) frames;
    return key;
}

inline int semitoneDistance (int a, int b) noexcept
{
    const int d = std::abs (wrapPc (a) - wrapPc (b));
    return std::min (d, 12 - d);
}

inline float tempoRatio (float queryBpm, float candBpm) noexcept
{
    if (queryBpm < 40.f || candBpm < 40.f)
        return 1.f;
    float best = 10.f;
    const float scales[] = { 0.5f, 1.f, 2.f };
    for (float scale : scales)
    {
        const float ratio = (candBpm * scale) / queryBpm;
        best = std::min (best, std::abs (std::log2 (std::max (0.25f, ratio))));
    }
    return best;
}

inline float matchScore (int queryPc, int candPc, float queryBpm, float candBpm) noexcept
{
    const float harmonic = 1.f - (float) semitoneDistance (queryPc, candPc) / 6.f;
    const float tempo = std::clamp (1.f - tempoRatio (queryBpm, candBpm) / 0.5f, 0.f, 1.f);
    return std::clamp (0.65f * harmonic + 0.35f * tempo, 0.f, 1.f);
}

inline float sineMag (const float* x, int n, float freq, float sr) noexcept
{
    if (x == nullptr || n <= 8 || freq < 1.f)
        return 0.f;
    double re = 0.0;
    double im = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double phase = 6.283185307179586 * (double) freq * (double) i / (double) sr;
        re += (double) x[i] * std::cos (phase);
        im += (double) x[i] * std::sin (phase);
    }
    return (float) (2.0 * std::sqrt (re * re + im * im) / (double) n);
}

struct PartialFit
{
    float rootHz = 0.f;
    float partial[8] {};
    float confidence = 0.f;
};

inline PartialFit fitHarmonics (const float* x, int n, double sr)
{
    PartialFit fit;
    const auto pitch = estimateYin (x, n, sr);
    fit.rootHz = pitch.hz;
    fit.confidence = pitch.confidence;
    if (pitch.hz < 40.f)
        return fit;
    const int use = std::min (n, (int) std::lround (sr * 0.25));
    for (int k = 1; k <= 8; ++k)
    {
        const float freq = pitch.hz * (float) k;
        if (freq > (float) sr * 0.45f)
            break;
        fit.partial[k - 1] = sineMag (x, use, freq, (float) sr);
    }
    const float fund = std::max (fit.partial[0], 1.0e-6f);
    for (float& p : fit.partial)
        p /= fund;
    return fit;
}
}
