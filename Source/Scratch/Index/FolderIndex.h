#pragma once

#include "Engine/ScratchEngine.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <vector>

namespace bbs
{
struct IndexedFile
{
    juce::String path;
    juce::String name;
    juce::String hash;
    bool duplicate = false;
};

struct IndexedRegion
{
    int file = -1;
    juce::String label;
    int start = 0;
    int end = 0;
    int onset = 0;
    int vowel = 0;
    double sampleRate = 48000.0;
};

class FolderIndex
{
public:
    void scan (const juce::File& root, std::atomic<bool>& cancel);
    void clear();
    int fileCount() const;
    int regionCount() const;
    IndexedFile fileAt (int index) const;
    IndexedRegion regionAt (int index) const;
    void setRegionLabel (int index, const juce::String& label);
    std::vector<int> search (const juce::String& query) const;
    bool loadRegionAudio (int index, std::vector<float>& dest, double& sampleRate, int& onset, int& vowel);
    juce::String status() const;
    std::atomic<int> diskReads { 0 };

private:
    mutable juce::CriticalSection lock;
    juce::String statusText;
    std::vector<IndexedFile> files;
    std::vector<IndexedRegion> regions;
    juce::AudioFormatManager formats;
};
}
