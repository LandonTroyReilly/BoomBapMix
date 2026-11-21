#include "Shared/Updates/ReleaseCheck.h"

#include <iostream>

namespace
{
int failures = 0;

void expect (bool ok, const char* name)
{
    std::cout << (ok ? "PASS " : "FAIL ") << name << "\n";
    if (! ok)
        ++failures;
}

boombap::update::Query macQuery()
{
    boombap::update::Query query;
    query.localVersion = "1.1.0";
    query.channel = "stable";
    query.os = "macos";
    query.arch = "arm64";
    query.owner = "LandonTroyReilly";
    query.repo = "BoomBapMix";
    return query;
}

juce::String releaseJson (const juce::String& tag, bool draft, bool prerelease, const juce::String& assetName, const juce::String& url, const juce::String& body)
{
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    root->setProperty ("tag_name", tag);
    root->setProperty ("draft", draft);
    root->setProperty ("prerelease", prerelease);
    root->setProperty ("html_url", "https://github.com/LandonTroyReilly/BoomBapMix/releases/tag/" + tag);
    root->setProperty ("body", body);
    juce::DynamicObject::Ptr asset = new juce::DynamicObject();
    asset->setProperty ("name", assetName);
    asset->setProperty ("browser_download_url", url);
    juce::Array<juce::var> assets;
    assets.add (juce::var (asset.get()));
    root->setProperty ("assets", assets);
    return juce::JSON::toString (juce::var (root.get()));
}

const juce::String kMac14 = "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.4.0/BoomBapEffects-1.4.0-macOS.pkg";
const juce::String kWin14 = "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.4.0/BoomBapEffects-1.4.0-Windows-x64.exe";
}

