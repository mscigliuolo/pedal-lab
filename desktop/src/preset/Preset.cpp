#include "Preset.h"
#include <algorithm>
#include <set>
#include "dsp/Params.h"
#include "dsp/Text.h"

namespace
{
const char* kOwnFormat = "pedal-lab-desktop-preset";
const char* kWebFormat = "pedal-lab-preset";

// Limita al range della specifica; nullopt se l'ID non esiste.
std::optional<float> clampParam(const juce::String& id, double v)
{
    const auto* s = findSpec(id);
    if (s == nullptr) return std::nullopt;
    return juce::jlimit(s->min, s->max, (float) v);
}

void setParam(Preset& p, const juce::String& id, const juce::var& v)
{
    if (!(v.isInt() || v.isInt64() || v.isDouble() || v.isBool())) return;
    if (auto c = clampParam(id, (double) v)) p.params[id] = *c;
}

juce::String missingName(const juce::String& path)
{
    if (path.isEmpty()) return {};
    if (juce::File::isAbsolutePath(path) && juce::File(path).existsAsFile()) return {};
    return fileNameOf(path);
}

struct WebModel
{
    const char* type;  // blocco web
    const char* model; // nullptr = qualsiasi modello
    const char* key;   // pedale dell'app; i controlli hanno gli stessi id
    int option;        // posizione nel controllo "model", se c'è
};

const WebModel* findWebModel(const juce::String& type, const juce::String& model)
{
    static const std::vector<WebModel> models {
        { "NR", nullptr, "gate", 0 }, { "WAH", nullptr, "wah", 0 },
        { "PITCH", "Harmonizer", "harm", 0 }, { "PITCH", "Octaver", "oct", 0 }, { "PITCH", "Whammy", "whammy", 0 },
        { "COMP", "Studio Comp", "comp", 0 }, { "COMP", "Sustainer", "sust", 0 },
        { "DRV", "Overdrive", "od", 0 }, { "DRV", "Distortion", "dist", 0 }, { "DRV", "Fuzz", "fuzz", 0 }, { "DRV", "Clean Boost", "boost", 0 },
        { "AMP", "Clean", "amp", 0 }, { "AMP", "Crunch", "amp", 1 }, { "AMP", "Lead", "amp", 2 }, { "AMP", "High Gain", "amp", 3 },
        { "NAM", nullptr, "nam", 0 },
        { "CAB", "1x12 Open", "cab", 0 }, { "CAB", "2x12", "cab", 1 }, { "CAB", "4x12 Closed", "cab", 2 },
        { "IR", nullptr, "ir", 0 }, { "EQ", nullptr, "eq", 0 },
        { "MOD", "Chorus", "chorus", 0 }, { "MOD", "Phaser", "phaser", 0 }, { "MOD", "Flanger", "flanger", 0 }, { "MOD", "Tremolo", "trem", 0 },
        { "DLY", nullptr, "dly", 0 }, { "RVB", nullptr, "rvb", 0 }, { "VOL", nullptr, "vol", 0 },
    };
    for (const auto& m : models)
        if (type == m.type && (m.model == nullptr || model == m.model)) return &m;
    return nullptr;
}

ImportReport failure(const juce::String& msg)
{
    ImportReport r;
    r.ok = false;
    r.error = msg;
    return r;
}
} // namespace

juce::var toJson(const Preset& p)
{
    auto* params = new juce::DynamicObject();
    for (const auto& [id, v] : p.params) params->setProperty(id, v);

    auto* o = new juce::DynamicObject();
    o->setProperty("format", kOwnFormat);
    o->setProperty("version", 1);
    o->setProperty("name", p.name);
    o->setProperty("params", juce::var(params));
    auto pathObj = [](const juce::String& path) {
        auto* f = new juce::DynamicObject();
        f->setProperty("path", path);
        return juce::var(f);
    };
    o->setProperty("nam", pathObj(p.namPath));
    o->setProperty("ir", pathObj(p.irPath));
    return juce::var(o);
}

std::optional<Preset> fromJson(const juce::var& json, juce::String& error)
{
    if (json["format"].toString() != kOwnFormat)
    {
        error = tr("formato non riconosciuto");
        return std::nullopt;
    }
    Preset p;
    p.name = json["name"].toString();
    p.namPath = json["nam"]["path"].toString();
    p.irPath = json["ir"]["path"].toString();
    if (auto* params = json["params"].getDynamicObject())
        for (const auto& prop : params->getProperties())
            setParam(p, prop.name.toString(), prop.value);
    return p;
}

