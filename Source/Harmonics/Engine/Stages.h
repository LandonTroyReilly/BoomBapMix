#pragma once

#include "DSP/Filters/Biquad.h"

#include <algorithm>
#include <cmath>

namespace bbh
{
inline float dbToGain (float db) noexcept
{
    return std::pow (10.f, db * 0.05f);
}

inline float finish (float x) noexcept
{
    return std::isfinite (x) ? std::clamp (x, -2.5f, 2.5f) : 0.f;
}

struct SlotRead
{
    int type = 0;
    int variant = 0;
    int bass = 0;
    int focus = 0;
    int stereo = 0;
    float driveDb = 0.5f;
    float mix = 100.f;
    float trimDb = 0.f;
    float context = 0.5f;
    float hz = 80.f;
    float top = 0.f;
    bool bypass = false;

    bool audible() const noexcept
    {
        return ! bypass && type != 0 && mix > 0.05f;
    }
};

struct ChannelState
{
    float mem = 0.f;
    float dcX = 0.f;
    float dcY = 0.f;
    float flux = 0.f;
    float prev = 0.f;
    bbm::Biquad focus;
    bbm::Biquad lpA, lpB, hpA, hpB;
    bbm::Biquad pre, post, shelf;

    void reset() noexcept
    {
        mem = dcX = dcY = flux = prev = 0.f;
        focus.reset();
        lpA.reset(); lpB.reset(); hpA.reset(); hpB.reset();
        pre.reset(); post.reset(); shelf.reset();
    }
};

struct SlotState
{
    ChannelState ch[2];
    float driveSm = 1.f;
    float mixSm = 1.f;
    float trimSm = 1.f;
    float posE[2] {};
    float negE[2] {};
    float inPeak = 0.f;
    float outPeak = 0.f;
    int lastType = -1;

    void reset() noexcept
    {
        ch[0].reset();
        ch[1].reset();
        posE[0] = posE[1] = negE[0] = negE[1] = 0.f;
        inPeak = outPeak = 0.f;
        lastType = -1;
    }

