#pragma once

#include "Biquad.h"

namespace bbm
{
// 4th-order Linkwitz-Riley split. low + high is unity magnitude (allpass), not linear phase.
struct LR4Split
{
    Biquad lp1, lp2, hp1, hp2;

    void reset() noexcept
    {
        lp1.reset();
        lp2.reset();
        hp1.reset();
        hp2.reset();
    }

    void set (double sr, float freq) noexcept
    {
        lp1.setLowpass (sr, freq, 0.70710678f);
        lp2.setLowpass (sr, freq, 0.70710678f);
        hp1.setHighpass (sr, freq, 0.70710678f);
        hp2.setHighpass (sr, freq, 0.70710678f);
    }

    inline void process (float x, float& low, float& high) noexcept
    {
        low = lp2.process (lp1.process (x));
        high = hp2.process (hp1.process (x));
    }
};

struct ThreeBandSplit
{
    LR4Split lowSplit, highSplit;

    void reset() noexcept
    {
        lowSplit.reset();
        highSplit.reset();
    }

    void set (double sr, float lowHz, float highHz) noexcept
    {
        if (highHz < lowHz + 50.f)
            highHz = lowHz + 50.f;
        lowSplit.set (sr, lowHz);
        highSplit.set (sr, highHz);
    }

    inline void process (float x, float& low, float& mid, float& high) noexcept
    {
        float lo = 0.f, rest = 0.f;
        lowSplit.process (x, lo, rest);
        float md = 0.f, hi = 0.f;
        highSplit.process (rest, md, hi);
        low = lo;
        mid = md;
        high = hi;
    }
};
}