ImportReport importPedalLabWeb(const juce::var& json, const juce::File& libraryRoot)
{
    if (json["format"].toString() != kWebFormat) return failure(tr("formato non riconosciuto"));

    ImportReport r;
    const auto& preset = json["preset"];
    r.name = preset["name"].toString();

    std::map<juce::String, juce::String> files; // id della cattura → nome del file
    if (const auto* captures = json["captures"].getArray())
        for (const auto& c : *captures) files[c["id"].toString()] = c["fileName"].toString();

    if (const auto* chain = preset["chain"].getArray())
        for (const auto& j : *chain)
        {
            const auto type = j["type"].toString(), model = j["model"].toString();
            const auto* web = findWebModel(type, model);
            if (web == nullptr)
            {
                r.unsupportedBlocks.add(type + tr(" · ") + model);
                continue;
            }
            Block b;
            b.slot = b.col = (int) r.chain.blocks.size();
            b.type = web->key;
            b.on = (bool) j["enabled"];
            const auto& controls = b.spec().controls;
            for (size_t i = 0; i < controls.size(); ++i)
            {
                const juce::String id = controls[i].id;
                const auto& v = j["params"][controls[i].id];
                const bool isNumber = v.isInt() || v.isInt64() || v.isDouble();
                if (id == "model") b.values[i] = (float) web->option;
                else if (isNumber) b.values[i] = clampControl(controls[i], (double) v);
                else b.values[i] = b.type == "wah" && id == "auto" ? 0.0f : controls[i].def; // il wah web è solo manuale
            }
            if (b.spec().usesFile && j["captureId"].toString().isNotEmpty())
            {
                const auto id = j["captureId"].toString();
                const auto name = files.count(id) ? files[id] : juce::String();
                const auto f = libraryRoot.getChildFile("catture").getChildFile(b.type).getChildFile(name);
                if (name.isNotEmpty() && f.existsAsFile()) b.file = f.getFullPathName();
                else r.missingFiles.addIfNotAlreadyThere(name.isNotEmpty() ? name : id);
            }
            r.chain.blocks.push_back(b);
        }
    r.warnings = sanitize(r.chain);
    return r;
}

juce::var presetToJson(const Chain& c, const juce::String& name)
{
    auto json = chainToJson(c);
    auto* o = json.getDynamicObject();
    o->setProperty("format", kOwnFormat);
    o->setProperty("version", 2);
    o->setProperty("name", name);
    return json;
}

Chain chainFromLegacy(const Preset& p)
{
    Chain c;
    auto value = [&](const char* id) {
        const auto it = p.params.find(id);
        return it != p.params.end() ? it->second : findSpec(id)->def;
    };
    c.inGain = value("in_gain");
    c.outGain = value("out_gain");
    for (const auto& t : blockTypes()) // l'elenco dei tipi è nell'ordine della catena v1
    {
        if (t.legacyOn == nullptr) continue;
        Block b;
        b.slot = b.col = (int) c.blocks.size();
        b.uid = newUid();
        b.type = t.key;
        b.on = value(t.legacyOn) > 0.5f;
        for (size_t i = 0; i < t.controls.size(); ++i) b.values[i] = value(t.controls[i].legacyId);
        if (b.type == "nam") b.file = p.namPath;
        if (b.type == "ir") b.file = p.irPath;
        c.blocks.push_back(b);
    }
    relinkRow(c);
    return c;
}

ImportReport loadPresetFile(const juce::File& file, const juce::File& libraryRoot)
{
    if (!file.existsAsFile()) return failure(tr("file non trovato: ") + file.getFileName());
    const auto json = juce::JSON::parse(file);
    const auto format = json["format"].toString();
    if (format == kWebFormat) return importPedalLabWeb(json, libraryRoot);
    ImportReport r;
    if (format == kOwnFormat && (int) json["version"] > 2)
        return failure(tr("preset creato da una versione più recente di Pedal Lab"));
    if (format == kOwnFormat && (int) json["version"] == 2)
    {
        if (!json["blocks"].isArray()) return failure(tr("preset rovinato: manca l'elenco dei pedali"));
        r.chain = chainFromJson(json, r.warnings);
        r.name = json["name"].toString();
        for (const auto& b : r.chain.blocks)
            if (auto name = missingName(b.file); name.isNotEmpty()) r.missingFiles.add(name);
        return r;
    }
    juce::String err;
    auto p = fromJson(json, err);
    if (!p) return failure(err);
    r.preset = *p;
    r.chain = chainFromLegacy(*p);
    r.name = p->name;
    for (const auto* path : { &r.preset.namPath, &r.preset.irPath })
        if (auto name = missingName(*path); name.isNotEmpty()) r.missingFiles.add(name);
    return r;
}
