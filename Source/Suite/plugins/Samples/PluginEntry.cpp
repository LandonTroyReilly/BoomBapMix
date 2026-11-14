#include <juce_audio_processors/juce_audio_processors.h>
#include "boombap/SamplesProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new boombap::SamplesProcessor();
}
