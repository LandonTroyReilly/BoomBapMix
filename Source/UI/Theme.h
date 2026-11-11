#pragma once

#include <juce_graphics/juce_graphics.h>

namespace bbm::theme
{
inline juce::Colour background() { return juce::Colour::fromRGB (16, 19, 22); }
inline juce::Colour panel() { return juce::Colour::fromRGB (27, 32, 37); }
inline juce::Colour raised() { return juce::Colour::fromRGB (37, 43, 49); }
inline juce::Colour border() { return juce::Colour::fromRGB (52, 58, 65); }
inline juce::Colour text() { return juce::Colour::fromRGB (240, 235, 226); }
inline juce::Colour muted() { return juce::Colour::fromRGB (167, 174, 181); }
inline juce::Colour copper() { return juce::Colour::fromRGB (216, 161, 107); }
inline juce::Colour amber() { return juce::Colour::fromRGB (212, 164, 92); }
inline juce::Colour meter() { return juce::Colour::fromRGB (119, 203, 168); }
inline juce::Colour warn() { return juce::Colour::fromRGB (228, 108, 100); }
}
