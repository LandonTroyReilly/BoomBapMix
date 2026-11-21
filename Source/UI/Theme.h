#pragma once

#include <juce_graphics/juce_graphics.h>

namespace bbm::theme
{
inline juce::Colour paper() { return juce::Colour (0xffF8EDCF); }
inline juce::Colour ink() { return juce::Colour (0xff24304A); }
inline juce::Colour coral() { return juce::Colour (0xffF47B68); }
inline juce::Colour lemon() { return juce::Colour (0xffF5C845); }
inline juce::Colour turquoise() { return juce::Colour (0xff54C5B8); }
inline juce::Colour cobalt() { return juce::Colour (0xff5588D9); }
inline juce::Colour plum() { return juce::Colour (0xff8063A9); }
inline juce::Colour grass() { return juce::Colour (0xff84B66C); }

inline juce::Colour background() { return paper(); }
inline juce::Colour panel() { return juce::Colour (0xffF4E6B8); }
inline juce::Colour raised() { return juce::Colour (0xffFFF8E4); }
inline juce::Colour border() { return ink(); }
inline juce::Colour text() { return ink(); }
inline juce::Colour muted() { return juce::Colour (0xff3E4C66); }
inline juce::Colour copper() { return coral(); }
inline juce::Colour amber() { return lemon(); }
inline juce::Colour meter() { return cobalt(); }
inline juce::Colour warn() { return juce::Colour (0xffC62828); }
}
