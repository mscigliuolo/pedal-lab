#include <catch2/catch_test_macros.hpp>
#include <juce_cryptography/juce_cryptography.h>
#include "TestDir.h"
#include "plugin/Updater.h"

namespace
{
juce::String releaseJson(const juce::String& tag, juce::int64 size, const juce::String& sha)
{
    return "{\"tag_name\":\"" + tag + "\",\"body\":\"Novita\\r\\n- una\",\"assets\":[{\"name\":\"altro.zip\",\"size\":3,\"digest\":\"sha256:00\"},"
           "{\"name\":\"PedalLab-Setup.exe\",\"size\":" + juce::String(size) + ",\"digest\":\"sha256:" + sha + "\"}]}";
}
const juce::String kSha = juce::String::repeatedString("ab", 32);
} // namespace

TEST_CASE("updater: versions compare as numbers")
{
    REQUIRE(updater::isNewer("0.10.0", "0.9.9"));
    REQUIRE(updater::isNewer("1.0.0", "0.9.9"));
    REQUIRE_FALSE(updater::isNewer("0.6.0", "0.6.0"));
    REQUIRE_FALSE(updater::isNewer("0.5.9", "0.6.0"));
    REQUIRE_FALSE(updater::isNewer("0.7", "0.6.0"));
    REQUIRE_FALSE(updater::isNewer("", "0.6.0"));
}

TEST_CASE("updater: reads a release and refuses odd ones")
{
    const auto r = updater::parse(releaseJson("v0.7.0", 1234, kSha));
    REQUIRE(r.error.isEmpty());
    REQUIRE(r.version == "0.7.0");
    REQUIRE(r.tag == "v0.7.0");
    REQUIRE(r.size == 1234);
    REQUIRE(r.sha256 == kSha);
    REQUIRE(r.notes == "Novita\n- una");

    REQUIRE(updater::parse("").error.isNotEmpty());
    REQUIRE(updater::parse("<html>").error.isNotEmpty());
    REQUIRE(updater::parse(releaseJson("v0.7.0/../../x", 1234, kSha)).error.isNotEmpty());
    REQUIRE(updater::parse(releaseJson("v0.7.0", 1234, "")).error.isNotEmpty());
    REQUIRE(updater::parse(releaseJson("v0.7.0", 0, kSha)).error.isNotEmpty());
    REQUIRE(updater::parse("{\"tag_name\":\"v0.7.0\",\"assets\":[]}").error.isNotEmpty());
}

TEST_CASE("updater: keeps the download only when it matches the published file")
{
    const auto dir = testdir::root();
    const auto source = dir.getChildFile("pubblicato.exe"), target = dir.getChildFile("PedalLab-Setup.exe");
    source.replaceWithText(juce::String::repeatedString("0123456789", 20000));
    const auto sha = juce::SHA256(source).toHexString();
    double last = 0;
    auto progress = [&](double p) { last = p; return true; };

    auto r = updater::parse(releaseJson("v0.7.0", source.getSize(), sha));
    REQUIRE(updater::download(juce::URL(source), r, target, progress).isEmpty());
    REQUIRE(last == 1.0);
    REQUIRE(target.hasIdenticalContentTo(source));

    target.deleteFile();
    r.sha256 = kSha;
    REQUIRE(updater::download(juce::URL(source), r, target, progress).isNotEmpty());
    r.sha256 = sha;
    for (const int delta : { -1, 1 })
    {
        auto wrong = r;
        wrong.size += delta;
        REQUIRE(updater::download(juce::URL(source), wrong, target, progress).isNotEmpty());
    }
    REQUIRE(updater::download(juce::URL(source), r, target, [](double) { return false; }).isNotEmpty());
    REQUIRE(updater::download(juce::URL(dir.getChildFile("manca.exe")), r, target, progress).isNotEmpty());
    REQUIRE_FALSE(target.existsAsFile());
}
