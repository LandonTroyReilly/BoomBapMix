#include "ReleaseCheck.h"

#include <cmath>
#include <utility>

namespace boombap::update
{
namespace
{
constexpr int kMaxBody = 262144;
constexpr juce::int64 kDayMs = 24LL * 60 * 60 * 1000;
constexpr juce::int64 kBackoffMs = 2LL * 60 * 60 * 1000;

juce::File cacheFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Landon Reilly")
        .getChildFile ("BoomBapEffects")
        .getChildFile ("update-cache.json");
}

int compareIdentifier (const juce::String& a, const juce::String& b)
{
    const bool aNum = a.isNotEmpty() && a.containsOnly ("0123456789");
    const bool bNum = b.isNotEmpty() && b.containsOnly ("0123456789");
    if (aNum && bNum)
        return a.getIntValue() - b.getIntValue();
    if (aNum != bNum)
        return aNum ? -1 : 1;
    return a.compare (b);
}

juce::String numericVersion (const SemVer& version)
{
    return juce::String (version.major) + "." + juce::String (version.minor) + "." + juce::String (version.patch);
}

juce::String expectedAsset (const Query& query, const SemVer& version)
{
    const auto number = numericVersion (version);
    if (query.os == "macos" && query.arch == "arm64")
        return "BoomBapEffects-" + number + "-macOS.pkg";
    if (query.os == "windows" && query.arch == "x86_64")
        return "BoomBapEffects-" + number + "-Windows-x64.exe";
    return {};
}

bool isPrerelease (const juce::var& release, const SemVer& version)
{
    if (release.getProperty ("prerelease", false))
        return true;
    return version.pre.isNotEmpty();
}

Decision rejectedDecision (const juce::String& message)
{
    Decision decision;
    decision.status = Status::rejected;
    decision.message = message;
    return decision;
}

juce::var loadCacheVar()
{
    const auto file = cacheFile();
    if (! file.existsAsFile())
        return {};
    const auto text = file.loadFileAsString();
    if (text.length() > kMaxBody)
        return {};
    return juce::JSON::parse (text);
}

void saveCacheVar (juce::var value)
{
    auto file = cacheFile();
    file.getParentDirectory().createDirectory();
    file.replaceWithText (juce::JSON::toString (value));
}

CacheClock clockFromVar (const juce::var& value)
{
    CacheClock clock;
    clock.lastCheckMs = (juce::int64) value.getProperty ("lastCheckMs", (juce::int64) 0);
    clock.backoffUntilMs = (juce::int64) value.getProperty ("backoffUntilMs", (juce::int64) 0);
    clock.jitterMs = (juce::int64) value.getProperty ("jitterMs", (juce::int64) 0);
    clock.automatic = value.getProperty ("automatic", true);
    clock.ignoredVersion = value.getProperty ("ignored", {}).toString();
    clock.channel = value.getProperty ("channel", "stable").toString();
    if (clock.channel != "beta")
        clock.channel = "stable";
    return clock;
}
}

SemVer parseSemVer (juce::String text)
{
    SemVer version;
    text = text.trim();
    if (text.startsWith ("suite-v"))
        text = text.fromFirstOccurrenceOf ("suite-v", false, false);
    if (text.containsChar ('+') || text.containsChar ('/') || text.containsChar (' '))
        return version;

    juce::String pre;
    if (text.containsChar ('-'))
    {
        pre = text.fromFirstOccurrenceOf ("-", false, false);
        text = text.upToFirstOccurrenceOf ("-", false, false);
        if (pre.isEmpty() || pre.containsAnyOf ("+/ ?#"))
            return version;
    }

    const auto parts = juce::StringArray::fromTokens (text, ".", "");
    if (parts.size() != 3)
        return version;
    for (auto part : parts)
        if (part.isEmpty() || ! part.containsOnly ("0123456789"))
            return version;

    version.major = parts[0].getIntValue();
    version.minor = parts[1].getIntValue();
    version.patch = parts[2].getIntValue();
    version.pre = pre;
    version.valid = true;
    return version;
}

