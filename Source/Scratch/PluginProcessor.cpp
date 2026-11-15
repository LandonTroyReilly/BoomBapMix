#include "PluginProcessor.h"

#include "Parameters/ParameterIds.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
float dbToLin (float db) noexcept
{
    return std::pow (10.f, db / 20.f);
}

int clampIndex (int value, int size) noexcept
{
    if (size <= 0)
        return 0;
    return std::clamp (value, 0, size - 1);
}
}

struct BoomBapScratchAudioProcessor::ScanThread : juce::Thread
{
    ScanThread (BoomBapScratchAudioProcessor& o, juce::File f)
        : juce::Thread ("BoomBapScratchScan"), owner (o), folder (std::move (f)) {}

    void run() override { owner.index.scan (folder, cancel); }

    BoomBapScratchAudioProcessor& owner;
    juce::File folder;
    std::atomic<bool> cancel { false };
};

BoomBapScratchAudioProcessor::BoomBapScratchAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "SCRATCH", createScratchParameterLayout())
{
}

BoomBapScratchAudioProcessor::~BoomBapScratchAudioProcessor()
{
    cancelScan();
}

float BoomBapScratchAudioProcessor::param (const char* id, float fallback) const noexcept
{
    if (auto* raw = apvts.getRawParameterValue (id))
        return raw->load();
    return fallback;
}

bool BoomBapScratchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    const auto input = layouts.getMainInputChannelSet();
    return input == juce::AudioChannelSet::stereo() || input == juce::AudioChannelSet::disabled();
}

void BoomBapScratchAudioProcessor::setRaw (const char* id, float raw)
{
    if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (raw));
}

void BoomBapScratchAudioProcessor::setCurrentProgram (int index)
{
    program = std::clamp (index, 0, getNumPrograms() - 1);
    setRaw (bbs::id::gesture, 0.f);
    setRaw (bbs::id::travel, 0.12f);
    setRaw (bbs::id::timeScale, 1.f);
    setRaw (bbs::id::hamster, 0.f);
    setRaw (bbs::id::ramp, 0.5f);
    setRaw (bbs::id::pitchMode, 0.f);
    setRaw (bbs::id::targetHz, 180.f);
    setRaw (bbs::id::manual, 0.f);
    setRaw (bbs::id::bars, 1.f);
    setRaw (bbs::id::swing, 0.f);
    setRaw (bbs::id::trim, 0.f);
    if (program == 1)
    {
        setRaw (bbs::id::gesture, 2.f);
        setRaw (bbs::id::travel, 0.08f);
    }
    else if (program == 2)
    {
        setRaw (bbs::id::gesture, 3.f);
        setRaw (bbs::id::travel, 0.18f);
        setRaw (bbs::id::ramp, 0.35f);
    }
    else if (program == 3)
    {
        setRaw (bbs::id::gesture, 1.f);
        setRaw (bbs::id::travel, 0.28f);
    }
    else if (program == 4)
    {
        setRaw (bbs::id::gesture, 4.f);
        setRaw (bbs::id::travel, 0.05f);
        setRaw (bbs::id::timeScale, 1.2f);
    }
    else if (program == 5)
    {
        setRaw (bbs::id::pitchMode, 1.f);
        setRaw (bbs::id::swing, 0.35f);
        setRaw (bbs::id::bars, 1.f);
    }
}

const juce::String BoomBapScratchAudioProcessor::getProgramName (int index)
{
    static const char* names[] = { "Baby", "Chirp", "Transform", "Forward", "Stab", "Match note" };
    if (index < 0 || index >= getNumPrograms())
        return {};
    return names[index];
}

void BoomBapScratchAudioProcessor::prepareToPlay (double sampleRate, int)
{
    hostSr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    levelMatch.prepare (hostSr);
    rec.assign ((size_t) (hostSr * 15.0), 0.f);
    recCount.store (0);
    havePpq = false;
    for (int i = 0; i < 8; ++i)
        rebuildPad (i);
}

void BoomBapScratchAudioProcessor::releaseResources() {}

