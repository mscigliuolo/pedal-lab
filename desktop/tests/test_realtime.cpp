// Il thread audio non deve allocare memoria, nemmeno quando l'utente muove un fader.
#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <cstdlib>
#include <new>
#include <vector>
#include "dsp/Params.h"
#include "dsp/SignalChain.h"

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

// Contatore globale: conta solo dentro CountAllocations, per il resto si comporta come il new standard.
void* operator new(std::size_t size)
{
    if (counting.load()) ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST_CASE("changing parameters does not allocate on the audio thread", "[realtime]")
{
    SignalChain chain;
    chain.prepare(48000.0, 256);
    std::vector<float> in(256, 0.1f), l(256), r(256);

    auto p = ChainParams::defaults();
    p.set("eq_on", 1);
    p.set("dly_on", 1);
    p.set("rvb_on", 1);
    chain.setParams(p);
    chain.process(in.data(), l.data(), r.data(), 256);

    // Ogni valore cambia: EQ, filtri dell'IR, gate, delay e riverbero.
    for (const char* id : { "eq_b100", "eq_b400", "eq_b800", "eq_b1600", "eq_b3200", "eq_level" })
        p.set(id, 6);
    p.set("ir_lowcut", 150);
    p.set("ir_highcut", 5000);
    p.set("gate_thresh", -40);
    p.set("dly_time", 500);
    p.set("rvb_decay", 4);

    {
        CountAllocations guard;
        chain.setParams(p);
        chain.process(in.data(), l.data(), r.data(), 256);
    }
    CHECK(allocations.load() == 0);
}