int compareSemVer (const SemVer& a, const SemVer& b) noexcept
{
    if (a.major != b.major)
        return a.major > b.major ? 1 : -1;
    if (a.minor != b.minor)
        return a.minor > b.minor ? 1 : -1;
    if (a.patch != b.patch)
        return a.patch > b.patch ? 1 : -1;
    if (a.pre.isEmpty() && b.pre.isEmpty())
        return 0;
    if (a.pre.isEmpty())
        return 1;
    if (b.pre.isEmpty())
        return -1;

    const auto left = juce::StringArray::fromTokens (a.pre, ".", "");
    const auto right = juce::StringArray::fromTokens (b.pre, ".", "");
    const int count = std::max (left.size(), right.size());
    for (int i = 0; i < count; ++i)
    {
        if (i >= left.size())
            return -1;
        if (i >= right.size())
            return 1;
        const int compared = compareIdentifier (left[i], right[i]);
        if (compared != 0)
            return compared > 0 ? 1 : -1;
    }
    return 0;
}

bool isCheckDue (const CacheClock& cache, juce::int64 nowMs, bool manual) noexcept
{
    if (manual)
        return true;
    if (! cache.automatic)
        return false;
    if (nowMs < cache.backoffUntilMs)
        return false;
    return nowMs - cache.lastCheckMs >= kDayMs + std::max<juce::int64> (0, cache.jitterMs);
}

Transport classifyHttp (int status, bool connectFailed) noexcept
{
    if (connectFailed)
        return Transport::failed;
    if (status == 200)
        return Transport::ok;
    if (status == 304)
        return Transport::notModified;
    if (status == 403 || status == 429)
        return Transport::rateLimited;
    if (status == 404)
        return Transport::missing;
    return Transport::failed;
}

juce::String sanitizeSummary (juce::String body)
{
    juce::String clean;
    bool skipping = false;
    for (auto character : body)
    {
        if (character == '<')
        {
            skipping = true;
            continue;
        }
        if (character == '>')
        {
            skipping = false;
            clean << ' ';
            continue;
        }
        if (skipping)
            continue;
        if (character == '\r' || character == '\n' || character == '\t')
            character = ' ';
        if (character < 32)
            continue;
        clean << character;
    }

    while (clean.contains ("  "))
        clean = clean.replace ("  ", " ");
    clean = clean.trim();
    if (clean.length() > 280)
        clean = clean.substring (0, 277) + "...";
    return clean;
}

bool isAllowedDownloadUrl (const juce::String& url, const Query& query, const juce::String& tag, const juce::String& file)
{
    if (tag.isEmpty() || file.isEmpty() || tag.containsAnyOf ("/?# ") || file.containsAnyOf ("/?# "))
        return false;
    const auto expected = "https://github.com/" + query.owner + "/" + query.repo
                        + "/releases/download/" + tag + "/" + file;
    return url == expected;
}