void BoomBapScratchAudioProcessor::rebuildPad (int padIndex)
{
    if (padIndex < 0 || padIndex >= 8)
        return;
    auto& pad = pads[padIndex];
    pad.play.clear();
    pad.pitchOk = false;
    if (pad.raw.size() < 4)
        return;
    const int in = clampIndex (pad.inS, (int) pad.raw.size());
    const int out = std::clamp (pad.outS, in + 1, (int) pad.raw.size());
    const auto estimate = bbs::estimateYin (pad.raw.data() + in, out - in, pad.rawSr);
    pad.detected = estimate.voiced ? estimate.hz : 0.f;
    double ratio = 1.0;
    const int mode = (int) std::lround (param (bbs::id::pitchMode));
    if (mode == 1 && estimate.voiced)
    {
        ratio = (double) param (bbs::id::targetHz, 180.f) / (double) estimate.hz;
        pad.pitchOk = true;
    }
    else if (mode == 2 && estimate.voiced)
    {
        const int ref = std::clamp ((int) std::lround (param (bbs::id::refPad, 1.f)) - 1, 0, 7);
        if (ref != padIndex && pads[ref].detected > 40.f)
        {
            ratio = (double) pads[ref].detected / (double) estimate.hz;
            pad.pitchOk = true;
        }
    }
    else if (mode == 3)
    {
        ratio = std::pow (2.0, (double) param (bbs::id::manual) / 12.0);
        pad.pitchOk = true;
    }
    const double step = (pad.rawSr / hostSr) * std::clamp (ratio, 0.25, 4.0);
    const int length = std::max (1, (int) std::lround ((double) (out - in) / step));
    pad.play.assign ((size_t) length, 0.f);
    for (int i = 0; i < length; ++i)
        pad.play[(size_t) i] = bbs::hermiteAt (pad.raw.data(), (int) pad.raw.size(), (double) in + (double) i * step);
    auto mapCue = [&] (int sample)
    {
        const int mapped = (int) std::lround ((double) (sample - in) / step);
        return std::clamp (mapped, length > 8 ? 2 : 0, std::max (0, length - 3));
    };
    pad.playCue = mapCue (pad.cueS);
    pad.playVowel = mapCue (pad.vowelS);
}

void BoomBapScratchAudioProcessor::loadBufferToPad (int pad, const float* data, int numSamples, double sampleRate)
{
    if (pad < 0 || pad >= 8 || data == nullptr || numSamples < 4)
        return;
    auto& dst = pads[pad];
    const int n = std::min (numSamples, (int) (sampleRate * 15.0));
    dst.raw.assign (data, data + n);
    dst.rawSr = sampleRate > 1000.0 ? sampleRate : hostSr;
    dst.inS = 0;
    dst.outS = n;
    dst.cueS = std::min (n / 5, n - 1);
    dst.vowelS = dst.cueS;
    rebuildPad (pad);
}

void BoomBapScratchAudioProcessor::setPadLabel (int pad, const juce::String& label)
{
    if (pad >= 0 && pad < 8)
        pads[pad].label = label;
}

void BoomBapScratchAudioProcessor::applyPitch (int pad)
{
    rebuildPad (pad);
}

void BoomBapScratchAudioProcessor::setCue (int pad, int sample, bool vowel)
{
    if (pad < 0 || pad >= 8)
        return;
    if (vowel)
        pads[pad].vowelS = sample;
    else
        pads[pad].cueS = sample;
    rebuildPad (pad);
}

void BoomBapScratchAudioProcessor::loadRegionToPad (int pad, int region)
{
    std::vector<float> audio;
    double sr = 48000.0;
    int onset = 0, vowel = 0;
    if (! index.loadRegionAudio (region, audio, sr, onset, vowel) || audio.size() < 4)
        return;
    loadBufferToPad (pad, audio.data(), (int) audio.size(), sr);
    pads[pad].cueS = onset;
    pads[pad].vowelS = vowel;
    pads[pad].label = index.regionAt (region).label;
    rebuildPad (pad);
    selected.store (pad);
}

