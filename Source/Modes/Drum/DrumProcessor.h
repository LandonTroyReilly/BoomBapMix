#pragma once

#include "../../Core/ProcessContext.h"
#include "../../DSP/Dynamics/TransientShaper.h"
#include "../../DSP/Dynamics/VCACompressor.h"
#include "../../DSP/Filters/Biquad.h"
#include "../../DSP/Filters/Crossover.h"
#include "../../DSP/Sampler/ConverterColour.h"
#include "../../DSP/Saturation/MagneticDynamics.h"
#include "../../DSP/Utilities/Modulation.h"
#include "../../DSP/Utilities/OversamplingStage.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace bbm
{
struct DrumSettings
{
    float inputDb = 0.f;
    float punch = 0.f, weight = 0.f, snap = 0.f, dust = 0.f, warmth = 0.f, glue = 0.f, crush = 0.f, tight = 0.f;
    float hpfHz = 20.f, kickHz = 60.f, kickDb = 0.f, bodyHz = 250.f, bodyDb = 0.f;
    float presenceHz = 3500.f, presenceDb = 0.f, airHz = 12000.f, airDb = 0.f;
    float boxHz = 320.f, boxQ = 1.f, boxDb = 0.f;
    float xLow = 140.f, xHigh = 2500.f;
    float lowAttack = 0.f, lowBody = 0.f, lowDecay = 0.f;
    float midAttack = 0.f, midBody = 0.f, midDecay = 0.f;
    float highAttack = 0.f, highSustain = 0.f;
    int samplerMode = 0;
    float samplerRate = 48000.f, samplerBits = 16.f, samplerMix = 0.f;
    int colourMode = 0;
    float colourDrive = 0.f, colourMix = 1.f;
    bool glueEnabled = false;
    float glueThreshold = -18.f, glueRatio = 2.f, glueAttackMs = 20.f, glueReleaseMs = 120.f;
    float glueKnee = 6.f, glueHpf = 90.f, glueMakeup = 0.f, glueMix = 1.f;
    float crushDrive = 0.f, crushMix = 0.f, crushTone = 0.5f;
    float smashThreshold = -24.f, smashRatio = 1.f, smileLowDb = 0.f, smileAirDb = 0.f;
    bool magEnabled = false;
    int magRouting = 0;
    float magThreshold = -16.f, magRatio = 2.f, magMakeup = 0.f, magIntensity = 0.f, magOutput = 0.f, magMix = 1.f;
    int magTiming = 3, magFlux = 1;
    bool magTransformer = true;
    int osFactor = 1;
};

class DrumProcessor
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const DrumSettings& settings, BlockMeters& meters);
    int latencyFor (int factor) const;
    int maxLatency() const;

private:
    double sampleRate = 48000.0;
    struct ChannelFilters
    {
        Biquad hpf, kick, body, box, presence, air;
        ThreeBandSplit split;
        TransientBand low, mid, high;
        SamplerColour sampler;
        float tape = 0.f;
        Biquad crushTone;
        DcBlock dc;
    };
    ChannelFilters left, right;
    StereoVCA glue;
    StereoVCA smash;
    MagneticDynamics magnetic;
    Biquad smileLowL, smileLowR, smileAirL, smileAirR;
    OversamplingStage oversampling;
    float fastA = 0.f, fastR = 0.f, slowA = 0.f, slowR = 0.f;

    void updateCoeffs (const DrumSettings& s);
};
}