Decision evaluateReleaseJson (const juce::String& json, const Query& query, const CacheClock& cache)
{
    if (json.length() > kMaxBody)
        return rejectedDecision ("Release response is too large.");

    const auto parsed = juce::JSON::parse (json);
    if (parsed.isVoid() || parsed.isUndefined())
        return rejectedDecision ("Release response is not valid JSON.");

    juce::Array<juce::var> releases;
    if (auto* array = parsed.getArray())
    {
        for (const auto& item : *array)
            releases.add (item);
    }
    else if (parsed.getDynamicObject() != nullptr)
    {
        releases.add (parsed);
    }
    else
    {
        return rejectedDecision ("Release response has an unexpected shape.");
    }

    const auto local = parseSemVer (query.localVersion);
    if (! local.valid)
        return rejectedDecision ("The installed suite version is not valid.");

    const bool beta = query.channel == "beta";
    const juce::var* chosen = nullptr;
    SemVer chosenVersion;
    int malformedTags = 0;

    for (const auto& release : releases)
    {
        if (release.getDynamicObject() == nullptr)
            continue;
        if (release.getProperty ("draft", false))
            continue;

        const auto tag = release.getProperty ("tag_name", {}).toString();
        const auto version = parseSemVer (tag);
        if (! version.valid || ! tag.startsWith ("suite-v"))
        {
            if (tag.isNotEmpty())
                ++malformedTags;
            continue;
        }
        if (! beta && isPrerelease (release, version))
            continue;
        if (chosen != nullptr && compareSemVer (version, chosenVersion) <= 0)
            continue;
        chosen = &release;
        chosenVersion = version;
    }

    if (chosen == nullptr)
    {
        if (malformedTags > 0)
            return rejectedDecision ("Release tag is not a suite version.");
        Decision decision;
        decision.status = Status::upToDate;
        decision.version = numericVersion (local);
        decision.message = "No published suite release.";
        return decision;
    }

    if (compareSemVer (chosenVersion, local) <= 0)
    {
        Decision decision;
        decision.status = Status::upToDate;
        decision.version = numericVersion (chosenVersion);
        decision.tag = chosen->getProperty ("tag_name", {}).toString();
        decision.message = "Latest version is " + decision.version + ". You are running " + numericVersion (local) + ".";
        return decision;
    }

    const auto remoteNumber = numericVersion (chosenVersion);
    if (cache.ignoredVersion.isNotEmpty() && parseSemVer (cache.ignoredVersion).valid
        && compareSemVer (parseSemVer (cache.ignoredVersion), chosenVersion) == 0)
    {
        Decision decision;
        decision.status = Status::ignored;
        decision.version = remoteNumber;
        decision.tag = chosen->getProperty ("tag_name", {}).toString();
        decision.message = "Version " + remoteNumber + " is ignored on this machine.";
        return decision;
    }

    if (! query.platformOk)
    {
        Decision decision;
        decision.status = Status::noCompatibleInstaller;
        decision.version = remoteNumber;
        decision.message = "This Mac or PC is outside the published installer set.";
        return decision;
    }

    const auto file = expectedAsset (query, chosenVersion);
    const auto tag = chosen->getProperty ("tag_name", {}).toString();
    juce::String download;
    if (auto* assets = chosen->getProperty ("assets", {}).getArray())
    {
        for (const auto& asset : *assets)
        {
            if (asset.getProperty ("name", {}).toString() != file)
                continue;
            const auto url = asset.getProperty ("browser_download_url", {}).toString();
            if (isAllowedDownloadUrl (url, query, tag, file))
                download = url;
        }
    }

    const auto releaseUrl = "https://github.com/" + query.owner + "/" + query.repo + "/releases/tag/" + tag;
    const auto postedUrl = chosen->getProperty ("html_url", {}).toString();

    if (file.isEmpty() || download.isEmpty())
    {
        Decision decision;
        decision.status = Status::noCompatibleInstaller;
        decision.version = remoteNumber;
        decision.tag = tag;
        decision.releaseUrl = postedUrl == releaseUrl ? postedUrl : juce::String();
        decision.summary = sanitizeSummary (chosen->getProperty ("body", {}).toString());
        decision.message = "The new release has no installer for this system.";
        return decision;
    }

    Decision decision;
    decision.status = Status::updateAvailable;
    decision.version = remoteNumber;
    decision.tag = tag;
    decision.downloadUrl = download;
    decision.releaseUrl = postedUrl == releaseUrl ? postedUrl : releaseUrl;
    decision.summary = sanitizeSummary (chosen->getProperty ("body", {}).toString());
    decision.message = "Suite " + remoteNumber + " is published. You are running " + numericVersion (local) + ".";
    return decision;
}

