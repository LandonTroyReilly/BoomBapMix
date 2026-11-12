#pragma once

#include "../../Core/ProcessContext.h"
#include "../../DSP/Dynamics/TransientShaper.h"
#include "../../DSP/Dynamics/VCACompressor.h"
#include "../../DSP/EnvelopeFollowers/EnvelopeFollower.h"
#include "../../DSP/Filters/Biquad.h"
#include "../../DSP/Sampler/ConverterColour.h"
#include "../../DSP/Utilities/Modulation.h"
#include "../../DSP/Utilities/OversamplingStage.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <vector>

namespace bbm
{
struct BassSettings
{
    float inputDb = 0.f;
    float weight = 0.f, warmth = 0.f, thump = 0.f, tight = 0.f, grit = 0.f;
    float body = 0.f, pluck = 0.f, filter = 0.f, kick = 0.f, blend = 1.f;
    int source = 4;
    float cutoff = 20000.f, resonance = 0.7f;
    float harm = 0.f, octave = 0.f, pluckAmt = 0.f, decayAmt = 0.f;
    bool dynEnabled = false;
    float dynThreshold = -18.f, dynRatio = 2.f, dynAttackMs = 20.f, dynReleaseMs = 140.f;
    int samplerMode = 0;
    float samplerRate = 48000.f, samplerBits = 16.f, samplerMix = 0.f;
    int colourMode = 0;
    float colourDrive = 0.f, colourMix = 1.f;
    float monoHz = 120.f;
    float kickDepth = 0.f, kickSens = 0.2f, kickAttackMs = 3.f, kickReleaseMs = 120.f;
    float kickNoteHz = 70.f, kickNoteDb = 0.f;
    float outputDb = 0.f;
    int osFactor = 1;
};

class BassProcessor
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const float* sideL, const float* sideR, int sideChannels,
                  const BassSettings& settings, BlockMeters& meters);
    int latencyFor (int factor) const;
    int maxLatency() const;

private:
    double sampleRate = 48000.0;
    int sideHold = 0;
    Biquad lpfL, lpfR, lowL, lowR, bodyL, bodyR, kickNoteL, kickNoteR, monoL, monoR, cabL, cabR;
    DcBlock dcL, dcR;
    TransientBand envL, envR;
    SamplerColour samplerL, samplerR;
    StereoVCA dynamics;
    OversamplingStage oversampling;
    EnvelopeFollower sideEnv;
    std::vector<float> dryL, dryR;
    int maxBlock = 0;
    float tapeL = 0.f, tapeR = 0.f;
    float fastA = 0.f, fastR = 0.f, slowA = 0.f, slowR = 0.f;
};
}
