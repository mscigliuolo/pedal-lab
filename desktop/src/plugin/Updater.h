#pragma once
#include <juce_core/juce_core.h>

// Aggiornamenti dalle Release di GitHub. Funzioni senza stato e bloccanti: vanno chiamate fuori dal thread dei messaggi.
// L'indirizzo dell'installer si costruisce qui dal tag: non si usa mai un indirizzo letto dalla risposta.
namespace updater
{
constexpr const char* kApi = "https://api.github.com/repos/mscigliuolo/pedal-lab/releases/latest";
constexpr const char* kDownloads = "https://github.com/mscigliuolo/pedal-lab/releases/download/";
constexpr const char* kInstaller = "PedalLab-Setup.exe";

struct Release
{
    juce::String error;                // vuoto se la lettura è riuscita
    juce::String version, tag, notes, sha256;
    juce::int64 size = 0;
};

bool isNewer(const juce::String& candidate, const juce::String& current); // "0.10.0" > "0.9.0"
Release parse(const juce::String& json);
Release fetch(const juce::URL& api);

// Scarica in target e controlla dimensione e SHA-256. Restituisce l'errore, vuoto se va bene.
// progress riceve 0…1; se restituisce false il download si ferma.
juce::String download(const juce::URL& from, const Release&, const juce::File& target, const std::function<bool(double)>& progress);
} // namespace updater
