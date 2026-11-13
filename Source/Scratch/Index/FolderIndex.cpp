#include "FolderIndex.h"

#include <algorithm>
#include <cstdint>

namespace bbs
{
namespace
{
bool readMono (juce::AudioFormatManager& formats, const juce::File& file, std::vector<float>& dest, double& sampleRate)
{
    if (formats.getNumKnownFormats() == 0)
        formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;
    const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 48000 * 60);
    juce::AudioBuffer<float> buffer ((int) reader->numChannels, n);
    reader->read (&buffer, 0, n, 0, true, true);
    dest.resize ((size_t) n);
    sampleRate = reader->sampleRate;
    const int channels = buffer.getNumChannels();
    for (int i = 0; i < n; ++i)
    {
        float sum = 0.f;
        for (int ch = 0; ch < channels; ++ch)
            sum += buffer.getSample (ch, i);
        dest[(size_t) i] = sum / (float) std::max (1, channels);
    }
    return true;
}
}

void FolderIndex::scan (const juce::File& root, std::atomic<bool>& cancel)
{
    if (formats.getNumKnownFormats() == 0)
        formats.registerBasicFormats();
    juce::Array<juce::File> found;
    root.findChildFiles (found, juce::File::findFiles, true, "*");
    std::vector<IndexedFile> nextFiles;
    std::vector<IndexedRegion> nextRegions;
    juce::StringArray hashes;
    int skipped = 0;
    for (const auto& file : found)
    {
        if (cancel.load())
            break;
        const auto ext = file.getFileExtension().toLowerCase();
        if (ext != ".wav" && ext != ".aif" && ext != ".aiff" && ext != ".flac")
            continue;
        if (file.getSize() > 40 * 1024 * 1024)
        {
            ++skipped;
            continue;
        }
        juce::String hash;
        {
            juce::FileInputStream stream (file);
            if (! stream.openedOk())
            {
                ++skipped;
                continue;
            }
            juce::MemoryBlock block;
            stream.readIntoMemoryBlock (block, -1);
            uint64_t fnv = 1469598103934665603ull;
            const auto* bytes = static_cast<const uint8_t*> (block.getData());
            for (size_t i = 0; i < block.getSize(); ++i)
            {
                fnv ^= bytes[i];
                fnv *= 1099511628211ull;
            }
            hash = juce::String::toHexString ((juce::int64) fnv);
            ++diskReads;
        }
        IndexedFile entry;
        entry.path = file.getFullPathName();
        entry.name = file.getFileName();
        entry.hash = hash;
        entry.duplicate = hashes.contains (hash);
        const int fileIndex = (int) nextFiles.size();
        nextFiles.push_back (entry);
        if (! entry.duplicate)
            hashes.add (hash);
        if (entry.duplicate)
            continue;

        std::vector<float> audio;
        double sr = 48000.0;
        if (! readMono (formats, file, audio, sr))
        {
            ++skipped;
            continue;
        }
        ++diskReads;
        auto bursts = findBursts (audio.data(), (int) audio.size(), sr);
        if (bursts.empty() && ! audio.empty())
        {
            Burst whole;
            whole.end = (int) audio.size();
            whole.vowel = whole.end / 2;
            bursts.push_back (whole);
        }
        for (const auto& burst : bursts)
        {
            IndexedRegion region;
            region.file = fileIndex;
            region.start = burst.start;
            region.end = std::max (burst.start + 1, burst.end);
            region.onset = burst.onset;
            region.vowel = burst.vowel;
            region.sampleRate = sr;
            nextRegions.push_back (region);
        }
    }

    const juce::ScopedLock guard (lock);
    files = std::move (nextFiles);
    regions = std::move (nextRegions);
    statusText = cancel.load() ? "Scan cancelled" : ("Indexed " + juce::String ((int) files.size()) + " files, "
                                                      + juce::String ((int) regions.size()) + " regions"
                                                      + (skipped > 0 ? ", skipped " + juce::String (skipped) : juce::String()));
}

void FolderIndex::clear()
{
    const juce::ScopedLock guard (lock);
    files.clear();
    regions.clear();
    statusText = "No folder scanned";
}

int FolderIndex::fileCount() const
{
    const juce::ScopedLock guard (lock);
    return (int) files.size();
}

int FolderIndex::regionCount() const
{
    const juce::ScopedLock guard (lock);
    return (int) regions.size();
}

IndexedFile FolderIndex::fileAt (int index) const
{
    const juce::ScopedLock guard (lock);
    if (index < 0 || index >= (int) files.size())
        return {};
    return files[(size_t) index];
}

IndexedRegion FolderIndex::regionAt (int index) const
{
    const juce::ScopedLock guard (lock);
    if (index < 0 || index >= (int) regions.size())
        return {};
    return regions[(size_t) index];
}

void FolderIndex::setRegionLabel (int index, const juce::String& label)
{
    const juce::ScopedLock guard (lock);
    if (index >= 0 && index < (int) regions.size())
        regions[(size_t) index].label = label;
}

std::vector<int> FolderIndex::search (const juce::String& query) const
{
    const juce::ScopedLock guard (lock);
    std::vector<int> hits;
    const auto needle = query.trim().toLowerCase();
    if (needle.isEmpty())
        return hits;
    for (int i = 0; i < (int) regions.size(); ++i)
    {
        const auto& region = regions[(size_t) i];
        const auto fileName = region.file >= 0 && region.file < (int) files.size() ? files[(size_t) region.file].name : juce::String();
        if (region.label.toLowerCase().contains (needle) || fileName.toLowerCase().contains (needle))
            hits.push_back (i);
    }
    if (! hits.empty() || ! needle.contains (" "))
        return hits;
    juce::StringArray words;
    words.addTokens (needle, " ", "");
    for (const auto& word : words)
    {
        if (word.isEmpty())
            continue;
        for (int i = 0; i < (int) regions.size(); ++i)
        {
            const auto& region = regions[(size_t) i];
            if (region.label.toLowerCase() == word && std::find (hits.begin(), hits.end(), i) == hits.end())
                hits.push_back (i);
        }
    }
    return hits;
}

bool FolderIndex::loadRegionAudio (int index, std::vector<float>& dest, double& sampleRate, int& onset, int& vowel)
{
    IndexedRegion region;
    juce::String path;
    {
        const juce::ScopedLock guard (lock);
        if (index < 0 || index >= (int) regions.size())
            return false;
        region = regions[(size_t) index];
        if (region.file < 0 || region.file >= (int) files.size())
            return false;
        path = files[(size_t) region.file].path;
    }
    std::vector<float> audio;
    double sr = 48000.0;
    if (! readMono (formats, juce::File (path), audio, sr))
        return false;
    ++diskReads;
    const int a = std::clamp (region.start, 0, (int) audio.size());
    const int b = std::clamp (region.end, a + 1, (int) audio.size());
    dest.assign (audio.begin() + a, audio.begin() + b);
    sampleRate = sr;
    onset = std::clamp (region.onset - a, 0, (int) dest.size() - 1);
    vowel = std::clamp (region.vowel - a, 0, (int) dest.size() - 1);
    return true;
}

juce::String FolderIndex::status() const
{
    const juce::ScopedLock guard (lock);
    return statusText;
}
}