void BoomBapScratchAudioProcessor::previewRegion (int region)
{
    loadRegionToPad (getSelectedPad(), region);
    startVoice (getSelectedPad(), (int) bbs::Gesture::play, 1.f, 1.f, 1.f, false);
}

void BoomBapScratchAudioProcessor::commitRecording()
{
    recordArm.store (false);
    const int n = recCount.exchange (0);
    if (n > 8)
        loadBufferToPad (getSelectedPad(), rec.data(), n, hostSr);
}

void BoomBapScratchAudioProcessor::startVoice (int pad, int gesture, float travelScale, float timeScale, float gain, bool vowel)
{
    if (pad < 0 || pad >= 8 || pads[pad].play.size() < 8)
        return;
    Voice* slot = &voices[0];
    for (auto& voice : voices)
    {
        if (! voice.on)
        {
            slot = &voice;
            break;
        }
    }
    slot->audio = std::make_shared<std::vector<float>> (pads[pad].play);
    slot->cue = vowel ? pads[pad].playVowel : pads[pad].playCue;
    slot->spec.type = gesture == (int) bbs::Gesture::play ? bbs::Gesture::play : (bbs::Gesture) std::clamp (gesture, 0, 4);
    const float scale = std::clamp (timeScale, 0.25f, 4.f);
    if (slot->spec.type == bbs::Gesture::play)
    {
        slot->spec.travelSamples = (double) slot->audio->size() - slot->cue - 2.0;
        slot->spec.durationSamples = std::max (1.0, slot->spec.travelSamples);
    }
    else
    {
        slot->spec.travelSamples = (double) param (bbs::id::travel, 0.12f) * (double) std::max (0.25f, travelScale) * hostSr;
        slot->spec.durationSamples = 0.26 * (double) param (bbs::id::timeScale, 1.f) * (double) scale * hostSr;
    }
    slot->time = 0;
    slot->fader = -1.f;
    slot->low = 0.f;
    slot->gain = gain;
    slot->on = true;
}

float BoomBapScratchAudioProcessor::sampleVoice (Voice& voice, float rampStep)
{
    if (! voice.on || voice.audio == nullptr)
        return 0.f;
    const auto eval = bbs::evaluate (voice.spec, (double) voice.time);
    float target = eval.fader;
    if (liveCut)
        target *= liveFader;
    if (voice.fader < 0.f)
        voice.fader = target;
    else
        voice.fader += std::clamp (target - voice.fader, -rampStep, rampStep);
    const double pos = (double) voice.cue + eval.position + jog;
    float sample = 0.f;
    if (std::abs (eval.speed) >= 1.0e-3)
        sample = bbs::hermiteAt (voice.audio->data(), (int) voice.audio->size(), pos) * voice.fader * voice.gain;
    if (std::abs (eval.speed) > 4.0)
    {
        voice.low += 0.35f * (sample - voice.low);
        sample = voice.low;
    }
    else
        voice.low = sample;
    if (++voice.time >= (int) voice.spec.durationSamples)
        voice.on = false;
    return sample;
}

void BoomBapScratchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0)
        return;

    if (recordArm.load() && buffer.getNumChannels() > 0 && ! rec.empty())
    {
        int write = recCount.load();
        auto* in = buffer.getReadPointer (0);
        for (int i = 0; i < n && write < (int) rec.size(); ++i)
            rec[(size_t) write++] = in[i];
        recCount.store (write);
    }

    juce::AudioBuffer<float> dry (buffer.getNumChannels(), n);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, n);
    const float inGain = dbToLin (param (bbs::id::input));
    if (inGain != 1.f)
        dry.applyGain (inGain);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    const float rampStep = 1.f / std::max (1.f, param (bbs::id::ramp, 0.5f) * 0.001f * (float) hostSr);
    const bool hamster = param (bbs::id::hamster) > 0.5f;
    const int gesture = (int) std::lround (param (bbs::id::gesture));
    double bpm = 92.0;
    bool playing = false;
    double ppq = 0.0;
    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
        {
            if (auto hostBpm = position->getBpm())
                bpm = *hostBpm;
            if (position->getIsPlaying())
            {
                playing = true;
                if (auto hostPpq = position->getPpqPosition())
                    ppq = *hostPpq;
            }
        }

    for (const auto meta : midi)
    {
        const auto message = meta.getMessage();
        if (message.isNoteOn())
        {
            const int note = message.getNoteNumber();
            const int pad = (note >= 48 && note < 56) ? note - 48 : getSelectedPad();
            startVoice (pad, gesture, message.getFloatVelocity(), 1.f, 1.f, false);
            if (recordArm.load() && playing)
                addHookEvent (pad, gesture, ppq + (double) meta.samplePosition * bpm / (hostSr * 60.0));
        }
        else if (message.isController() && message.getControllerNumber() == 1)
        {
            const float cc = (float) message.getControllerValue() / 127.f;
            const bool open = hamster ? cc < 0.88f : cc > 0.12f;
            liveFader = open ? 1.f : 0.f;
            liveCut = true;
        }
        else if (message.isPitchWheel())
            jog = ((double) message.getPitchWheelValue() - 8192.0) / 8192.0 * 0.03 * hostSr;
    }

    if (! playing)
        havePpq = false;
    else
    {
        const double samplesPerBeat = hostSr * 60.0 / std::max (20.0, bpm);
        if (! havePpq)
        {
            lastPpq = ppq - (double) n / samplesPerBeat;
            havePpq = true;
        }
        const double loop = param (bbs::id::bars) > 0.5f ? 8.0 : 4.0;
        const double swing = (double) param (bbs::id::swing) * 0.25;
        const double beat1 = ppq + (double) n / samplesPerBeat;
        std::vector<HookEvent> events;
        {
            const juce::SpinLock::ScopedLockType guard (hookLock);
            events = hook;
        }
        for (int i = 0; i < (int) events.size(); ++i)
        {
            const double start = events[(size_t) i].beat + ((i % 2) == 1 ? swing : 0.0);
            const double before = std::floor ((lastPpq - start) / loop);
            const double after = std::floor ((beat1 - start) / loop);
            if (after > before)
            {
                const auto& event = events[(size_t) i];
                const float oldTravel = param (bbs::id::travel, 0.12f);
                const float oldTime = param (bbs::id::timeScale, 1.f);
                if (auto* travel = apvts.getRawParameterValue (bbs::id::travel))
                    travel->store ((float) event.travelSec);
                if (auto* time = apvts.getRawParameterValue (bbs::id::timeScale))
                    time->store ((float) event.timeScale);
                startVoice (event.pad, event.gesture, 1.f, 1.f, event.gain, event.vowel);
                if (auto* travel = apvts.getRawParameterValue (bbs::id::travel))
                    travel->store (oldTravel);
                if (auto* time = apvts.getRawParameterValue (bbs::id::timeScale))
                    time->store (oldTime);
            }
        }
        lastPpq = beat1;
    }

    const float trim = dbToLin (param (bbs::id::trim));
    const float mix = std::clamp (param (bbs::id::mix, 1.f), 0.f, 1.f);
    float peak = 0.f;
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        float sample = 0.f;
        for (auto& voice : voices)
            sample += sampleVoice (voice, rampStep);
        sample = std::clamp (sample * trim, -2.f, 2.f);
        const float dryL = dry.getSample (0, i);
        const float outL = mix >= 0.999f ? sample : dryL * (1.f - mix) + sample * mix;
        left[i] = outL;
        float outR = outL;
        if (right != nullptr)
        {
            const float dryR = dry.getNumChannels() > 1 ? dry.getSample (1, i) : dryL;
            outR = mix >= 0.999f ? sample : dryR * (1.f - mix) + sample * mix;
            right[i] = outR;
        }
        peak = std::max (peak, std::max (std::abs (outL), std::abs (outR)));
    }
    const bool match = param (bbs::id::levelMatch) > 0.5f;
    levelMatch.apply (left, right, dry.getReadPointer (0),
                      dry.getNumChannels() > 1 ? dry.getReadPointer (1) : nullptr,
                      n, match, trim);
    meter.store (peak);
}

