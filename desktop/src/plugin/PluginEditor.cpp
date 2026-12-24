#include "PluginEditor.h"
#include <BinaryData.h>
#include "dsp/Text.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace
{
std::optional<juce::WebBrowserComponent::Resource> getResource(const juce::String& url)
{
    auto name = url.fromFirstOccurrenceOf("/", false, false).upToFirstOccurrenceOf("?", false, false);
    if (name.isEmpty()) name = "index.html";

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        if (name == BinaryData::originalFilenames[i])
        {
            int size = 0;
            const auto* data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], size);
            const auto ext = name.fromLastOccurrenceOf(".", false, false);
            const juce::String mime = ext == "html" ? "text/html" : ext == "js" ? "text/javascript"
                                    : ext == "css"  ? "text/css"  : "application/octet-stream";
            return juce::WebBrowserComponent::Resource {
                std::vector<std::byte>((const std::byte*) data, (const std::byte*) data + size), mime };
        }
    return std::nullopt;
}

juce::var cancelled()
{
    auto* o = new juce::DynamicObject();
    o->setProperty("cancelled", true);
    return juce::var(o);
}

bool isStandalone()
{
   #if JucePlugin_Build_Standalone
    return juce::StandalonePluginHolder::getInstance() != nullptr;
   #else
    return false;
   #endif
}
} // namespace

PedalLabEditor::PedalLabEditor(PedalLabProcessor& p)
    : AudioProcessorEditor(p), proc(p), bridge(p), web(makeOptions())
{
    addAndMakeVisible(web);
    bridge.onEvent = [this](const juce::String& name, const juce::var& data) {
        auto* o = new juce::DynamicObject();
        o->setProperty("event", name);
        o->setProperty("data", data);
        web.emitEventIfBrowserIsVisible("pedallab", juce::var(o));
    };
    bridge.startLevels();
    web.goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    setResizable(true, true);
    setResizeLimits(360, 420, 2400, 1600);
    setSize(1000, 640);
}

void PedalLabEditor::resized() { web.setBounds(getLocalBounds()); }

juce::WebBrowserComponent::Options PedalLabEditor::makeOptions()
{
    using Options = juce::WebBrowserComponent::Options;
    auto o = Options {}
                 .withBackend(Options::Backend::webview2)
                 .withWinWebView2Options(Options::WinWebView2 {}.withUserDataFolder(
                     juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("PedalLabWebView")))
                 .withNativeIntegrationEnabled()
                 .withResourceProvider([](const juce::String& url) { return getResource(url); });

    // Funzioni del bridge, uguali per WebView e (Piano 5) WebSocket.
    for (const auto& fn : Bridge::functionNames())
        o = o.withNativeFunction(fn, [this, fn](const juce::Array<juce::var>& args, Completion done) {
            done(bridge.call(fn, args));
        });

    // Funzioni che aprono finestre native: solo dentro l'app.
    o = o.withNativeFunction("chooseAndLoad", [this](const juce::Array<juce::var>& args, Completion done) {
        const auto id = args.isEmpty() ? juce::var() : args[0];
        const auto chain = proc.chain();
        const auto* block = chain.find((int) id - 1);
        const bool nam = block != nullptr && block->type == "nam";
        choose(nam ? tr("Carica cattura NAM") : tr("Carica risposta all'impulso"),
               nam ? "*.nam" : "*.wav;*.aif;*.aiff;*.flac", false,
               [this, id, done](const juce::File& f) { done(bridge.call("loadFile", { id, juce::var(f.getFullPathName()) })); },
               done);
    });
    o = o.withNativeFunction("chooseAndLoadPreset", [this](const juce::Array<juce::var>&, Completion done) {
        choose(tr("Importa preset"), "*.json", false,
               [this, done](const juce::File& f) { done(bridge.call("loadPreset", { juce::var(f.getFullPathName()) })); },
               done);
    });
    o = o.withNativeFunction("chooseAndSavePreset", [this](const juce::Array<juce::var>& args, Completion done) {
        const auto name = args.isEmpty() ? juce::String("Preset") : args[0].toString();
        choose(tr("Esporta preset"), "*.json", true,
               [this, name, done](const juce::File& f) {
                   done(bridge.call("savePreset", { juce::var(f.withFileExtension("json").getFullPathName()), juce::var(name) }));
               },
               done);
    });
    if (isStandalone())
        o = o.withNativeFunction("openAudioSettings", [](const juce::Array<juce::var>&, Completion done) {
           #if JucePlugin_Build_Standalone
            if (auto* holder = juce::StandalonePluginHolder::getInstance()) holder->showAudioSettingsDialog();
           #endif
            done(juce::var(true));
        });
    return o;
}

void PedalLabEditor::choose(const juce::String& title, const juce::String& patterns, bool save,
                            std::function<void(const juce::File&)> onChosen, Completion done)
{
    proc.libraryRoot.createDirectory();
    chooser = std::make_unique<juce::FileChooser>(title, proc.libraryRoot, patterns);
    const int chooserFlags = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                           : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    chooser->launchAsync(chooserFlags, [onChosen, done](const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (f == juce::File()) done(cancelled());
        else onChosen(f);
    });
}

juce::AudioProcessorEditor* PedalLabProcessor::createEditor() { return new PedalLabEditor(*this); }