Query queryForThisMachine()
{
    Query query;
    const auto system = juce::SystemStats::getOperatingSystemType();
    if ((system & juce::SystemStats::Windows) != 0)
        query.os = "windows";
    else if ((system & juce::SystemStats::MacOSX) != 0)
        query.os = "macos";
    else
        query.os = "other";

#if defined(__aarch64__) || defined(_M_ARM64)
    query.arch = "arm64";
#else
    query.arch = "x86_64";
#endif
    query.platformOk = query.os == "macos" || query.os == "windows";
    return query;
}

struct Service::Worker : private juce::Thread
{
    Worker() : juce::Thread ("BoomBapUpdates") {}
    ~Worker() override { stopThread (2000); }

    void request (bool manual)
    {
        const juce::ScopedLock guard (lock);
        const auto clock = clockFromVar (loadCacheVar());
        const auto now = juce::Time::currentTimeMillis();
        if (! isCheckDue (clock, now, manual))
        {
            if (decision.status == Status::checking)
                decision = decisionFromCache (loadCacheVar());
            return;
        }
        if (isThreadRunning())
            return;
        manualRequest = manual;
        decision.status = Status::checking;
        decision.message = "Checking GitHub for a newer suite.";
        if (! startThread())
        {
            decision.status = Status::offline;
            decision.message = "The version check did not start.";
        }
    }

    Decision snapshot() const
    {
        const juce::ScopedLock guard (lock);
        return decision;
    }

    void setAutomatic (bool enabled)
    {
        auto value = loadCacheVar();
        if (value.getDynamicObject() == nullptr)
            value = new juce::DynamicObject();
        value.getDynamicObject()->setProperty ("automatic", enabled);
        saveCacheVar (value);
    }

    void setChannel (const juce::String& channel)
    {
        auto value = loadCacheVar();
        if (value.getDynamicObject() == nullptr)
            value = new juce::DynamicObject();
        value.getDynamicObject()->setProperty ("channel", channel == "beta" ? "beta" : "stable");
        saveCacheVar (value);
    }

    void ignoreCurrent()
    {
        Decision copy;
        {
            const juce::ScopedLock guard (lock);
            copy = decision;
        }
        if (copy.version.isEmpty())
            return;
        auto value = loadCacheVar();
        if (value.getDynamicObject() == nullptr)
            value = new juce::DynamicObject();
        value.getDynamicObject()->setProperty ("ignored", copy.version);
        saveCacheVar (value);
        const juce::ScopedLock guard (lock);
        decision.status = Status::ignored;
        decision.message = "Version " + copy.version + " is ignored on this machine.";
        decision.downloadUrl.clear();
    }

