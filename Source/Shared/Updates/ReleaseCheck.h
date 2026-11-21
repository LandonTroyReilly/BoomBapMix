#pragma once

#include "Shared/SuiteInfo.h"

#include <juce_core/juce_core.h>
#include <memory>

namespace boombap::update
{

enum class Status
{
    upToDate,
    updateAvailable,
    noCompatibleInstaller,
    rejected,
    rateLimited,
    offline,
    checking,
    ignored
};

enum class Transport
{
    ok,
    notModified,
    rateLimited,
    missing,
    failed
};

struct Query
{
    juce::String localVersion { suiteVersion };
    juce::String channel { "stable" };
    juce::String os;
    juce::String arch;
    juce::String owner { githubOwner };
    juce::String repo { githubRepo };
    bool platformOk = true;
};

struct Decision
{
    Status status = Status::checking;
    juce::String version;
    juce::String downloadUrl;
    juce::String releaseUrl;
    juce::String summary;
    juce::String message;
    juce::String tag;
};

struct CacheClock
{
    juce::int64 lastCheckMs = 0;
    juce::int64 backoffUntilMs = 0;
    juce::int64 jitterMs = 0;
    bool automatic = true;
    juce::String ignoredVersion;
    juce::String channel { "stable" };
};

struct SemVer
{
    int major = 0;
    int minor = 0;
    int patch = 0;
    juce::String pre;
    bool valid = false;
};

SemVer parseSemVer (juce::String text);
int compareSemVer (const SemVer& a, const SemVer& b) noexcept;
bool isCheckDue (const CacheClock& cache, juce::int64 nowMs, bool manual) noexcept;
Transport classifyHttp (int status, bool connectFailed) noexcept;
juce::String sanitizeSummary (juce::String body);
bool isAllowedDownloadUrl (const juce::String& url, const Query& query, const juce::String& tag, const juce::String& file);
Decision evaluateReleaseJson (const juce::String& json, const Query& query, const CacheClock& cache);
Query queryForThisMachine();

class Service
{
public:
    static Service& instance();

    void request (bool manual);
    Decision current() const;
    void setAutomatic (bool enabled);
    void setChannel (const juce::String& channel);
    void ignoreCurrent();

private:
    Service();
    ~Service();

    struct Worker;
    std::unique_ptr<Worker> worker;
};

} // namespace boombap::update