void BoomBapScratchAudioProcessor::clearHook()
{
    const juce::SpinLock::ScopedLockType guard (hookLock);
    hook.clear();
}

void BoomBapScratchAudioProcessor::loadFactoryHook()
{
    const juce::SpinLock::ScopedLockType guard (hookLock);
    hook.clear();
    hook.push_back ({ 0, (int) bbs::Gesture::play, 0.0, 0.20, 1.0, 1.f, false });
    hook.push_back ({ 0, (int) bbs::Gesture::stab, 3.5, 0.08, 0.85, 1.f, false });
    hook.push_back ({ 0, (int) bbs::Gesture::chirp, 4.0, 0.12, 1.0, 1.f, true });
}

void BoomBapScratchAudioProcessor::addHookEvent (int pad, int gesture, double beat)
{
    HookEvent event;
    event.pad = std::clamp (pad, 0, 7);
    event.gesture = gesture;
    event.beat = std::max (0.0, beat);
    event.travelSec = param (bbs::id::travel, 0.12f);
    event.timeScale = param (bbs::id::timeScale, 1.f);
    event.gain = 1.f;
    const juce::SpinLock::ScopedLockType guard (hookLock);
    if ((int) hook.size() < 64)
        hook.push_back (event);
}

int BoomBapScratchAudioProcessor::hookEventCount() const
{
    const juce::SpinLock::ScopedLockType guard (hookLock);
    return (int) hook.size();
}

juce::String BoomBapScratchAudioProcessor::hookEventText (int eventIndex) const
{
    const juce::SpinLock::ScopedLockType guard (hookLock);
    if (eventIndex < 0 || eventIndex >= (int) hook.size())
        return {};
    const auto& event = hook[(size_t) eventIndex];
    const char* names[] = { "Baby", "Forward", "Chirp", "Transform", "Stab", "Phrase" };
    const int name = std::clamp (event.gesture, 0, 5);
    return "Pad " + juce::String (event.pad + 1) + "  " + names[name] + "  beat " + juce::String (event.beat, 2);
}

std::vector<float> BoomBapScratchAudioProcessor::renderHook (double bpm)
{
    std::vector<HookEvent> events;
    {
        const juce::SpinLock::ScopedLockType guard (hookLock);
        events = hook;
    }
    bpm = std::max (20.0, bpm);
    const double loop = param (bbs::id::bars) > 0.5f ? 8.0 : 4.0;
    const double samplesPerBeat = hostSr * 60.0 / bpm;
    const int total = std::max (1, (int) std::lround (loop * samplesPerBeat));
    std::vector<float> out ((size_t) total, 0.f);
    Voice local[8];
    const float rampStep = 1.f / std::max (1.f, param (bbs::id::ramp, 0.5f) * 0.001f * (float) hostSr);
    const double swing = (double) param (bbs::id::swing) * 0.25;
    const bool savedCut = liveCut;
    const float savedFader = liveFader;
    const double savedJog = jog;
    liveCut = false;
    jog = 0.0;
    std::vector<bool> fired (events.size(), false);
    for (int i = 0; i < total; ++i)
    {
        const double beat = (double) i / samplesPerBeat;
        for (int e = 0; e < (int) events.size(); ++e)
        {
            const double start = events[(size_t) e].beat + ((e % 2) == 1 ? swing : 0.0);
            if (! fired[(size_t) e] && beat >= start)
            {
                fired[(size_t) e] = true;
                const auto previousTravel = param (bbs::id::travel, 0.12f);
                const auto previousTime = param (bbs::id::timeScale, 1.f);
                if (auto* travel = apvts.getRawParameterValue (bbs::id::travel))
                    travel->store ((float) events[(size_t) e].travelSec);
                if (auto* time = apvts.getRawParameterValue (bbs::id::timeScale))
                    time->store ((float) events[(size_t) e].timeScale);
                Voice* slot = &local[0];
                for (auto& voice : local)
                    if (! voice.on)
                    {
                        slot = &voice;
                        break;
                    }
                const int pad = events[(size_t) e].pad;
                if (pad >= 0 && pad < 8 && pads[pad].play.size() >= 8)
                {
                    *slot = {};
                    slot->audio = std::make_shared<std::vector<float>> (pads[pad].play);
                    slot->cue = events[(size_t) e].vowel ? pads[pad].playVowel : pads[pad].playCue;
                    const int gesture = events[(size_t) e].gesture;
                    slot->spec.type = gesture == (int) bbs::Gesture::play ? bbs::Gesture::play : (bbs::Gesture) std::clamp (gesture, 0, 4);
                    if (slot->spec.type == bbs::Gesture::play)
                    {
                        slot->spec.travelSamples = (double) slot->audio->size() - slot->cue - 2.0;
                        slot->spec.durationSamples = std::max (1.0, slot->spec.travelSamples);
                    }
                    else
                    {
                        slot->spec.travelSamples = (double) param (bbs::id::travel, 0.12f) * hostSr;
                        slot->spec.durationSamples = 0.26 * (double) param (bbs::id::timeScale, 1.f) * hostSr;
                    }
                    slot->gain = events[(size_t) e].gain;
                    slot->fader = -1.f;
                    slot->on = true;
                }
                if (auto* travel = apvts.getRawParameterValue (bbs::id::travel))
                    travel->store (previousTravel);
                if (auto* time = apvts.getRawParameterValue (bbs::id::timeScale))
                    time->store (previousTime);
            }
        }
        float sample = 0.f;
        for (auto& voice : local)
            sample += sampleVoice (voice, rampStep);
        out[(size_t) i] = std::clamp (sample, -1.f, 1.f);
    }
    liveCut = savedCut;
    liveFader = savedFader;
    jog = savedJog;
    return out;
}