    void run() override
    {
        juce::InterProcessLock processLock ("BoomBapEffectsUpdateCheck");
        if (! processLock.enter (300))
            return;

        auto clock = clockFromVar (loadCacheVar());
        const auto now = juce::Time::currentTimeMillis();
        const bool manual = manualRequest.load();
        if (! isCheckDue (clock, now, manual))
            return;

        Query query = queryForThisMachine();
        query.channel = clock.channel;
        const auto url = juce::URL ("https://api.github.com/repos/" + query.owner + "/" + query.repo + "/releases?per_page=20");
        juce::WebInputStream stream (url, false);
        stream.withConnectionTimeout (3000);
        stream.withNumRedirectsToFollow (2);
        stream.withExtraHeaders ("User-Agent: BoomBapEffects\r\nAccept: application/vnd.github+json\r\n");

        Decision next;
        const bool connected = stream.connect (nullptr);
        const auto transport = classifyHttp (stream.getStatusCode(), ! connected || threadShouldExit());
        if (transport == Transport::rateLimited)
        {
            next.status = Status::rateLimited;
            next.message = "GitHub rate limit. The plugins keep working.";
            clock.backoffUntilMs = now + kBackoffMs;
        }
        else if (transport == Transport::missing)
        {
            next.status = Status::upToDate;
            next.version = query.localVersion;
            next.message = "No published suite release.";
        }
        else if (transport == Transport::notModified)
        {
            next = decisionFromCache (loadCacheVar());
        }
        else if (transport != Transport::ok)
        {
            next.status = Status::offline;
            next.message = "No connection. Audio is unchanged.";
            clock.backoffUntilMs = now + kBackoffMs;
        }
        else
        {
            juce::MemoryOutputStream body;
            char chunk[4096];
            while (body.getDataSize() < (size_t) kMaxBody)
            {
                if (threadShouldExit())
                    return;
                const int read = stream.read (chunk, (int) sizeof (chunk));
                if (read <= 0)
                    break;
                body.write (chunk, (size_t) read);
            }
            if (body.getDataSize() >= (size_t) kMaxBody)
            {
                next = rejectedDecision ("Release response is too large.");
            }
            else
            {
                next = evaluateReleaseJson (body.toString(), query, clock);
                if (next.status == Status::rejected)
                    clock.backoffUntilMs = now + kBackoffMs;
            }
        }

        clock.lastCheckMs = now;
        if (clock.jitterMs <= 0)
            clock.jitterMs = (juce::int64) (juce::Random::getSystemRandom().nextInt (30 * 60 * 1000));

        auto stored = loadCacheVar();
        if (stored.getDynamicObject() == nullptr)
            stored = new juce::DynamicObject();
        auto* object = stored.getDynamicObject();
        object->setProperty ("lastCheckMs", clock.lastCheckMs);
        object->setProperty ("backoffUntilMs", clock.backoffUntilMs);
        object->setProperty ("jitterMs", clock.jitterMs);
        object->setProperty ("automatic", clock.automatic);
        object->setProperty ("ignored", clock.ignoredVersion);
        object->setProperty ("channel", clock.channel);
        object->setProperty ("status", (int) next.status);
        object->setProperty ("version", next.version);
        object->setProperty ("downloadUrl", next.downloadUrl);
        object->setProperty ("releaseUrl", next.releaseUrl);
        object->setProperty ("summary", next.summary);
        object->setProperty ("message", next.message);
        object->setProperty ("tag", next.tag);
        saveCacheVar (stored);

        const juce::ScopedLock guard (lock);
        decision = std::move (next);
    }

    Decision decisionFromCache (const juce::var& value) const
    {
        Decision cached;
        const int status = (int) value.getProperty ("status", (int) Status::upToDate);
        cached.status = status >= 0 && status <= (int) Status::ignored ? (Status) status : Status::upToDate;
        cached.version = value.getProperty ("version", {}).toString();
        cached.downloadUrl = value.getProperty ("downloadUrl", {}).toString();
        cached.releaseUrl = value.getProperty ("releaseUrl", {}).toString();
        cached.summary = value.getProperty ("summary", {}).toString();
        cached.message = value.getProperty ("message", "Check for a published suite installer.").toString();
        cached.tag = value.getProperty ("tag", {}).toString();
        if (cached.downloadUrl.isNotEmpty())
        {
            Query query = queryForThisMachine();
            const auto file = cached.downloadUrl.fromLastOccurrenceOf ("/", false, false);
            if (! isAllowedDownloadUrl (cached.downloadUrl, query, cached.tag, file))
                cached.downloadUrl.clear();
        }
        return cached;
    }

    mutable juce::CriticalSection lock;
    Decision decision;
    std::atomic<bool> manualRequest { false };
};

Service& Service::instance()
{
    static Service service;
    return service;
}

Service::Service() : worker (std::make_unique<Worker>()) {}
Service::~Service() = default;

void Service::request (bool manual) { worker->request (manual); }
Decision Service::current() const { return worker->snapshot(); }
void Service::setAutomatic (bool enabled) { worker->setAutomatic (enabled); }
void Service::setChannel (const juce::String& channel) { worker->setChannel (channel); }
void Service::ignoreCurrent() { worker->ignoreCurrent(); }

} // namespace boombap::update
