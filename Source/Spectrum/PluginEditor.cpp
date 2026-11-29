#include "PluginProcessor.h"

#include "Shared/UI/HostViewRecovery.h"
#include "Shared/UI/UpdateBadge.h"
#include "UI/Chassis.h"
#include "UI/LookAndFeel.h"
#include "UI/Theme.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
constexpr float minHz = 20.f;
constexpr float maxHz = 20000.f;
constexpr float floorDb = -78.f;
constexpr float ceilDb = 6.f;

float hzAt (float t)
{
    return minHz * std::pow (maxHz / minHz, t);
}

int binForHz (float hz, double sr)
{
    const int bin = (int) std::lround (hz * (double) BoomBapSpectrumAudioProcessor::fftSize / sr);
    return std::clamp (bin, 1, BoomBapSpectrumAudioProcessor::spectrumBins - 1);
}

juce::String hzText (float hz)
{
    if (hz < 1000.f)
        return juce::String (hz, hz < 100.f ? 1 : 0) + " Hz";
    return juce::String (hz / 1000.f, hz < 10000.f ? 2 : 1) + " kHz";
}
}

class BoomBapSpectrumAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BoomBapSpectrumAudioProcessorEditor (BoomBapSpectrumAudioProcessor& p)
        : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&lookAndFeel);
        setResizable (true, true);
        setResizeLimits (860, 520, 1800, 1100);
        setSize (1100, 680);
        title.setText ("BoomBap Master Spectrum", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        title.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        title.setFont (juce::Font (juce::FontOptions (20.f).withStyle ("Bold")));
        title.setMinimumHorizontalScale (0.6f);
        addAndMakeVisible (title);
        addAndMakeVisible (updateBadge);
        for (int i = 0; i < processor.getFactoryPresetCount(); ++i)
            preset.addItem (processor.getProgramName (i), i + 1);
        preset.setSelectedItemIndex (processor.getFactoryPresetIndex(), juce::dontSendNotification);
        preset.setJustificationType (juce::Justification::centredLeft);
        preset.setColour (juce::ComboBox::textColourId, bbm::theme::ink());
        preset.setColour (juce::ComboBox::backgroundColourId, bbm::theme::raised());
        preset.onChange = [this] { processor.loadFactoryPreset (preset.getSelectedItemIndex()); };
        addAndMakeVisible (preset);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("sp.listen")))
            listen.addItemList (choice->choices, 1);
        addAndMakeVisible (listen);
        listenAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "sp.listen", listen);
        match.setClickingTogglesState (true);
        match.setTooltip ("Keep the spectrum listen as loud as the dry signal. Input and Output still change the level.");
        addAndMakeVisible (match);
        matchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "sp.levelMatch", match);
        const char* ids[] = { "sp.input", "sp.mix", "sp.output" };
        const char* names[] = { "Input", "Mix", "Output" };
        juce::Slider* knobs[] = { &input, &mix, &output };
        for (int i = 0; i < 3; ++i)
        {
            knobs[i]->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knobs[i]->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
            styleSliderReadout (*knobs[i], &lookAndFeel);
            levelLabel[i].setText (names[i], juce::dontSendNotification);
            levelLabel[i].setJustificationType (juce::Justification::centred);
            levelLabel[i].setColour (juce::Label::textColourId, bbm::theme::muted());
            addAndMakeVisible (*knobs[i]);
            addAndMakeVisible (levelLabel[i]);
            levelAttachment[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, ids[i], *knobs[i]);
        }
        startTimerHz (30);
    }

    ~BoomBapSpectrumAudioProcessorEditor() override { releaseEditorLookAndFeel (*this); }

    void paint (juce::Graphics& g) override
    {
        bbm::chassis::paintPlate (g, getLocalBounds());
        auto plot = plotArea().toFloat();
        g.setColour (bbm::theme::panel());
        g.fillRoundedRectangle (plot, 10.f);

        const float top = plot.getY();
        const float bottom = plot.getBottom();
        const float left = plot.getX();
        const float right = plot.getRight();

        g.setFont (juce::Font (juce::FontOptions (11.f)));
        for (float db = ceilDb; db >= floorDb; db -= 12.f)
        {
            const float y = yForDb (db, plot);
            g.setColour (db == 0.f ? bbm::theme::text().withAlpha (0.35f) : bbm::theme::border());
            g.drawHorizontalLine ((int) y, left, right);
            g.setColour (db == 0.f ? bbm::theme::text() : bbm::theme::muted());
            g.drawText (juce::String ((int) db), (int) plot.getX() - 46, (int) y - 8, 40, 16, juce::Justification::right);
        }

        const float marks[] = { 30.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f };
        for (float hz : marks)
        {
            const float x = xForHz (hz, plot);
            g.setColour (bbm::theme::border());
            g.drawVerticalLine ((int) x, top, bottom);
            g.setColour (bbm::theme::muted());
            g.drawText (hzText (hz), (int) x - 28, (int) bottom + 4, 56, 14, juce::Justification::centred);
        }

        if (haveFrame)
        {
            const double sr = std::max (1000.0, processor.spectrumSampleRate());
            const struct { float lo; float hi; } edges[BoomBapSpectrumAudioProcessor::bandCount] = {
                { 20.f, 35.f }, { 35.f, 60.f }, { 60.f, 100.f }, { 100.f, 180.f }, { 180.f, 350.f },
                { 350.f, 700.f }, { 700.f, 1500.f }, { 1500.f, 4000.f }, { 4000.f, 8000.f },
                { 8000.f, 12000.f }, { 12000.f, 20000.f }
            };
            for (int band = 0; band < BoomBapSpectrumAudioProcessor::bandCount; ++band)
            {
                if (! processor.bandRed (band))
                    continue;
                const float x0 = xForHz (edges[band].lo, plot);
                const float x1 = xForHz (edges[band].hi, plot);
                g.setColour (bbm::theme::warn().withAlpha (0.18f));
                g.fillRect (x0, top, x1 - x0, bottom - top);
            }

            juce::Path leftFill, leftLine, rightLine, peakLine;
            bool started = false;
            const int width = std::max (2, (int) plot.getWidth());
            for (int column = 0; column < width; ++column)
            {
                const float t0 = (float) column / (float) width;
                const float t1 = (float) (column + 1) / (float) width;
                const int b0 = binForHz (hzAt (t0), sr);
                const int b1 = std::max (b0, binForHz (hzAt (t1), sr));
                float leftDb = floorDb, rightDb = floorDb, peakDb = floorDb;
                for (int bin = b0; bin <= b1 && bin < BoomBapSpectrumAudioProcessor::spectrumBins; ++bin)
                {
                    leftDb = std::max (leftDb, frame.left[bin]);
                    rightDb = std::max (rightDb, frame.right[bin]);
                    peakDb = std::max (peakDb, frame.peak[bin]);
                }
                const float x = left + (float) column;
                const float yL = yForDb (leftDb, plot);
                const float yR = yForDb (rightDb, plot);
                const float yP = yForDb (peakDb, plot);
                if (! started)
                {
                    leftFill.startNewSubPath (x, bottom);
                    leftFill.lineTo (x, yL);
                    leftLine.startNewSubPath (x, yL);
                    rightLine.startNewSubPath (x, yR);
                    peakLine.startNewSubPath (x, yP);
                    started = true;
                }
                else
                {
                    leftFill.lineTo (x, yL);
                    leftLine.lineTo (x, yL);
                    rightLine.lineTo (x, yR);
                    peakLine.lineTo (x, yP);
                }
            }
            leftFill.lineTo (right, bottom);
            leftFill.closeSubPath();
            g.saveState();
            g.reduceClipRegion (plot.toNearestInt());
            g.setGradientFill (juce::ColourGradient (bbm::theme::copper().withAlpha (0.55f), left, top,
                                                     bbm::theme::copper().withAlpha (0.05f), left, bottom, false));
            g.fillPath (leftFill);
            g.setColour (bbm::theme::text().withAlpha (0.45f));
            g.strokePath (peakLine, juce::PathStrokeType (1.f));
            g.setColour (bbm::theme::meter());
            g.strokePath (rightLine, juce::PathStrokeType (1.4f));
            g.setColour (bbm::theme::copper());
            g.strokePath (leftLine, juce::PathStrokeType (1.8f));
            g.restoreState();

            g.setFont (juce::Font (juce::FontOptions (12.f)));
            for (const auto& pin : pins)
            {
                const float x = xForHz (pin.hz, plot);
                const float y = yForDb (pin.db, plot);
                g.setColour (bbm::theme::text());
                g.fillEllipse (x - 3.5f, y - 3.5f, 7.f, 7.f);
                const float stemTop = std::clamp (y - 28.f, top + 16.f, bottom);
                g.drawLine (x, y, x, stemTop, 1.f);
                g.setColour (bbm::theme::text());
                g.drawText (hzText (pin.hz), (int) x - 36, (int) std::clamp (y - 44.f, top + 2.f, bottom - 16.f), 72, 14, juce::Justification::centred);
            }
        }

        g.setColour (bbm::theme::copper());
        g.fillRect (left + 10.f, top + 10.f, 10.f, 3.f);
        g.setColour (bbm::theme::muted());
        g.drawText ("Left", (int) left + 24, (int) top + 4, 40, 14, juce::Justification::left);
        g.setColour (bbm::theme::meter());
        g.fillRect (left + 68.f, top + 10.f, 10.f, 3.f);
        g.setColour (bbm::theme::muted());
        g.drawText ("Right", (int) left + 82, (int) top + 4, 46, 14, juce::Justification::left);
        g.drawText ("0 dB", (int) right - 52, (int) yForDb (0.f, plot) - 16, 44, 14, juce::Justification::right);

        if (hovering && plot.contains (hover))
        {
            const float t = (hover.x - left) / std::max (1.f, plot.getWidth());
            const float hz = hzAt (std::clamp (t, 0.f, 1.f));
            const double sr = std::max (1000.0, processor.spectrumSampleRate());
            const int bin = binForHz (hz, sr);
            const float db = haveFrame ? std::max (frame.left[bin], frame.right[bin]) : floorDb;
            g.setColour (bbm::theme::text().withAlpha (0.7f));
            g.drawVerticalLine ((int) hover.x, top, bottom);
            g.setColour (bbm::theme::panel().withAlpha (0.92f));
            g.fillRoundedRectangle (hover.x + 8.f, hover.y - 28.f, 118.f, 22.f, 4.f);
            g.setColour (bbm::theme::text());
            g.drawText (hzText (hz) + "   " + juce::String (db, 1) + " dB",
                        (int) hover.x + 8, (int) hover.y - 28, 118, 22, juce::Justification::centred);
        }
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        auto header = area.removeFromTop (40);
        updateBadge.setBounds (header.removeFromRight (160).reduced (4, 4));
        match.setBounds (header.removeFromRight (140).reduced (8, 2));
        listen.setBounds (header.removeFromRight (160).reduced (8, 2));
        title.setBounds (header.reduced (0, 2));
        title.toFront (false);
        preset.setBounds (area.removeFromTop (44).reduced (0, 4));
        preset.toFront (false);
        auto levels = area.removeFromTop (156);
        juce::Slider* knobs[] = { &input, &mix, &output };
        const int knobWidth = levels.getWidth() / 3;
        for (int i = 0; i < 3; ++i)
        {
            auto cell = levels.removeFromLeft (knobWidth).reduced (12, 0);
            levelLabel[i].setBounds (cell.removeFromBottom (16));
            const int side = juce::jmin (cell.getWidth(), cell.getHeight(), 132);
            knobs[i]->setBounds (cell.withSizeKeepingCentre (side, side));
        }
        plotBounds = area;
        plotBounds.removeFromLeft (52);
        plotBounds.removeFromRight (8);
        plotBounds.removeFromBottom (26);
    }

    void mouseMove (const juce::MouseEvent& event) override
    {
        hover = event.position;
        hovering = plotArea().toFloat().contains (hover);
        repaint();
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        hovering = false;
        repaint();
    }