bool BoomBapScratchAudioProcessor::writeHookWav (const juce::File& file, double bpm)
{
    const auto rendered = renderHook (bpm);
    if (rendered.empty())
        return false;
    file.deleteFile();
    juce::WavAudioFormat format;
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);
    if (fileStream == nullptr || fileStream->failedToOpen())
        return false;
    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);
    auto writer = format.createWriterFor (stream, juce::AudioFormatWriterOptions()
                                                    .withSampleRate (hostSr)
                                                    .withNumChannels (1)
                                                    .withBitsPerSample (24));
    if (writer == nullptr)
        return false;
    juce::AudioBuffer<float> buffer (1, (int) rendered.size());
    buffer.copyFrom (0, 0, rendered.data(), (int) rendered.size());
    const bool ok = writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
    return ok;
}

void BoomBapScratchAudioProcessor::startScan (const juce::File& folder)
{
    cancelScan();
    if (! folder.isDirectory())
        return;
    scanner = std::make_unique<ScanThread> (*this, folder);
    scanner->startThread();
}

void BoomBapScratchAudioProcessor::cancelScan()
{
    if (scanner == nullptr)
        return;
    scanner->cancel.store (true);
    scanner->stopThread (4000);
    scanner.reset();
}

bool BoomBapScratchAudioProcessor::scanBusy() const
{
    return scanner != nullptr && scanner->isThreadRunning();
}

juce::String BoomBapScratchAudioProcessor::scanStatus() const
{
    return index.status();
}

juce::String BoomBapScratchAudioProcessor::regionLabel (int region) const
{
    const auto entry = index.regionAt (region);
    const auto file = index.fileAt (entry.file);
    const auto text = entry.label.isNotEmpty() ? entry.label : "(unlabelled)";
    return text + "  —  " + file.name;
}

std::vector<int> BoomBapScratchAudioProcessor::searchRegions (const juce::String& query) const
{
    return index.search (query);
}

void BoomBapScratchAudioProcessor::labelRegion (int region, const juce::String& label)
{
    index.setRegionLabel (region, label);
}

