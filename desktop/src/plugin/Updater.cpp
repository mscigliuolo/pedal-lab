#include "Updater.h"
#include <juce_cryptography/juce_cryptography.h>
#include "dsp/Text.h"

namespace updater
{
namespace
{
constexpr juce::int64 kMaxSize = 300 * 1024 * 1024;

std::unique_ptr<juce::InputStream> openStream(const juce::URL& url, int& status)
{
    using Url = juce::URL;
    return url.createInputStream(Url::InputStreamOptions(Url::ParameterHandling::inAddress)
                                     .withConnectionTimeoutMs(10000)
                                     .withNumRedirectsToFollow(5)
                                     .withExtraHeaders("Accept: */*\r\nCache-Control: no-cache")
                                     .withStatusCode(&status));
}

// Solo numeri separati da punti: "0.6.0".
bool validVersion(const juce::String& v)
{
    if (v.length() > 20 || !v.containsOnly("0123456789.")) return false;
    const auto parts = juce::StringArray::fromTokens(v, ".", "");
    return parts.size() == 3 && !parts.contains("");
}
} // namespace

bool isNewer(const juce::String& candidate, const juce::String& current)
{
    if (!validVersion(candidate) || !validVersion(current)) return false;
    const auto a = juce::StringArray::fromTokens(candidate, ".", ""), b = juce::StringArray::fromTokens(current, ".", "");
    for (int i = 0; i < 3; ++i)
        if (a[i].getIntValue() != b[i].getIntValue()) return a[i].getIntValue() > b[i].getIntValue();
    return false;
}

Release parse(const juce::String& json)
{
    Release r;
    const auto v = juce::JSON::parse(json);
    r.tag = v["tag_name"].toString();
    r.version = r.tag.startsWith("v") ? r.tag.substring(1) : r.tag;
    r.notes = v["body"].toString().replace("\r", "").trim().substring(0, 4000);
    if (!validVersion(r.version)) { r.error = tr("la risposta di GitHub non è leggibile"); return r; }
    if (const auto* assets = v["assets"].getArray())
        for (const auto& a : *assets)
            if (a["name"].toString() == kInstaller)
            {
                r.size = (juce::int64) a["size"];
                r.sha256 = a["digest"].toString().fromFirstOccurrenceOf("sha256:", false, true).toLowerCase();
            }
    if (r.size <= 0 || r.size > kMaxSize || r.sha256.length() != 64 || !r.sha256.containsOnly("0123456789abcdef"))
        r.error = tr("in questa versione manca l'installer");
    return r;
}

Release fetch(const juce::URL& api)
{
    int status = 0;
    const auto in = openStream(api, status);
    Release r;
    if (status == 404) r.error = tr("non ci sono ancora versioni pubblicate");
    else if (in == nullptr) r.error = tr("non riesco a collegarmi a GitHub: controlla la connessione");
    else if (status != 0 && status != 200) r.error = tr("GitHub non risponde come previsto (codice ") + juce::String(status) + tr("): riprova più tardi");
    else
    {
        juce::MemoryOutputStream text;
        text.writeFromInputStream(*in, 2 * 1024 * 1024);
        return parse(text.toUTF8());
    }
    return r;
}

juce::String download(const juce::URL& from, const Release& release, const juce::File& target, const std::function<bool(double)>& progress)
{
    int status = 0;
    const auto in = openStream(from, status);
    if (in == nullptr || (status != 0 && status != 200)) return tr("non riesco a scaricare l'aggiornamento: controlla la connessione");

    juce::TemporaryFile temp(target);
    {
        juce::FileOutputStream out(temp.getFile());
        if (!out.openedOk()) return tr("non riesco a scrivere ") + target.getFullPathName();
        juce::HeapBlock<char> buffer(65536);
        juce::int64 total = 0;
        while (total <= release.size)
        {
            const int n = in->read(buffer, 65536);
            if (n <= 0) break;
            if (!out.write(buffer, (size_t) n)) return tr("non riesco a scrivere ") + target.getFullPathName();
            total += n;
            if (!progress((double) total / (double) release.size)) return tr("download interrotto");
        }
        out.flush();
        if (out.getStatus().failed()) return tr("non riesco a scrivere ") + target.getFullPathName();
        if (total != release.size) return tr("il download non è completo: riprova");
    }
    if (juce::SHA256(temp.getFile()).toHexString() != release.sha256)
        return tr("il file scaricato non corrisponde a quello pubblicato: non lo apro");
    return temp.overwriteTargetFileWithTemporary() ? juce::String() : tr("non riesco a scrivere ") + target.getFullPathName();
}
} // namespace updater