    float evenGuide() const noexcept
    {
        const float pos = posE[0] + posE[1];
        const float neg = negE[0] + negE[1];
        const float sum = pos + neg;
        if (sum < 1.0e-10f)
            return 0.f;
        return std::abs (pos - neg) / sum;
    }
};

inline float dcBlock (float y, ChannelState& st, float sr) noexcept
{
    const float a = std::exp (-2.f * 3.14159265f * 12.f / std::max (1000.f, sr));
    const float out = y - st.dcX + a * st.dcY;
    st.dcX = y;
    st.dcY = out;
    return out;
}

inline float clipSample (float x, int variant, float drive, float context) noexcept
{
    const float amount = 0.65f + 0.7f * std::clamp (context, 0.f, 1.f);
    const float v = x * drive * amount;
    if (variant == 1)
    {
        const float ceiling = 0.62f - 0.44f * std::clamp (context, 0.f, 1.f);
        return std::clamp (v, -ceiling, ceiling);
    }
    if (variant >= 2)
    {
        const float limited = std::clamp (v, -8.f, 8.f);
        float y = std::fmod (std::abs (limited), 2.f);
        if (y > 1.f)
            y = 2.f - y;
        return std::copysign (y, limited);
    }
    return std::tanh (v);
}

inline float diodeSample (float x, int variant, float drive, float context, ChannelState& st, float sr) noexcept
{
    const float follow = (0.04f + 0.22f * std::clamp (context, 0.f, 1.f)) * (48000.f / std::max (1000.f, sr));
    st.mem += (x - st.mem) * std::clamp (follow, 0.001f, 0.45f);
    const float v = (x + 0.18f * st.mem) * drive * 1.7f;
    float y;
    if (variant <= 0)
        y = v / (1.f + std::abs (v));
    else if (v >= 0.f)
        y = v / (1.f + 0.85f * v);
    else
        y = v / (1.f + 2.4f * (-v));
    return dcBlock (y * 1.25f, st, sr);
}

inline float transformerSample (float x, int variant, float drive, float context, ChannelState& st, float sr) noexcept
{
    constexpr float k = 500.f;
    constexpr float cutoff = 20.f;
    const float bias = (std::clamp (context, 0.f, 1.f) - 0.5f) * 0.08f;
    const float v = x * drive + bias;
    st.flux += (k * v - cutoff * st.flux) / sr;
    st.flux = std::clamp (st.flux, -8.f, 8.f);
    const float knee = variant <= 0 ? 1.6f : 0.35f;
    const float n = st.flux / knee;
    const float shaped = knee * n / (1.f + std::abs (n));
    const float out = (shaped - st.prev) * (sr / k);
    st.prev = shaped;
    return out;
}

inline void updateTape (ChannelState& st, int variant, float sr) noexcept
{
    const float preDb = variant == 1 ? 2.5f : variant >= 2 ? 6.5f : 4.5f;
    const float postDb = variant == 1 ? -1.5f : variant >= 2 ? -8.f : -4.2f;
    st.pre.setHighShelf (sr, 8000.f, 0.7f, preDb);
    st.post.setHighShelf (sr, 8000.f, 0.7f, postDb);
}

inline float tapeSample (float x, float drive, ChannelState& st) noexcept
{
    return st.post.process (std::tanh (st.pre.process (x) * drive * 1.15f));
}

inline float triodeSample (float x, int variant, float drive, float context, ChannelState& st, float sr) noexcept
{
    const float starved = variant <= 0 ? 1.f : 1.7f;
    const float v = x * drive * 1.15f * starved;
    const float follow = 35.f / std::max (1000.f, sr);
    st.mem += (v - st.mem) * std::clamp (follow, 0.0002f, 0.2f);
    const float bias = (std::clamp (context, 0.f, 1.f) - 0.35f) * 0.25f;
    const float u = v + 0.45f * st.mem + bias;
    const float bent = u + (variant <= 0 ? 0.22f : 0.38f) * u * std::abs (u);
    return dcBlock (std::tanh (bent), st, sr);
}

inline float transistorSample (float x, int variant, float drive, float context) noexcept
{
    const float deg = 1.f / (1.f + std::clamp (context, 0.f, 1.f));
    const float v = x * drive * deg;
    if (variant <= 0)
        return std::tanh (v * 2.6f);
    if (variant == 1)
    {
        const float softened = v / (1.f + 0.9f * std::abs (v));
        return softened - 0.22f * softened * softened * softened;
    }
    return v / (1.f + 0.55f * v * v);
}

inline float harmonicSample (float x, int variant, float drive, float context, ChannelState& st, float sr) noexcept
{
    const float a = std::clamp (x * std::max (0.2f, drive), -1.f, 1.f);
    const float t2 = 2.f * a * a - 1.f;
    const float t3 = (4.f * a * a - 3.f) * a;
    const float a2 = a * a;
    const float t4 = (8.f * a2 * a2) - (8.f * a2) + 1.f;
    float add = t2;
    if (variant == 1)
        add = t3;
    else if (variant == 2)
        add = t4;
    else if (variant >= 3)
        add = 0.7f * t2 + 0.45f * t3;
    add *= 0.15f + 0.8f * std::clamp (context, 0.f, 1.f);
    return dcBlock (0.85f * a + add, st, sr);
}

inline float cellSample (float x, const SlotRead& slot, ChannelState& st, float drive, float sr) noexcept
{
    switch (slot.type)
    {
        case 1: return clipSample (x, slot.variant, drive, slot.context);
        case 2: return diodeSample (x, slot.variant, drive, slot.context, st, sr);
        case 3: return transformerSample (x, slot.variant, drive, slot.context, st, sr);
        case 4: return tapeSample (x, drive, st);
        case 5: return triodeSample (x, slot.variant, drive, slot.context, st, sr);
        case 6: return transistorSample (x, slot.variant, drive, slot.context);
        case 7: return harmonicSample (x, slot.variant, drive, slot.context, st, sr);
        default: return x;
    }
}

inline void updateSlotFilters (SlotState& state, const SlotRead& slot, float sr) noexcept
{
    const float hz = std::clamp (slot.hz, 35.f, 180.f);
    const float ny = std::max (1000.f, sr * 0.45f);
    for (auto& ch : state.ch)
    {
        ch.lpA.setLowpass (sr, std::min (hz, ny), 0.707f);
        ch.lpB.setLowpass (sr, std::min (hz, ny), 0.707f);
        ch.hpA.setHighpass (sr, std::min (hz, ny), 0.707f);
        ch.hpB.setHighpass (sr, std::min (hz, ny), 0.707f);
        if (slot.focus == 1)
            ch.focus.setLowpass (sr, std::min (220.f, ny), 0.707f);
        else if (slot.focus == 2)
            ch.focus.setBandpass (sr, std::min (900.f, ny), 0.8f);
        else if (slot.focus == 3)
            ch.focus.setHighpass (sr, std::min (5000.f, ny), 0.707f);
        if (slot.type == 4)
            updateTape (ch, slot.variant, sr);
        if (slot.top > 0.2f)
        {
            const float db = -8.f * std::clamp (slot.top, 0.f, 100.f) / 100.f;
            ch.shelf.setHighShelf (sr, std::min (7500.f, ny), 0.7f, db);
        }
    }
}

inline float shapeChannel (float x, const SlotRead& slot, ChannelState& st, float drive, float trim, float sr) noexcept
{
    float band = x;
    float rest = 0.f;
    if (slot.focus >= 1 && slot.focus <= 3)
    {
        band = st.focus.process (x);
        rest = x - band;
    }

    float wet;
    if (slot.bass == 0)
        wet = cellSample (band, slot, st, drive, sr);
    else
    {
        const float low = st.lpB.process (st.lpA.process (band));
        const float high = st.hpB.process (st.hpA.process (band));
        if (slot.bass == 2)
            wet = low + cellSample (high, slot, st, drive, sr);
        else
        {
            const float mild = std::tanh (low * drive);
            wet = low + 0.22f * (mild - low) + cellSample (high, slot, st, drive, sr);
        }
    }

    wet = finish (wet);
    if (slot.top > 0.2f)
        wet = st.shelf.process (wet);
    return rest + finish (wet) * trim;
}

inline void processSlot (float& left, float& right, const SlotRead& slot, SlotState& state, float sr) noexcept
{
    if (slot.bypass || slot.type == 0)
        return;

    if (state.lastType != slot.type)
    {
        state.reset();
        state.lastType = slot.type;
        state.driveSm = dbToGain (slot.driveDb);
        state.mixSm = std::clamp (slot.mix, 0.f, 100.f) * 0.01f;
        state.trimSm = dbToGain (slot.trimDb);
    }

    state.inPeak = std::max (state.inPeak, std::max (std::abs (left), std::abs (right)));

    const float coef = 1.f - std::exp (-1.f / (0.0025f * std::max (1000.f, sr)));
    state.driveSm += (dbToGain (slot.driveDb) - state.driveSm) * coef;
    state.mixSm += (std::clamp (slot.mix, 0.f, 100.f) * 0.01f - state.mixSm) * coef;
    state.trimSm += (dbToGain (slot.trimDb) - state.trimSm) * coef;

    const float dryL = left;
    const float dryR = right;

    float wetL = dryL;
    float wetR = dryR;
    if (slot.stereo == 2)
    {
        const float mid = 0.5f * (dryL + dryR);
        const float side = 0.5f * (dryL - dryR);
        const float wetM = shapeChannel (mid, slot, state.ch[0], state.driveSm, state.trimSm, sr);
        const float wetS = shapeChannel (side, slot, state.ch[1], state.driveSm, state.trimSm, sr);
        wetL = wetM + wetS;
        wetR = wetM - wetS;
    }
    else
    {
        wetL = shapeChannel (dryL, slot, state.ch[0], state.driveSm, state.trimSm, sr);
        wetR = shapeChannel (dryR, slot, state.ch[1], state.driveSm, state.trimSm, sr);
    }

    const float mix = state.mixSm;
    left = dryL * (1.f - mix) + wetL * mix;
    right = dryR * (1.f - mix) + wetR * mix;
    left = finish (left);
    right = finish (right);
    state.outPeak = std::max (state.outPeak, std::max (std::abs (left), std::abs (right)));

    const float y = 0.5f * (left + right);
    const float energy = y * y;
    if (y >= 0.f)
        state.posE[0] += (energy - state.posE[0]) * 0.01f;
    else
        state.negE[0] += (energy - state.negE[0]) * 0.01f;
}
}
