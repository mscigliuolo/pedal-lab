#include "PresetLibrary.h"
#include "dsp/Text.h"

PresetLibrary::Entry PresetLibrary::entry(int n) const
{
    const auto f = fileFor(n);
    if (!f.existsAsFile()) return {};
    const auto r = loadPresetFile(f, folder);
    if (!r.ok) return { State::broken, {}, false };
    return { State::ok, r.name, r.chain.grid };
}

juce::String PresetLibrary::write(int n, const Chain& c, const juce::String& name)
{
    if (!valid(n)) return tr("spazio non valido");
    const auto f = fileFor(n);
    // replaceWithText scrive un file temporaneo e poi lo scambia: se manca spazio il vecchio preset resta.
    if (folder.createDirectory().failed() || !f.replaceWithText(juce::JSON::toString(presetToJson(c, name))))
        return tr("non riesco a scrivere ") + f.getFullPathName();
    return {};
}

juce::String PresetLibrary::rename(int n, const juce::String& name)
{
    if (!valid(n) || !fileFor(n).existsAsFile()) return tr("questo spazio è vuoto");
    const auto r = loadPresetFile(fileFor(n), folder);
    if (!r.ok) return r.error;
    return write(n, r.chain, name);
}

juce::String PresetLibrary::copy(int from, int to)
{
    if (!valid(from) || !valid(to)) return tr("spazio non valido");
    if (from == to) return tr("scegli uno spazio diverso");
    if (!fileFor(from).existsAsFile()) return tr("questo spazio è vuoto");
    juce::TemporaryFile temp(fileFor(to));
    if (!fileFor(from).copyFileTo(temp.getFile()) || !temp.overwriteTargetFileWithTemporary())
        return tr("non riesco a scrivere ") + fileFor(to).getFullPathName();
    return {};
}

juce::String PresetLibrary::clear(int n)
{
    if (!valid(n)) return tr("spazio non valido");
    if (!fileFor(n).existsAsFile()) return {};
    return discard(fileFor(n)) ? juce::String() : tr("non riesco a spostare il file nel Cestino");
}
