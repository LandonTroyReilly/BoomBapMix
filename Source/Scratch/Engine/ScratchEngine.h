#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace bbs
{
enum class Gesture
{
    baby = 0,
    forward,
    chirp,
    transform,
    stab,
    play
};

struct GestureSpec
{
    Gesture type = Gesture::baby;
    double travelSamples = 1000.0;
    double durationSamples = 1000.0;
};

struct Eval
{
    double position = 0.0;
    double speed = 0.0;
    float fader = 1.f;
};

inline float hermiteAt (const float* x, int n, double pos) noexcept
{
    if (x == nullptr || n < 4 || pos < 1.0 || pos >= (double) n - 2.0)
        return 0.f;
    const int i = (int) std::floor (pos);
    const float t = (float) (pos - (double) i);
    const float ym1 = x[i - 1];
    const float y0 = x[i];
    const float y1 = x[i + 1];
    const float y2 = x[i + 2];
    const float c0 = y0;
    const float c1 = 0.5f * (y1 - ym1);
    const float c2 = ym1 - 2.5f * y0 + 2.f * y1 - 0.5f * y2;
    const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

inline double smoothstep (double s) noexcept
{
    s = std::clamp (s, 0.0, 1.0);
    return s * s * (3.0 - 2.0 * s);
}

inline Eval evaluate (const GestureSpec& spec, double timeSamples) noexcept
{
    Eval out;
    const double duration = std::max (1.0, spec.durationSamples);
    const double travel = std::max (0.0, spec.travelSamples);
    const double u = std::clamp (timeSamples / duration, 0.0, 1.0);
    const double turn = 0.42;

    auto pushPull = [&] (double& dPosDu)
    {
        if (u <= turn)
        {
            const double s = u / turn;
            const double shaped = 1.0 - std::pow (1.0 - s, 2.4);
            out.position = travel * shaped;
            dPosDu = travel * (2.4 * std::pow (1.0 - s, 1.4) / turn);
        }
        else
        {
            const double s = (u - turn) / (1.0 - turn);
            const double step = smoothstep (s);
            const double shaped = std::pow (step, 0.75);
            out.position = travel * (1.0 - shaped);
            const double dStep = 6.0 * s * (1.0 - s);
            const double dShaped = shaped <= 1.0e-8 ? 0.0 : 0.75 * std::pow (step, -0.25) * dStep;
            dPosDu = travel * (-dShaped) / (1.0 - turn);
        }
    };

    double dPosDu = 0.0;
    switch (spec.type)
    {
        case Gesture::forward:
        case Gesture::stab:
        case Gesture::baby:
        case Gesture::chirp:
            pushPull (dPosDu);
            break;
        case Gesture::transform:
        {
            const double shaped = 1.0 - std::pow (1.0 - u, 1.4);
            out.position = travel * shaped;
            dPosDu = travel * 1.4 * std::pow (1.0 - u, 0.4);
            break;
        }
        case Gesture::play:
            out.position = std::min (travel, timeSamples);
            dPosDu = timeSamples < travel ? duration : 0.0;
            break;
    }

    out.speed = std::clamp (dPosDu / duration, -8.0, 8.0);
    if (spec.type == Gesture::play)
        out.speed = timeSamples < travel ? 1.0 : 0.0;

    switch (spec.type)
    {
        case Gesture::baby:
        case Gesture::play:
            out.fader = 1.f;
            break;
        case Gesture::forward:
            out.fader = u < turn ? 1.f : 0.f;
            break;
        case Gesture::stab:
            out.fader = u < 0.16 ? 1.f : 0.f;
            break;
        case Gesture::chirp:
            out.fader = (u < 0.34 || u > 0.78) ? 1.f : 0.f;
            break;
        case Gesture::transform:
        {
            const double cycle = std::fmod (u * 4.0, 1.0);
            out.fader = cycle < 0.35 ? 1.f : 0.f;
            break;
        }
    }
    return out;
}

struct Rendered
{
    std::vector<float> audio;
    std::vector<float> position;
    std::vector<float> speed;
    std::vector<float> fader;
};

inline Rendered renderGesture (const float* source, int sourceN, int cue, const GestureSpec& spec,
                               int rampSamples)
{
    const int n = std::max (1, (int) std::lround (spec.durationSamples));
    Rendered out;
    out.audio.resize ((size_t) n);
    out.position.resize ((size_t) n);
    out.speed.resize ((size_t) n);
    out.fader.resize ((size_t) n);
    const float step = 1.f / (float) std::max (1, rampSamples);
    float fader = -1.f;
    float low = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const auto e = evaluate (spec, (double) i);
        if (fader < 0.f)
            fader = e.fader;
        else
            fader += std::clamp (e.fader - fader, -step, step);
        const double pos = (double) cue + e.position;
        float sample = 0.f;
        if (std::abs (e.speed) >= 1.0e-3)
            sample = hermiteAt (source, sourceN, pos) * fader;
        if (std::abs (e.speed) > 4.0)
        {
            low += 0.35f * (sample - low);
            sample = low;
        }
        else
            low = sample;
        out.audio[(size_t) i] = sample;
        out.position[(size_t) i] = (float) e.position;
        out.speed[(size_t) i] = (float) e.speed;
        out.fader[(size_t) i] = fader;
    }
    return out;
}

inline std::vector<float> renderConstant (const float* source, int sourceN, int cue, double speed, int n)
{
    std::vector<float> out ((size_t) std::max (0, n), 0.f);
    double pos = (double) cue;
    for (int i = 0; i < n; ++i)
    {
        if (std::abs (speed) >= 1.0e-3)
            out[(size_t) i] = hermiteAt (source, sourceN, pos);
        pos += speed;
    }
    return out;
}

struct Burst
{
    int start = 0;
    int end = 0;
    int onset = 0;
    int vowel = 0;
};

inline std::vector<Burst> findBursts (const float* x, int n, double sr)
{
    std::vector<Burst> bursts;
    if (x == nullptr || n < 8 || sr < 1000.0)
        return bursts;

    const int hop = std::max (1, (int) std::lround (sr * 0.005));
    const int win = hop * 2;
    std::vector<float> energy;
    std::vector<float> flux;
    float prev = 0.f;
    float maxE = 0.f;
    float maxF = 0.f;
    for (int i = 0; i + win <= n; i += hop)
    {
        double e = 0.0;
        for (int k = 0; k < win; ++k)
            e += (double) x[i + k] * x[i + k];
        const float frame = (float) (e / (double) win);
        const float f = std::max (0.f, frame - prev);
        prev = frame;
        energy.push_back (frame);
        flux.push_back (f);
        maxE = std::max (maxE, frame);
        maxF = std::max (maxF, f);
    }
    if (energy.empty() || maxE < 1.0e-8f)
        return bursts;

    const float eGate = maxE * 0.18f;
    const float fGate = maxF * 0.22f;
    const int merge = std::max (1, (int) std::lround (0.040 * sr / (double) hop));
    const int minFrames = std::max (1, (int) std::lround (0.020 * sr / (double) hop));
    int open = -1;
    int last = -1;
    auto close = [&] (int frameEnd)
    {
        if (open < 0)
            return;
        if (frameEnd - open >= minFrames)
        {
            Burst b;
            b.start = open * hop;
            b.end = std::min (n, frameEnd * hop + win);
            b.onset = b.start;
            b.vowel = b.start;
            bursts.push_back (b);
        }
        open = -1;
    };
    for (int i = 0; i < (int) energy.size(); ++i)
    {
        const bool hot = energy[(size_t) i] >= eGate || flux[(size_t) i] >= fGate;
        if (hot)
        {
            if (open < 0 || i - last > merge)
            {
                close (last + 1);
                open = i;
            }
            last = i;
        }
    }
    close (last + 1);

    const int pre = (int) std::lround (0.040 * sr);
    const int post = (int) std::lround (0.080 * sr);
    for (int i = 0; i < (int) bursts.size(); ++i)
    {
        auto& b = bursts[(size_t) i];
        const int leftLimit = i == 0 ? 0 : (bursts[(size_t) i - 1].end + b.start) / 2;
        const int rightLimit = i + 1 == (int) bursts.size() ? n : (b.end + bursts[(size_t) i + 1].start) / 2;
        b.start = std::max (leftLimit, b.start - pre);
        b.end = std::min (rightLimit, std::min (n, b.end + post));
        float peak = 0.f;
        for (int s = b.start; s < b.end; ++s)
        {
            const float a = std::abs (x[s]);
            if (a > peak)
            {
                peak = a;
                b.vowel = s;
            }
        }
        b.onset = b.start;
        for (int s = b.start; s < b.end; ++s)
        {
            if (std::abs (x[s]) > peak * 0.45f)
            {
                b.onset = s;
                break;
            }
        }
    }
    return bursts;
}

struct PitchEstimate
{
    float hz = 0.f;
    float confidence = 0.f;
    bool voiced = false;
};

inline PitchEstimate estimateYin (const float* x, int n, double sr)
{
    PitchEstimate est;
    if (x == nullptr || sr < 1000.0 || n < 64)
        return est;
    const int minTau = std::max (2, (int) std::floor (sr / 1000.0));
    const int maxTau = std::max (minTau + 2, (int) std::floor (sr / 40.0));
    const int window = std::min (n - maxTau - 1, std::max (maxTau, (int) std::lround (sr * 0.040)));
    if (window < 32)
        return est;

    std::vector<double> diff ((size_t) maxTau + 1, 0.0);
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        double sum = 0.0;
        for (int j = 0; j < window; ++j)
        {
            const double d = (double) x[j] - (double) x[j + tau];
            sum += d * d;
        }
        diff[(size_t) tau] = sum;
    }

    std::vector<double> cmnd ((size_t) maxTau + 1, 1.0);
    double running = 0.0;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        running += diff[(size_t) tau];
        cmnd[(size_t) tau] = running > 0.0 ? diff[(size_t) tau] * (double) tau / running : 1.0;
    }

    const double threshold = 0.15;
    int tau = -1;
    for (int t = minTau; t < maxTau; ++t)
    {
        if (cmnd[(size_t) t] < threshold)
        {
            while (t + 1 < maxTau && cmnd[(size_t) t + 1] < cmnd[(size_t) t])
                ++t;
            tau = t;
            break;
        }
    }
    if (tau < 0)
    {
        double best = 1.0;
        for (int t = minTau; t < maxTau; ++t)
        {
            if (cmnd[(size_t) t] < best)
            {
                best = cmnd[(size_t) t];
                tau = t;
            }
        }
        if (best > 0.35)
            return est;
    }

    double better = (double) tau;
    if (tau > minTau && tau + 1 <= maxTau)
    {
        const double s0 = cmnd[(size_t) tau - 1];
        const double s1 = cmnd[(size_t) tau];
        const double s2 = cmnd[(size_t) tau + 1];
        const double denom = 2.0 * (2.0 * s1 - s2 - s0);
        if (std::abs (denom) > 1.0e-12)
            better += (s2 - s0) / denom;
    }
    if (better < 1.0)
        return est;
    est.hz = (float) (sr / better);
    est.confidence = (float) (1.0 - cmnd[(size_t) tau]);
    est.voiced = est.confidence > 0.5f && est.hz > 40.f && est.hz < 1000.f;
    return est;
}

inline std::vector<float> shiftByRatio (const float* in, int n, double ratio)
{
    ratio = std::clamp (ratio, 0.25, 4.0);
    const int m = std::max (1, (int) std::lround ((double) std::max (0, n) / ratio));
    std::vector<float> out ((size_t) m, 0.f);
    for (int i = 0; i < m; ++i)
        out[(size_t) i] = hermiteAt (in, n, (double) i * ratio);
    return out;
}

inline int zeroCrossings (const std::vector<float>& x, int start, int end)
{
    int count = 0;
    start = std::max (1, start);
    end = std::min (end, (int) x.size());
    for (int i = start; i < end; ++i)
        if ((x[(size_t) i - 1] <= 0.f && x[(size_t) i] > 0.f) || (x[(size_t) i - 1] >= 0.f && x[(size_t) i] < 0.f))
            ++count;
    return count;
}
}
