#pragma once

#include "Util.h"

#include <algorithm>
#include <vector>

namespace boombap
{

class DelayLine
{
public:
    void prepare (double sampleRate, double maxSeconds)
    {
        capacity = std::max (8, (int) std::ceil (sampleRate * maxSeconds) + 8);
        buffer.assign ((size_t) capacity, 0.f);
        writeIndex = 0;
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.f);
        writeIndex = 0;
    }

    int size() const noexcept { return capacity; }

    void push (float sample) noexcept
    {
        if (capacity <= 0)
            return;

        buffer[(size_t) writeIndex] = sample;
        ++writeIndex;
        if (writeIndex >= capacity)
            writeIndex = 0;
    }

    float read (float delaySamples) const noexcept
    {
        if (capacity <= 4)
            return 0.f;

        const float delay = clampf (delaySamples, 1.f, (float) capacity - 3.f);
        const int delayWhole = std::max (1, (int) delay);
        const float fraction = delay - (float) delayWhole;

        // Integer wrap avoids adding a large buffer length to a tiny negative
        // offset, which float rounding can push exactly one past the last sample.
        auto wrap = [this] (int index) noexcept
        {
            index %= capacity;
            if (index < 0)
                index += capacity;
            return index;
        };

        const int newer = wrap (writeIndex - delayWhole);
        const int older = wrap (newer - 1);
        return buffer[(size_t) newer] * (1.f - fraction) + buffer[(size_t) older] * fraction;
    }

private:
    std::vector<float> buffer;
    int writeIndex = 0;
    int capacity = 0;
};

} // namespace boombap