BoomBapScratchAudioProcessor::PadView BoomBapScratchAudioProcessor::padView (int pad) const
{
    PadView view;
    if (pad < 0 || pad >= 8)
        return view;
    const auto& src = pads[pad];
    view.label = src.label;
    view.detectedHz = src.detected;
    view.pitchOk = src.pitchOk;
    view.cue = src.cueS;
    view.vowel = src.vowelS;
    view.length = (int) src.raw.size();
    const int n = (int) src.play.size();
    const int points = std::min (n, 240);
    view.wave.resize ((size_t) points);
    for (int i = 0; i < points; ++i)
        view.wave[(size_t) i] = src.play[(size_t) (i * std::max (1, n / std::max (1, points)))];
    return view;
}

void BoomBapScratchAudioProcessor::setSelectedPad (int pad)
{
    selected.store (std::clamp (pad, 0, 7));
}

void BoomBapScratchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto scratch = state.getOrCreateChildWithName ("Scratch", nullptr);
    scratch.removeAllChildren (nullptr);
    for (int i = 0; i < 8; ++i)
    {
        juce::ValueTree pad ("Pad");
        pad.setProperty ("label", pads[i].label, nullptr);
        pad.setProperty ("cue", pads[i].cueS, nullptr);
        pad.setProperty ("vowel", pads[i].vowelS, nullptr);
        pad.setProperty ("sr", pads[i].rawSr, nullptr);
        if (! pads[i].raw.empty())
        {
            juce::MemoryBlock audio (pads[i].raw.data(), pads[i].raw.size() * sizeof (float));
            pad.setProperty ("audio", audio.toBase64Encoding(), nullptr);
        }
        scratch.addChild (pad, -1, nullptr);
    }
    const juce::SpinLock::ScopedLockType guard (hookLock);
    for (const auto& event : hook)
    {
        juce::ValueTree node ("Event");
        node.setProperty ("pad", event.pad, nullptr);
        node.setProperty ("gesture", event.gesture, nullptr);
        node.setProperty ("beat", event.beat, nullptr);
        node.setProperty ("travel", event.travelSec, nullptr);
        node.setProperty ("time", event.timeScale, nullptr);
        node.setProperty ("gain", event.gain, nullptr);
        node.setProperty ("vowel", event.vowel, nullptr);
        scratch.addChild (node, -1, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomBapScratchAudioProcessor::restorePads (const juce::ValueTree& scratch)
{
    int padIndex = 0;
    hook.clear();
    for (int i = 0; i < scratch.getNumChildren(); ++i)
    {
        const auto child = scratch.getChild (i);
        if (child.hasType ("Pad") && padIndex < 8)
        {
            auto& pad = pads[padIndex++];
            pad = {};
            pad.label = child.getProperty ("label").toString();
            pad.rawSr = (double) child.getProperty ("sr", 48000.0);
            juce::MemoryBlock audio;
            if (audio.fromBase64Encoding (child.getProperty ("audio").toString()) && audio.getSize() >= sizeof (float))
            {
                const int n = (int) (audio.getSize() / sizeof (float));
                pad.raw.resize ((size_t) n);
                std::memcpy (pad.raw.data(), audio.getData(), (size_t) n * sizeof (float));
                pad.outS = n;
                pad.cueS = (int) child.getProperty ("cue", n / 5);
                pad.vowelS = (int) child.getProperty ("vowel", pad.cueS);
            }
        }
        else if (child.hasType ("Event"))
        {
            HookEvent event;
            event.pad = (int) child.getProperty ("pad");
            event.gesture = (int) child.getProperty ("gesture");
            event.beat = (double) child.getProperty ("beat");
            event.travelSec = (double) child.getProperty ("travel", 0.12);
            event.timeScale = (double) child.getProperty ("time", 1.0);
            event.gain = (float) child.getProperty ("gain", 1.0f);
            event.vowel = (bool) child.getProperty ("vowel");
            hook.push_back (event);
        }
    }
    for (int i = 0; i < 8; ++i)
        rebuildPad (i);
}

void BoomBapScratchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid())
            return;
        const auto scratch = tree.getChildWithName ("Scratch");
        apvts.replaceState (tree);
        const juce::SpinLock::ScopedLockType guard (hookLock);
        restorePads (scratch);
    }
}