int main()
{
    using namespace boombap::update;
    expect (compareSemVer (parseSemVer ("1.4.0"), parseSemVer ("1.1.0")) > 0, "newer semver compares higher");
    expect (compareSemVer (parseSemVer ("1.1.0"), parseSemVer ("1.1.0")) == 0, "same semver compares equal");
    expect (compareSemVer (parseSemVer ("suite-v1.2.0"), parseSemVer ("1.2.0-beta.1")) > 0, "a release outranks its beta");
    expect (compareSemVer (parseSemVer ("1.2.0-beta.2"), parseSemVer ("1.2.0-beta.1")) > 0, "beta identifiers are ordered");
    expect (! parseSemVer ("v1.2.0").valid, "tags without suite-v are not accepted by the suite parser when prefixed wrongly");
    expect (parseSemVer ("1.2.0").valid, "plain semver still parses");
    expect (! parseSemVer ("suite-v1.2").valid, "short versions are rejected");

    {
        const auto json = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg", kMac14,
                                        "Installer.\n<script>alert(1)</script> Closes the DAW first.");
        const auto decision = evaluateReleaseJson (json, macQuery(), {});
        expect (decision.status == Status::updateAvailable, "newer stable macOS release is offered");
        expect (decision.downloadUrl == kMac14, "download URL is the release asset");
        expect (decision.version == "1.4.0", "offered version is parsed");
        expect (! decision.summary.contains ("<"), "release text is not HTML");
        expect (decision.summary.contains ("Installer"), "release text keeps the plain summary");
    }

    {
        const auto json = releaseJson ("suite-v1.1.0", false, false, "BoomBapEffects-1.1.0-macOS.pkg",
                                        "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.1.0/BoomBapEffects-1.1.0-macOS.pkg",
                                        "Same");
        const auto decision = evaluateReleaseJson (json, macQuery(), {});
        expect (decision.status == Status::upToDate, "the installed version is current");
        expect (decision.version == "1.1.0", "the published version stays visible");
        expect (decision.message.contains ("Latest version is 1.1.0"), "the panel names the latest version");
    }

    {
        const auto json = releaseJson ("suite-v1.0.0", false, false, "BoomBapEffects-1.0.0-macOS.pkg",
                                        "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.0.0/BoomBapEffects-1.0.0-macOS.pkg",
                                        "Old");
        expect (evaluateReleaseJson (json, macQuery(), {}).status == Status::upToDate, "an older release is not offered");
    }

    {
        const auto json = releaseJson ("1.8.0", false, false, "BoomBapEffects-1.8.0-macOS.pkg",
                                        "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/1.8.0/BoomBapEffects-1.8.0-macOS.pkg",
                                        "Bad");
        expect (evaluateReleaseJson (json, macQuery(), {}).status == Status::rejected, "a malformed tag is refused");
    }

    {
        const auto json = releaseJson ("suite-v1.4.0", true, false, "BoomBapEffects-1.4.0-macOS.pkg", kMac14, "Draft");
        expect (evaluateReleaseJson (json, macQuery(), {}).status == Status::upToDate, "a draft is not offered");
    }

    {
        const auto json = releaseJson ("suite-v1.5.0-beta.1", false, true, "BoomBapEffects-1.5.0-macOS.pkg",
                                        "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.5.0-beta.1/BoomBapEffects-1.5.0-macOS.pkg",
                                        "Beta");
        expect (evaluateReleaseJson (json, macQuery(), {}).status == Status::upToDate, "stable channel hides a prerelease");
        auto beta = macQuery();
        beta.channel = "beta";
        const auto decision = evaluateReleaseJson (json, beta, {});
        expect (decision.status == Status::updateAvailable, "beta channel can see a newer prerelease");
        expect (decision.downloadUrl.contains ("suite-v1.5.0-beta.1"), "beta download stays on that release");
    }

    {
        juce::Array<juce::var> list;
        list.add (juce::JSON::parse (releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg", kMac14, "Stable")));
        list.add (juce::JSON::parse (releaseJson ("suite-v1.3.0-beta.2", false, true, "BoomBapEffects-1.3.0-macOS.pkg",
                                                   "https://github.com/LandonTroyReilly/BoomBapMix/releases/download/suite-v1.3.0-beta.2/BoomBapEffects-1.3.0-macOS.pkg",
                                                   "Older beta")));
        auto beta = macQuery();
        beta.channel = "beta";
        const auto decision = evaluateReleaseJson (juce::JSON::toString (juce::var (list)), beta, {});
        expect (decision.version == "1.4.0" && decision.status == Status::updateAvailable,
                "an older beta does not replace a newer stable");
    }

    {
        const auto json = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-Windows-x64.exe", kWin14, "Windows");
        expect (evaluateReleaseJson (json, macQuery(), {}).status == Status::noCompatibleInstaller,
                "a Windows asset is not offered on Mac");
        auto windows = macQuery();
        windows.os = "windows";
        windows.arch = "x86_64";
        const auto decision = evaluateReleaseJson (json, windows, {});
        expect (decision.status == Status::updateAvailable && decision.downloadUrl == kWin14,
                "Windows x64 gets its own installer");
    }

    {
        const auto evil = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg",
                                        "https://evil.example/BoomBapEffects-1.4.0-macOS.pkg", "Nope");
        expect (evaluateReleaseJson (evil, macQuery(), {}).status == Status::noCompatibleInstaller,
                "a download URL from another host is refused");
        const auto otherRepo = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg",
                                             "https://github.com/other/repo/releases/download/suite-v1.4.0/BoomBapEffects-1.4.0-macOS.pkg",
                                             "Nope");
        expect (evaluateReleaseJson (otherRepo, macQuery(), {}).status == Status::noCompatibleInstaller,
                "a different GitHub repository is refused");
    }

    {
        CacheClock clock;
        clock.ignoredVersion = "1.4.0";
        const auto json = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg", kMac14, "Skip");
        expect (evaluateReleaseJson (json, macQuery(), clock).status == Status::ignored, "an ignored version stays hidden");
    }

    {
        auto offline = macQuery();
        offline.platformOk = false;
        const auto json = releaseJson ("suite-v1.4.0", false, false, "BoomBapEffects-1.4.0-macOS.pkg", kMac14, "OS");
        expect (evaluateReleaseJson (json, offline, {}).status == Status::noCompatibleInstaller,
                "an unsupported platform gets no installer");
    }

    {
        expect (evaluateReleaseJson ("{", macQuery(), {}).status == Status::rejected, "broken JSON is refused");
        expect (evaluateReleaseJson (juce::String::repeatedString ("x", 262145), macQuery(), {}).status == Status::rejected,
                "an oversized response is refused");
    }

    {
        const auto now = 10'000'000'000LL;
        CacheClock clock;
        clock.lastCheckMs = now - (23LL * 60 * 60 * 1000);
        expect (! isCheckDue (clock, now, false), "an automatic check waits a day");
        clock.lastCheckMs = now - (24LL * 60 * 60 * 1000 + 5);
        expect (isCheckDue (clock, now, false), "an automatic check is due after a day");
        clock.jitterMs = 60'000;
        clock.lastCheckMs = now - (24LL * 60 * 60 * 1000);
        expect (! isCheckDue (clock, now, false), "jitter holds the automatic check");
        expect (isCheckDue (clock, now, true), "a manual check ignores the cache");
        clock.automatic = false;
        expect (! isCheckDue (clock, now, false), "automatic checks can be switched off");
        clock.automatic = true;
        clock.backoffUntilMs = now + 1000;
        expect (! isCheckDue (clock, now, false), "errors back off");
    }

    expect (classifyHttp (200, false) == Transport::ok, "HTTP 200 is a release body");
    expect (classifyHttp (304, false) == Transport::notModified, "HTTP 304 reuses the cache");
    expect (classifyHttp (429, false) == Transport::rateLimited, "HTTP 429 backs off");
    expect (classifyHttp (404, false) == Transport::missing, "HTTP 404 means no release");
    expect (classifyHttp (0, true) == Transport::failed, "a dropped connection is offline");
    expect (sanitizeSummary ("<b>Hello</b>\nthere").contains ("Hello") && ! sanitizeSummary ("<b>Hello</b>").contains ("<"),
            "summaries lose markup");

    if (failures == 0)
        std::cout << "ALL UPDATE TESTS PASSED\n";
    else
        std::cout << failures << " UPDATE TESTS FAILED\n";
    return failures == 0 ? 0 : 1;
}
