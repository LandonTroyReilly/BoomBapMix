#pragma once

#include <juce_dsp/juce_dsp.h>

#include <cmath>
#include <functional>

namespace bbm
{
// Preallocated 2x/4x/8x paths. Nonlinear work runs only inside the selected factor.
class OversamplingStage
{
public:
    OversamplingStage()
        : os2 (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true),
          os4 (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true),
          os8 (2, 3, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true)
    {
    }

    void prepare (int maxBlock)
    {
        const auto n = (size_t) std::max (16, maxBlock);
        os2.initProcessing (n);
        os4.initProcessing (n);
        os8.initProcessing (n);
        reset();
        lat2 = (int) std::llround (os2.getLatencyInSamples());
        lat4 = (int) std::llround (os4.getLatencyInSamples());
        lat8 = (int) std::llround (os8.getLatencyInSamples());
    }

    void reset() noexcept
    {
        os2.reset();
        os4.reset();
        os8.reset();
    }

    int latencyFor (int factor) const noexcept
    {
        if (factor >= 8)
            return lat8;
        if (factor >= 4)
            return lat4;
        if (factor >= 2)
            return lat2;
        return 0;
    }

    int maxLatency() const noexcept { return lat8; }

    template <typename Fn>
    void process (juce::AudioBuffer<float>& buffer, int factor, Fn&& fn)
    {
        if (factor < 2)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            fn (block);
            return;
        }

        auto& os = factor >= 8 ? os8 : factor >= 4 ? os4 : os2;
        juce::dsp::AudioBlock<float> block (buffer);
        auto up = os.processSamplesUp (juce::dsp::AudioBlock<const float> (block));
        fn (up);
        os.processSamplesDown (block);
    }

private:
    juce::dsp::Oversampling<float> os2, os4, os8;
    int lat2 = 0, lat4 = 0, lat8 = 0;
};
}
