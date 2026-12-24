// Il thread audio non deve allocare memoria, nemmeno quando l'utente muove un fader.
#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <cstdlib>
#include <new>
#include <vector>
#include "chain/ChainEdit.h"
#include "chain/ChainEngine.h"

namespace
{
std::atomic<bool> counting { false };
std::atomic<int> allocations { 0 };

struct CountAllocations
{
    CountAllocations() { allocations = 0; counting = true; }
    ~CountAllocations() { counting = false; }
};
} // namespace

// Contatore globale: conta richieste e liberazioni solo dentro CountAllocations, per il resto si comporta come il new standard.
void* operator new(std::size_t size)
{
    if (counting.load()) ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept
{
    if (p != nullptr && counting.load()) ++allocations;
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }

namespace
{
Chain allTypes()
{
    Chain c;
    c.grid = true; // in Fila non ci starebbero tutti
    c.links.clear();
    int n = 0, last = kIn;
    for (const auto& t : blockTypes())
    {
        int slot = -1;
        REQUIRE(chainedit::add(c, t.key, n / kCols, n % kCols, &slot).isEmpty());
        ++n;
    }
    // Ogni riga è una catena completa dall'ingresso all'uscita.
    c.links.clear();
    for (int row = 0; row < kRows; ++row)
    {
        last = kIn;
        for (const auto& b : c.blocks)
            if (b.row == row) { c.links.push_back({ last, b.slot, 0.0f }); last = b.slot; }
        if (last != kIn) c.links.push_back({ last, kOut, 0.0f });
    }
    REQUIRE(connectedSlots(c).size() == blockTypes().size());
    std::find_if(c.blocks.begin(), c.blocks.end(), [](const Block& b) { return b.type == "nam"; })->file = juce::File(PEDALLAB_NAM_MODELS).getChildFile("wavenet.nam").getFullPathName();
    return c;
}
} // namespace

TEST_CASE("realtime: changing parameters does not allocate on the audio thread", "[realtime]")
{
    ChainEngine engine;
    auto c = allTypes();
    engine.setSlotValues(c);
    engine.setChain(c);
    engine.prepare(48000.0, 256);
    std::vector<float> in(256, 0.1f), l(256), r(256);
    engine.process(in.data(), l.data(), r.data(), 256);

    // Ogni valore cambia, e ogni pedale si spegne o si riaccende.
    for (int round = 0; round < 3; ++round)
    {
        for (auto& b : c.blocks)
        {
            for (size_t i = 0; i < b.spec().controls.size(); ++i)
                b.values[i] = b.spec().controls[i].min + (0.2f + 0.3f * (float) round) * (b.spec().controls[i].max - b.spec().controls[i].min);
            b.on = round != 1;
        }
        engine.setSlotValues(c);
        CountAllocations guard;
        for (int i = 0; i < 4; ++i) engine.process(in.data(), l.data(), r.data(), 256);
    }
    CHECK(allocations.load() == 0);
}

TEST_CASE("realtime: swapping the chain neither allocates nor frees on the audio thread", "[realtime]")
{
    ChainEngine engine;
    auto c = allTypes();
    engine.setSlotValues(c);
    engine.setChain(c);
    engine.prepare(48000.0, 256);
    std::vector<float> in(256, 0.1f), l(256), r(256);
    int total = 0;
    for (int i = 0; i < 6; ++i)
    {
        // Toglie, rimette e sposta pedali: ogni volta un grafo nuovo e istanze che escono.
        if (i % 2 == 0) REQUIRE(chainedit::remove(c, c.blocks.back().slot).isEmpty());
        else
        {
            int slot = -1;
            REQUIRE(chainedit::add(c, "dly", 3, 0, &slot).isEmpty());
            c.links.push_back({ kIn, slot, 0.0f });
            c.links.push_back({ slot, kOut, 0.0f });
        }
        engine.beginEdit();
        engine.setSlotValues(c);
        engine.setChain(c);
        {
            CountAllocations guard;
            for (int k = 0; k < 6; ++k) engine.process(in.data(), l.data(), r.data(), 256);
        }
        total += allocations.load();
    }
    CHECK(total == 0);
}