private:
    juce::Rectangle<int> plotArea() const
    {
        return plotBounds;
    }

    static float xForHz (float hz, juce::Rectangle<float> plot)
    {
        const float t = std::log (std::clamp (hz, minHz, maxHz) / minHz) / std::log (maxHz / minHz);
        return plot.getX() + t * plot.getWidth();
    }

    static float yForDb (float db, juce::Rectangle<float> plot)
    {
        const float t = (std::clamp (db, floorDb, ceilDb) - floorDb) / (ceilDb - floorDb);
        return plot.getBottom() - t * plot.getHeight();
    }

    void timerCallback() override
    {
        haveFrame = processor.copySpectrum (frame);
        pins.clear();
        if (haveFrame)
        {
            const double sr = std::max (1000.0, processor.spectrumSampleRate());
            const int start = binForHz (minHz, sr);
            const int end = binForHz (maxHz, sr);
            struct Candidate { float hz; float db; int bin; };
            std::vector<Candidate> found;
            for (int bin = start + 2; bin < end - 2; ++bin)
            {
                const float db = std::max (frame.left[bin], frame.right[bin]);
                if (db < -62.f)
                    continue;
                if (db < frame.peak[bin] - 8.f)
                    continue;
                const bool local = db >= std::max (frame.left[bin - 1], frame.right[bin - 1])
                                && db > std::max (frame.left[bin + 1], frame.right[bin + 1]);
                if (! local)
                    continue;
                const float hz = (float) ((double) bin * sr / (double) BoomBapSpectrumAudioProcessor::fftSize);
                bool near = false;
                for (const auto& earlier : found)
                    if (std::abs (std::log (hz / earlier.hz)) < 0.18f)
                        near = true;
                if (near)
                    continue;
                found.push_back ({ hz, db, bin });
            }
            std::sort (found.begin(), found.end(), [] (const Candidate& a, const Candidate& b) { return a.db > b.db; });
            if (found.size() > 6)
                found.resize (6);
            for (const auto& candidate : found)
                pins.push_back ({ candidate.hz, candidate.db });
        }
        repaint();
    }

    juce::Rectangle<int> plotBounds;
    BoomBapSpectrumAudioProcessor& processor;
    BoomLookAndFeel lookAndFeel;
    boombap::UpdateBadge updateBadge;
    juce::Label title;
    juce::Label levelLabel[3];
    juce::Slider input, mix, output;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment[3];
    juce::ComboBox preset, listen;
    juce::TextButton match { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> matchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> listenAttachment;
    BoomBapSpectrumAudioProcessor::SpectrumFrame frame {};
    bool haveFrame = false;
    struct Pin { float hz; float db; };
    std::vector<Pin> pins;
    juce::Point<float> hover;
    bool hovering = false;
    bbm::HostViewRecovery hostViewRecovery { *this };
};

juce::AudioProcessorEditor* BoomBapSpectrumAudioProcessor::createEditor()
{
    return new BoomBapSpectrumAudioProcessorEditor (*this);
}

bool BoomBapSpectrumAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomBapSpectrumAudioProcessor();
}
