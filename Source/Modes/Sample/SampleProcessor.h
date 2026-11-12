#pragma once

#include "../../Core/ProcessContext.h"
#include "../../DSP/Delay/DelayEngine.h"
#include "../../DSP/Dynamics/VCACompressor.h"
#include "../../DSP/EnvelopeFollowers/EnvelopeFollower.h"
#include "../../DSP/Filters/Biquad.h"
#include "../../DSP/Reverb/ReverbEngine.h"
#include "../../DSP/Sampler/ConverterColour.h"
#include "../../DSP/Saturation/MagneticDynamics.h"
#include "../../DSP/Utilities/Modulation.h"
#include "../../DSP/Utilities/OversamplingStage.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace bbm
{
struct SampleSettings
{
    float inputDb = 0.f;
    float dust = 0.f, warmth = 0.f, filter = 0.f, body = 0.f, wobble = 0.f, space = 0.f, width = 0.f, pocket = 0.f;
    int bassRole = 2;
    float hpfHz = 20.f, lpfHz = 20000.f, lpfQ = 0.7f, drift = 0.f, tilt = 0.f, presenceDb = 0.f, bodyDb = 0.f;
    float snareHz = 3200.f, snareDb = 0.f, kickDepth = 0.f;
    float bassLane = 0.f, bassLaneHz = 120.f;
    int samplerMode = 0;
    float samplerRate = 48000.f, samplerBits = 16.f, samplerMix = 0.f;
    int colourMode = 0;
    float colourDrive = 0.f, colourMix = 1.f;
    int modMode = 0;
    float modRate = 0.4f, modDepth = 0.3f, modMix = 0.f;
    float vinyl = 0.f, wow = 0.f, flutter = 0.f;
    bool dynEnabled = false;
    float dynThreshold = -18.f, dynRatio = 1.5f, dynAttackMs = 25.f, dynReleaseMs = 150.f, dynMix = 1.f;
    bool magEnabled = false;
    float magThreshold = -18.f, magRatio = 2.f, magMakeup = 0.f, magIntensity = 0.f, magOutput = 0.f, magMix = 1.f;
    int magTiming = 4, magFlux = 0;
    bool magTransformer = true;
    float stereoWidth = 1.f, monoHz = 20.f;
    int revMode = 0;
    float revSend = 0.f, revDecay = 0.6f, revPredelayMs = 10.f, revDamp = 0.4f;
    float revHpf = 180.f, revLpf = 7000.f, revWidth = 0.6f, revReturn = 0.5f;
    int delMode = 0;
    bool delSync = true;
    int delDivision = 3;
    float delTimeMs = 250.f, delFeedback = 0.25f, delHpf = 180.f, delLpf = 5000.f;
    float delSend = 0.f, delReturn = 0.4f, delPitch = 0.f;
    int routing = 0;
    int steps = 65535;
    float gateDepth = 0.f, gateMix = 0.f;
    bool preSend = false;
    int osFactor = 1;
};

class SampleProcessor
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const SampleSettings& settings, const HostClock& clock,
                  const float* sideL, const float* sideR, int sideChannels, BlockMeters& meters);
    int latencyFor (int factor) const;
    int maxLatency() const;

private:
    double sampleRate = 48000.0;
    double sampleCursor = 0.0;
    Biquad hpfL, hpfR, lpfL, lpfR, tiltLoL, tiltLoR, tiltHiL, tiltHiR, bodyL, bodyR, presL, presR, snareL, snareR;
    Biquad laneL, laneR, monoL, monoR, cabL, cabR;
    DcBlock dcL, dcR;
    SamplerColour samplerL, samplerR;
    float tapeL = 0.f, tapeR = 0.f;
    OversamplingStage oversampling;
    MagneticDynamics magnetic;
    StereoVCA dynamics;
    WowFlutter wow;
    VinylNoise vinyl;
    Chorus chorus;
    Phaser phaser;
    ReverbEngine reverb;
    DelayEngine delay;
    std::vector<float> preL, preR;
    int preWrite = 0;
    float gateGain = 1.f;
    EnvelopeFollower sideEnv;
    int sideHold = 0;
    double driftPhase = 0.0;
};
}
