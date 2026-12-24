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
    return path.fromLastOccurrenceOf("/", false, false).fromLastOccurrenceOf("\\", false, false);
}

struct WebBlock
{
    const char* type;
    const char* onId;
    std::vector<std::pair<const char*, const char*>> keys; // chiave web → ID
};

const std::vector<WebBlock>& webBlocks()
{
    static const std::vector<WebBlock> blocks {
        { "NR", "gate_on", { { "thresh", "gate_thresh" }, { "release", "gate_release" } } },
        { "NAM", "nam_on", { { "in", "nam_in" }, { "out", "nam_out" } } },
        { "IR", "ir_on", { { "lowcut", "ir_lowcut" }, { "highcut", "ir_highcut" }, { "mix", "ir_mix" } } },
        { "EQ", "eq_on", { { "b100", "eq_b100" }, { "b400", "eq_b400" }, { "b800", "eq_b800" },
                           { "b1600", "eq_b1600" }, { "b3200", "eq_b3200" }, { "level", "eq_level" } } },
        { "DLY", "dly_on", { { "time", "dly_time" }, { "feedback", "dly_feedback" }, { "mix", "dly_mix" } } },
        { "RVB", "rvb_on", { { "decay", "rvb_decay" }, { "mix", "rvb_mix" } } },
        { "VOL", nullptr, { { "level", "out_gain" }, { "volume", "out_gain" }, { "gain", "out_gain" } } },
    };
    return blocks;
}

juce::String webLabel(const juce::String& type)
{
    static const std::map<juce::String, const char*> labels {
        { "COMP", "Comp" }, { "DRV", "Drive" }, { "AMP", "Amp" }, { "CAB", "Cab" },
        { "MOD", "Mod" },   { "WAH", "Wah" },   { "PITCH", "Pitch" },
    };
    const auto it = labels.find(type);
    return it != labels.end() ? juce::String(it->second) : type;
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
    r.preset.name = preset["name"].toString();

    // Si parte dai default della specifica con tutti i blocchi spenti: si accendono quelli presenti.
    for (const auto& s : paramSpecs())
        r.preset.params[s.id] = s.isBool ? 0.0f : s.def;

    std::set<juce::String> done;
    juce::StringArray wantedCaptures; // captureId dei blocchi NAM/IR usati
    std::map<juce::String, juce::String> captureKind;

    if (const auto* chain = preset["chain"].getArray())
        for (const auto& b : *chain)
        {
            if (!(bool) b["enabled"]) continue;
            const auto type = b["type"].toString();
            const auto it = std::find_if(webBlocks().begin(), webBlocks().end(),
                                         [&](const WebBlock& w) { return type == w.type; });
            if (it == webBlocks().end())
            {
                r.unsupportedBlocks.add(webLabel(type) + tr(" · ") + b["model"].toString());
                continue;
            }
            if (!done.insert(type).second) continue; // solo il primo blocco attivo di ogni tipo
            if (it->onId != nullptr) r.preset.params[it->onId] = 1.0f;
            const auto& prm = b["params"];
            for (const auto& [webKey, id] : it->keys)
                if (prm.hasProperty(webKey)) setParam(r.preset, id, prm[webKey]);
            if ((type == "NAM" || type == "IR") && !b["captureId"].isVoid() && !b["captureId"].toString().isEmpty())
                captureKind[b["captureId"].toString()] = type;
        }

    if (const auto* captures = json["captures"].getArray())
        for (const auto& c : *captures)
        {
            const auto kind = captureKind.find(c["id"].toString());
            if (kind == captureKind.end()) continue;
            const auto fileName = c["fileName"].toString();
            const bool isNam = kind->second == "NAM";
            const auto f = libraryRoot.getChildFile("catture").getChildFile(isNam ? "nam" : "ir").getChildFile(fileName);
            if (fileName.isNotEmpty() && f.existsAsFile())
                (isNam ? r.preset.namPath : r.preset.irPath) = f.getFullPathName();
            else
                r.missingFiles.add(fileName);
            captureKind.erase(kind);
        }
    for (const auto& [id, kind] : captureKind) // captureId senza voce in "captures"
        r.missingFiles.add(id);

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
    ImportReport r;
    if (format == kWebFormat)
    {
        r = importPedalLabWeb(json, libraryRoot);
        r.chain = chainFromLegacy(r.preset);
        r.name = r.preset.name;
        return r;
    }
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
