#include "ChainEdit.h"
#include <algorithm>
#include "dsp/Text.h"

namespace
{
int freeSlot(const Chain& c)
{
    for (int s = 0; s < kMaxSlots; ++s)
        if (c.find(s) == nullptr) return s;
    return -1;
}

bool cellFree(const Chain& c, int row, int col)
{
    return std::none_of(c.blocks.begin(), c.blocks.end(), [=](const Block& b) { return b.row == row && b.col == col; });
}

bool inGrid(int row, int col) { return row >= 0 && row < kRows && col >= 0 && col < kCols; }

// Collegamento che passa sopra la casella, nella stessa riga.
Link* linkThrough(Chain& c, int row, int col)
{
    for (auto& l : c.links)
    {
        const auto *a = c.find(l.from), *b = c.find(l.to);
        if ((a == nullptr || (a->row == row && a->col < col)) && (b == nullptr || (b->row == row && b->col > col))) return &l;
    }
    return nullptr;
}

juce::String place(Chain& c, Block b, int row, int col, int* newSlot)
{
    const auto* t = findBlockType(b.type);
    if (t == nullptr) return tr("pedale sconosciuto: ") + b.type;
    if (c.count(b.type) >= t->maxCount)
        return tr("puoi usare al massimo ") + juce::String(t->maxCount) + " " + t->name + tr(" nella stessa catena");
    const int slot = freeSlot(c);
    if (slot < 0) return tr("la catena è piena: massimo ") + juce::String(kMaxSlots) + " pedali";

    b.slot = slot;
    b.uid = newUid();
    if (!c.grid)
    {
        if ((int) c.blocks.size() >= kCols) return tr("la Fila è piena: massimo ") + juce::String(kCols) + " pedali";
        const int at = std::clamp(col, 0, (int) c.blocks.size());
        for (auto& o : c.blocks)
            if (o.col >= at) ++o.col;
        b.row = 0;
        b.col = at;
        c.blocks.push_back(b);
        relinkRow(c);
    }
    else
    {
        if (!inGrid(row, col)) return tr("casella fuori dalla griglia");
        if (!cellFree(c, row, col)) return tr("casella occupata");
        b.row = row;
        b.col = col;
        Link* through = linkThrough(c, row, col); // prima di aggiungere il pedale
        c.blocks.push_back(b);
        if (through != nullptr)
        {
            const int to = through->to;
            through->to = slot;
            c.links.push_back({ slot, to, 0.0f });
        }
    }
    if (newSlot != nullptr) *newSlot = slot;
    return {};
}
} // namespace

namespace chainedit
{
juce::String add(Chain& c, const juce::String& type, int row, int col, int* newSlot)
{
    Block b;
    b.type = type;
    if (const auto* t = findBlockType(type))
        for (size_t i = 0; i < t->controls.size(); ++i) b.values[i] = t->controls[i].def;
    return place(c, b, row, col, newSlot);
}

juce::String duplicate(Chain& c, int slot, int* newSlot)
{
    const auto* src = c.find(slot);
    if (src == nullptr) return tr("pedale non trovato");
    const Block copy = *src;
    if (!c.grid) return place(c, copy, 0, copy.col + 1, newSlot);
    // Griglia: prima casella libera a destra, poi nelle altre righe.
    for (int r = 0; r < kRows; ++r)
        for (int col = r == 0 ? copy.col + 1 : 0; col < kCols; ++col)
            if (const int row = (copy.row + r) % kRows; cellFree(c, row, col)) return place(c, copy, row, col, newSlot);
    return tr("nessuna casella libera");
}

juce::String remove(Chain& c, int slot)
{
    if (c.find(slot) == nullptr) return tr("pedale non trovato");
    std::vector<Link> before, after, rest;
    for (const auto& l : c.links) (l.to == slot ? before : l.from == slot ? after : rest).push_back(l);
    if (c.grid)
    {
        // Ricuce i vicini rimasti isolati; se hanno già un altro percorso non aggiunge segnale diretto.
        const auto kept = rest;
        for (const auto& p : before)
            for (const auto& s : after)
            {
                const bool lonelyFrom = std::none_of(kept.begin(), kept.end(), [&](const Link& l) { return l.from == p.from; });
                const bool lonelyTo = std::none_of(kept.begin(), kept.end(), [&](const Link& l) { return l.to == s.to; });
                if (lonelyFrom || lonelyTo) rest.push_back({ p.from, s.to, std::clamp(p.gainDb + s.gainDb, -60.0f, 12.0f) });
            }
    }
    c.links = std::move(rest);
    std::erase_if(c.blocks, [slot](const Block& b) { return b.slot == slot; });
    if (!c.grid) relinkRow(c);
    return {};
}

juce::String move(Chain& c, int slot, int row, int col)
{
    auto* b = c.find(slot);
    if (b == nullptr) return tr("pedale non trovato");
    if (!c.grid)
    {
        const int to = std::clamp(col, 0, (int) c.blocks.size() - 1), from = b->col;
        for (auto& o : c.blocks)
            if (o.slot != slot)
            {
                if (from < o.col && o.col <= to) --o.col;
                else if (to <= o.col && o.col < from) ++o.col;
            }
        b->col = to;
        relinkRow(c);
        return {};
    }
    if (!inGrid(row, col)) return tr("casella fuori dalla griglia");
    if (b->row == row && b->col == col) return {};
    if (!cellFree(c, row, col)) return tr("casella occupata");
    b->row = row;
    b->col = col;
    std::erase_if(c.links, [&](const Link& l) {
        const auto *x = c.find(l.from), *y = c.find(l.to);
        return x != nullptr && y != nullptr && x->col >= y->col;
    });
    return {};
}

juce::String makeRoom(Chain& c, int col)
{
    if (!c.grid) return tr("serve solo in Griglia");
    if (col < 0 || col >= kCols) return tr("casella fuori dalla griglia");
    if (std::any_of(c.blocks.begin(), c.blocks.end(), [](const Block& b) { return b.col == kCols - 1; }))
        return tr("non c'è spazio: l'ultima colonna è occupata");
    for (auto& b : c.blocks)
        if (b.col >= col) ++b.col;
    return {};
}

juce::String connect(Chain& c, int from, int to)
{
    if (!c.grid) return tr("i collegamenti si cambiano solo in Griglia");
    const auto *a = c.find(from), *b = c.find(to);
    if ((from != kIn && a == nullptr) || (to != kOut && b == nullptr)) return tr("pedale non trovato");
    if (a != nullptr && b != nullptr && a->col >= b->col) return tr("il segnale va da sinistra a destra: scegli un pedale più a destra");
    if (c.findLink(from, to) != nullptr) return tr("sono già collegati");
    c.links.push_back({ from, to, 0.0f });
    return {};
}

juce::String disconnect(Chain& c, int from, int to)
{
    if (!c.grid) return tr("i collegamenti si cambiano solo in Griglia");
    if (c.findLink(from, to) == nullptr) return tr("collegamento non trovato");
    std::erase_if(c.links, [=](const Link& l) { return l.from == from && l.to == to; });
    return {};
}

juce::String setLinkGain(Chain& c, int from, int to, float db)
{
    auto* l = c.findLink(from, to);
    if (l == nullptr) return tr("collegamento non trovato");
    l->gainDb = std::isfinite(db) ? std::clamp(db, -60.0f, 12.0f) : 0.0f;
    return {};
}
} // namespace chainedit
