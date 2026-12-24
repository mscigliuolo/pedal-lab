#include "FactoryPresets.h"
#include "chain/ChainEdit.h"
#include "dsp/Text.h"

namespace
{
struct Item
{
    const char* type;
    int row, col;
    std::vector<float> values; // vuoto = valori di partenza
};
struct Wire { int from, to; float db; }; // indici in Item; kIn e kOut agli estremi

FactoryPreset make(const char* name, const char* about, bool grid, const std::vector<Item>& items, const std::vector<Wire>& wires = {}, float outGain = 0)
{
    FactoryPreset p { tr(name), tr(about), {} };
    auto& c = p.chain;
    c.grid = grid;
    c.outGain = outGain; // volumi simili fra le catene pronte
    for (const auto& i : items)
    {
        int slot = -1;
        const auto error = chainedit::add(c, i.type, i.row, i.col, &slot);
        jassertquiet(error.isEmpty());
        for (size_t k = 0; k < i.values.size(); ++k) c.find(slot)->values[k] = i.values[k];
    }
    if (grid)
    {
        c.links.clear();
        for (const auto& w : wires) c.links.push_back({ w.from, w.to, w.db }); // gli slot seguono l'ordine degli Item
    }
    const auto warnings = sanitize(c);
    jassertquiet(warnings.isEmpty());
    return p;
}
} // namespace

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> all {
        make("Clean", "Pulito e largo: poco effetto, il suono resta davanti.", false,
             { { "gate", 0, 0, { -70, 120 } }, { "nam", 0, 1, {} }, { "ir", 0, 2, { 80, 9000, 100 } },
               { "eq", 0, 3, { -1.5f, -1, 0, 1, 1.5f, 0 } }, { "rvb", 0, 4, { 1.8f, 20 } } }),
        make("Crunch", "Ritmica: medi in evidenza e un'eco corta che ingrossa.", false,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 1, { 3, 0 } }, { "ir", 0, 2, { 90, 7500, 100 } },
               { "eq", 0, 3, { -2, 0, 2, 1.5f, 0, 0 } }, { "dly", 0, 4, { 110, 5, 14 } }, { "rvb", 0, 5, { 1.2f, 14 } } }),
        make("Lead", "Assolo: più spinta nell'ampli, medi avanti, eco lunga.", false,
             { { "gate", 0, 0, { -55, 100 } }, { "nam", 0, 1, { 6, -2 } }, { "ir", 0, 2, { 100, 7000, 100 } },
               { "eq", 0, 3, { -3, 0, 3, 2, 0, 1 } }, { "dly", 0, 4, { 420, 32, 26 } }, { "rvb", 0, 5, { 2.5f, 22 } } }),
        make("Ambient", "Suoni sospesi: due echi e un riverbero molto lungo.", false,
             { { "nam", 0, 0, { -3, 0 } }, { "ir", 0, 1, { 80, 9000, 100 } }, { "dly", 0, 2, { 380, 40, 35 } },
               { "dly", 0, 3, { 760, 45, 35 } }, { "rvb", 0, 4, { 8, 50 } } }, {}, 8),
        make("Due ampli", "Il segnale si divide in due ampli, ognuno con la sua cassa, e poi si riunisce.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "nam", 2, 2, { 4, 0 } }, { "ir", 0, 4, { 80, 9000, 100 } },
               { "ir", 2, 4, { 110, 6500, 100 } }, { "rvb", 0, 6, { 1.8f, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 0, 2, 0 }, { 1, 3, 0 }, { 2, 4, 0 }, { 3, 5, -6 }, { 4, 5, -6 }, { 5, kOut, 0 } }),
        make("Due casse", "Un ampli e due casse: cambia i volumi delle linee per dosarle.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, { 80, 9000, 100 } }, { "ir", 2, 4, { 120, 5500, 100 } },
               { "rvb", 0, 6, { 1.6f, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 1, 3, 0 }, { 2, 4, -6 }, { 3, 4, -6 }, { 4, kOut, 0 } }),
        make("Asciutto + effetti", "Il suono asciutto resta intero; eco e riverbero viaggiano accanto.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, {} }, { "dly", 1, 6, { 400, 35, 100 } },
               { "rvb", 1, 8, { 3.5f, 60 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 2, kOut, 0 }, { 2, 3, 0 }, { 3, 4, 0 }, { 4, kOut, -10 } }, -1.5f),
        make("Doppio delay", "Due echi con tempi diversi, uno accanto all'altro, che si rincorrono.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, {} }, { "dly", 1, 6, { 330, 35, 100 } },
               { "dly", 2, 6, { 495, 35, 100 } }, { "rvb", 0, 8, { 2, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 2, 5, 0 }, { 2, 3, 0 }, { 2, 4, 0 }, { 3, 5, -11 }, { 4, 5, -12 }, { 5, kOut, 0 } }),
    };
    return all;
}
