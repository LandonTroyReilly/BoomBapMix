#include "UpdateBadge.h"
#include "UI/Theme.h"

namespace boombap
{
namespace
{
class UpdateDrawer : public juce::Component, private juce::Timer
{
public:
    explicit UpdateDrawer (update::Decision decisionIn)
        : decision (std::move (decisionIn))
    {
        title.setFont (juce::Font (juce::FontOptions (18.f)));
        title.setColour (juce::Label::textColourId, bbm::theme::ink());
        addAndMakeVisible (title);

        body.setFont (juce::Font (juce::FontOptions (14.f)));
        body.setColour (juce::Label::textColourId, bbm::theme::ink());
        body.setJustificationType (juce::Justification::topLeft);
        addAndMakeVisible (body);

        note.setText ("Install after closing your DAW, then restart it to load the new plugin.", juce::dontSendNotification);
        note.setFont (juce::Font (juce::FontOptions (13.f)));
        note.setColour (juce::Label::textColourId, bbm::theme::muted());
        addAndMakeVisible (note);

        download.setButtonText ("Download installer");
        download.onClick = [this]
        {
            const auto current = update::Service::instance().current();
            if (current.status != update::Status::updateAvailable)
                return;
            const auto file = current.downloadUrl.fromLastOccurrenceOf ("/", false, false);
            if (! update::isAllowedDownloadUrl (current.downloadUrl, update::queryForThisMachine(), current.tag, file))
                return;
            juce::URL (current.downloadUrl).launchInDefaultBrowser();
        };
        addAndMakeVisible (download);

        check.setButtonText ("Check for updates");
        check.onClick = [this] { update::Service::instance().request (true); };
        addAndMakeVisible (check);

        ignore.setButtonText ("Ignore this version");
        ignore.onClick = [this] { update::Service::instance().ignoreCurrent(); };
        addAndMakeVisible (ignore);

        automatic.setButtonText ("Check automatically");
        automatic.setClickingTogglesState (true);
        automatic.setToggleState (true, juce::dontSendNotification);
        automatic.onClick = [this]
        {
            update::Service::instance().setAutomatic (automatic.getToggleState());
        };
        addAndMakeVisible (automatic);

        beta.setButtonText ("Beta channel");
        beta.setClickingTogglesState (true);
        beta.onClick = [this]
        {
            update::Service::instance().setChannel (beta.getToggleState() ? "beta" : "stable");
        };
        addAndMakeVisible (beta);
        showDecision (decision);
        startTimerHz (4);
        setSize (380, 360);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (bbm::theme::paper());
        g.setColour (bbm::theme::ink());
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 12.f, 2.5f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        title.setBounds (area.removeFromTop (28));
        body.setBounds (area.removeFromTop (88));
        note.setBounds (area.removeFromTop (40));
        download.setBounds (area.removeFromTop (32).reduced (0, 2));
        check.setBounds (area.removeFromTop (32).reduced (0, 2));
        ignore.setBounds (area.removeFromTop (32).reduced (0, 2));
        automatic.setBounds (area.removeFromTop (28));
        beta.setBounds (area.removeFromTop (28));
    }

    void timerCallback() override
    {
        showDecision (update::Service::instance().current());
    }

private:
    void showDecision (const update::Decision& next)
    {
        decision = next;
        title.setText (heading(), juce::dontSendNotification);
        juce::String detail = decision.message;
        if (decision.summary.isNotEmpty())
            detail << (detail.isNotEmpty() ? "\n" : "") << decision.summary;
        body.setText (detail, juce::dontSendNotification);
        const bool ready = decision.status == update::Status::updateAvailable && decision.downloadUrl.isNotEmpty();
        download.setEnabled (ready);
    }

    juce::String shownVersion() const
    {
        return decision.version.isNotEmpty() ? decision.version : juce::String (suiteVersion);
    }

    juce::String heading() const
    {
        return "Version " + shownVersion();
    }

    update::Decision decision;
    juce::Label title, body, note;
    juce::TextButton download, check, ignore, automatic, beta;
};
}

UpdateBadge::UpdateBadge()
{
    setWantsKeyboardFocus (true);
    setTitle ("Suite update");
    setDescription ("Checks the published suite installer. It does not change the loaded plugin.");
    setRepaintsOnMouseActivity (true);
    startTimerHz (2);
}

UpdateBadge::~UpdateBadge()
{
    stopTimer();
}

void UpdateBadge::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.f);
    const bool available = decision.status == update::Status::updateAvailable;
    g.setColour (available ? bbm::theme::coral() : bbm::theme::lemon());
    g.fillRoundedRectangle (bounds, 8.f);
    g.setColour (bbm::theme::ink());
    g.drawRoundedRectangle (bounds, 8.f, isMouseOver() || hasKeyboardFocus (true) ? 2.4f : 1.5f);

    const auto version = decision.version.isNotEmpty() ? decision.version : juce::String (suiteVersion);
    juce::String label = "v" + version;
    if (decision.status == update::Status::updateAvailable)
        label = "UPDATE " + version;
    else if (decision.status == update::Status::checking)
        label = "v" + version;

    g.setFont (juce::Font (juce::FontOptions (12.f)));
    g.drawFittedText (label, getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

void UpdateBadge::timerCallback()
{
    if (! started)
    {
        started = true;
        update::Service::instance().request (false);
    }
    const auto next = update::Service::instance().current();
    if (next.status != decision.status || next.version != decision.version || next.message != decision.message)
    {
        decision = next;
        repaint();
    }
}

void UpdateBadge::mouseUp (const juce::MouseEvent&)
{
    showDrawer();
}

bool UpdateBadge::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
    {
        showDrawer();
        return true;
    }
    return false;
}

void UpdateBadge::showDrawer()
{
    update::Service::instance().request (true);
    auto content = std::make_unique<UpdateDrawer> (update::Service::instance().current());
    content->setSize (380, 360);

    juce::Component* host = this;
    while (host->getParentComponent() != nullptr
           && (host->getWidth() < 420 || host->getHeight() < 320))
        host = host->getParentComponent();

    juce::CallOutBox::launchAsynchronously (std::move (content), *this, host);
}

} // namespace boombap
