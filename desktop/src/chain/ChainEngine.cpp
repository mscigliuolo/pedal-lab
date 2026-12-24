#include "ChainEngine.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "dsp/Text.h"

static float dbToLin(float db) { return std::pow(10.0f, db / 20.0f); }
static float linkGain(float db) { return db <= -60.0f ? 0.0f : dbToLin(db); }

static float toNormal(const ControlSpec& c, float v) { return (v - c.min) / (c.max - c.min); }
static float fromNormal(const ControlSpec& c, float n) { return c.min + std::clamp(n, 0.0f, 1.0f) * (c.max - c.min); }

ChainEngine::ChainEngine()
{
    for (int s = 0; s < kMaxSlots; ++s)
    {
        auto& store = internal[(size_t) s];
        for (auto& v : store) v = 0.0f;
        slots[(size_t) s].on = &store[kMaxControls];
        for (size_t i = 0; i < kMaxControls; ++i) slots[(size_t) s].v[i] = &store[i];
    }
    setChain({});
}

ChainEngine::~ChainEngine()
{
    delete pending.exchange(nullptr);
    collect();
}

void ChainEngine::collect()
{
    for (auto& r : retired) delete r.exchange(nullptr);
}

void ChainEngine::bindSlot(int slot, const std::atomic<float>* on, const std::array<const std::atomic<float>*, kMaxControls>& values)
{
    slots[(size_t) slot] = { on, values };
}

void ChainEngine::setSlotValues(const Chain& c)
{
    for (const auto& b : c.blocks)
    {
        auto& store = internal[(size_t) b.slot];
        const auto& controls = b.spec().controls;
        for (size_t i = 0; i < controls.size(); ++i) store[i] = toNormal(controls[i], b.values[i]);
        store[kMaxControls] = b.on ? 1.0f : 0.0f;
    }
}

void ChainEngine::prepare(double sr, int block)
{
    sampleRate = sr;
    maxBlock = std::max(block, 1);
    input.assign((size_t) maxBlock, 0.0f);
    dryL = dryR = input;
    if (auto* g = pending.exchange(nullptr)) active.reset(g);
    collect();
    for (auto& [slot, inst] : instances)
    {
        inst->proc->prepare(sampleRate, maxBlock);
        // Alcuni valori (tempo del delay) dipendono dalla frequenza di campionamento.
        for (size_t i = 0; i < findBlockType(inst->type)->controls.size(); ++i) inst->proc->setControl((int) i, inst->applied[i]);
        inst->proc->reset();
    }
    if (active != nullptr) sizeBuffers(*active);
    duck = 1.0f;
}

void ChainEngine::reset()
{
    for (auto& [slot, inst] : instances) inst->proc->reset();
    if (active != nullptr) sizeBuffers(*active);
}

std::vector<ChainEngine::Issue> ChainEngine::setChain(const Chain& c)
{
    std::vector<Issue> issues;
    collect();

    std::map<int, std::shared_ptr<Instance>> next;
    for (const auto& b : c.blocks)
    {
        std::shared_ptr<Instance> inst;
        if (const auto it = instances.find(b.slot); it != instances.end() && it->second->uid == b.uid && it->second->type == b.type)
            inst = it->second;
        const bool fresh = inst == nullptr;
        if (fresh)
        {
            inst = std::make_shared<Instance>();
            inst->uid = b.uid;
            inst->type = b.type;
            inst->proc = factory(b.type);
            inst->wet = b.on ? 1.0f : 0.0f;
            inst->proc->prepare(sampleRate, maxBlock);
            for (size_t i = 0; i < b.spec().controls.size(); ++i)
            {
                // Lo stesso valore che leggerà il thread audio dal parametro normalizzato.
                const auto& ctl = b.spec().controls[i];
                inst->applied[i] = fromNormal(ctl, toNormal(ctl, b.values[i]));
                inst->proc->setControl((int) i, inst->applied[i]);
            }
        }
        if (b.spec().usesFile && (fresh || b.file != inst->file || (!inst->loaded && b.file.isNotEmpty())))
        {
            inst->file = b.file;
            const bool exists = juce::File::isAbsolutePath(b.file) && juce::File(b.file).existsAsFile();
            inst->result = exists ? inst->proc->load(juce::File(b.file)) : LoadResult {};
            inst->loaded = inst->result.ok;
            if (!inst->loaded)
            {
                inst->proc->unload();
                if (b.file.isNotEmpty())
                    issues.push_back({ b.slot, exists ? inst->result.message : fileNameOf(b.file), !exists });
            }
        }
        if (fresh)
        {
            inst->proc->settle();
            inst->proc->reset();
        }
        next[b.slot] = inst;
    }
    instances = std::move(next);

    delete pending.exchange(build(c).release()); // un grafo mai arrivato all'audio si può eliminare subito
    return issues;
}

std::unique_ptr<ChainEngine::Graph> ChainEngine::build(const Chain& c)
{
    auto g = std::make_unique<Graph>();
    g->epoch = epoch.load();
    gains.clear();

    const auto used = connectedSlots(c);
    std::vector<const Block*> order;
    for (const auto& b : c.blocks)
        if (used.count(b.slot)) order.push_back(&b);
    std::stable_sort(order.begin(), order.end(), [](const Block* a, const Block* b) { return a->col < b->col; });

    std::map<int, int> index { { kIn, -1 } };   // posto → nodo
    std::map<int, int> arrival { { kIn, 0 } };  // ritardo accumulato all'uscita di ogni nodo
    auto inputsOf = [&](int to, int& at) {
        std::vector<Input> in;
        at = 0;
        for (const auto& l : c.links)
            if (l.to == to && index.count(l.from)) at = std::max(at, arrival[l.from]);
        for (const auto& l : c.links)
        {
            if (l.to != to || !index.count(l.from)) continue;
            Input i;
            i.source = index[l.from];
            i.gain = std::make_shared<std::atomic<float>>(linkGain(l.gainDb));
            i.current = i.gain->load();
            i.dl.assign((size_t) (at - arrival[l.from]), 0.0f);
            i.dr = i.dl;
            gains[{ l.from, l.to }] = i.gain;
            in.push_back(std::move(i));
        }
        return in;
    };

    for (const auto* b : order)
    {
        Node n;
        n.slot = b->slot;
        n.spec = &b->spec();
        n.inst = instances[b->slot];
        int at = 0;
        n.in = inputsOf(b->slot, at);
        n.dl.assign((size_t) n.inst->proc->latencySamples(), 0.0f);
        n.dr = n.dl;
        index[b->slot] = (int) g->nodes.size();
        arrival[b->slot] = at + n.inst->proc->latencySamples();
        g->nodes.push_back(std::move(n));
    }
    g->out = inputsOf(kOut, latency);
    sizeBuffers(*g);
    return g;
}

void ChainEngine::sizeBuffers(Graph& g)
{
    auto clear = [](std::vector<Input>& in) {
        for (auto& i : in)
        {
            std::fill(i.dl.begin(), i.dl.end(), 0.0f);
            std::fill(i.dr.begin(), i.dr.end(), 0.0f);
        }
    };
    for (auto& n : g.nodes)
    {
        n.L.assign((size_t) maxBlock, 0.0f);
        n.R.assign((size_t) maxBlock, 0.0f);
        clear(n.in);
        std::fill(n.dl.begin(), n.dl.end(), 0.0f);
        std::fill(n.dr.begin(), n.dr.end(), 0.0f);
    }
    clear(g.out);
}

LoadResult ChainEngine::loadInto(int slot, const juce::File& f)
{
    const auto it = instances.find(slot);
    if (it == instances.end()) return {};
    auto& inst = *it->second;
    const auto r = inst.proc->load(f);
    if (r.ok)
    {
        inst.file = f.getFullPathName();
        inst.loaded = true;
        inst.result = r;
    }
    return r;
}

void ChainEngine::setLinkGain(int from, int to, float db)
{
    if (const auto it = gains.find({ from, to }); it != gains.end()) it->second->store(linkGain(db));
}

ChainEngine::Info ChainEngine::info(int slot) const
{
    const auto it = instances.find(slot);
    if (it == instances.end() || !it->second->loaded) return {};
    return { true, it->second->result.fileSampleRate, it->second->result.lengthSamples, it->second->proc->warning() };
}

// ---- Thread audio ----

void ChainEngine::setGains(float inDb, float outDb) noexcept
{
    inGain = dbToLin(inDb);
    outGain = dbToLin(outDb);
}

void ChainEngine::process(const float* in, float* L, float* R, int n) noexcept
{
    float pin = 0.0f, pout = 0.0f;
    for (int off = 0; off < n;)
    {
        const int len = std::min((int) input.size(), n - off);
        if (len <= 0) // mai preparato
        {
            std::fill(L + off, L + n, 0.0f);
            std::fill(R + off, R + n, 0.0f);
            break;
        }
        processChunk(in + off, L + off, R + off, len);
        pin = std::max(pin, inPeak.load());
        pout = std::max(pout, outPeak.load());
        off += len;
    }
    inPeak = pin;
    outPeak = pout;
}

void ChainEngine::applyControls(Graph& g) noexcept
{
    if (g.epoch != epoch.load()) return; // i valori sono già quelli della prossima catena
    for (auto& n : g.nodes)
    {
        const auto& s = slots[(size_t) n.slot];
        for (size_t i = 0; i < n.spec->controls.size(); ++i)
        {
            const float v = fromNormal(n.spec->controls[i], s.v[i]->load(std::memory_order_relaxed));
            if (v != n.inst->applied[i])
            {
                n.inst->applied[i] = v;
                n.inst->proc->setControl((int) i, v);
            }
        }
    }
}

bool ChainEngine::mix(std::vector<Input>& inputs, float* L, float* R, int n) noexcept
{
    std::fill(L, L + n, 0.0f);
    std::fill(R, R + n, 0.0f);
    bool stereo = false;
    for (auto& i : inputs)
    {
        const Node* src = i.source >= 0 ? &active->nodes[(size_t) i.source] : nullptr;
        const float* sl = src != nullptr ? src->L.data() : input.data();
        const bool st = src != nullptr && src->stereo;
        const float* sr = st ? src->R.data() : sl;
        stereo = stereo || st;

        const float target = i.gain->load(std::memory_order_relaxed);
        const float step = (target - i.current) / (float) n;
        const size_t len = i.dl.size();
        for (int k = 0; k < n; ++k)
        {
            float l = sl[k], r = sr[k];
            if (len > 0)
            {
                std::swap(l, i.dl[(size_t) i.pos]);
                std::swap(r, i.dr[(size_t) i.pos]);
                i.pos = (i.pos + 1) % (int) len;
            }
            const float g = step == 0.0f ? target : i.current + step * (float) (k + 1);
            L[k] += l * g;
            R[k] += r * g;
        }
        i.current = target;
    }
    return stereo;
}

void ChainEngine::fade(float* L, float* R, int n, float from) const noexcept
{
    if (from == 1.0f && duckStep > 0.0f) return;
    for (int i = 0; i < n; ++i)
    {
        from = std::clamp(from + duckStep, 0.0f, 1.0f);
        L[i] *= from;
        R[i] *= from;
    }
}

void ChainEngine::runNode(Node& node, int n) noexcept
{
    float *L = node.L.data(), *R = node.R.data();
    const bool stereoIn = mix(node.in, L, R, n);
    auto& inst = *node.inst;
    if (inst.proc->hasTail()) fade(L, R, n, duck);
    const float target = slots[(size_t) node.slot].on->load(std::memory_order_relaxed) > 0.5f ? 1.0f : 0.0f;
    // Se i valori sono già quelli della prossima catena, il pedale resta com'è.
    const float goal = active->epoch == epoch.load() ? target : inst.wet;

    // Il suono diretto, in ritardo quanto il pedale: spegnerlo non sposta il percorso rispetto agli altri.
    if (!node.dl.empty())
        for (int k = 0; k < n; ++k)
        {
            dryL[(size_t) k] = std::exchange(node.dl[node.pos], L[k]);
            dryR[(size_t) k] = std::exchange(node.dr[node.pos], R[k]);
            node.pos = (node.pos + 1) % node.dl.size();
        }

    if (inst.wet == 0.0f && goal == 0.0f)
    {
        if (!node.dl.empty())
        {
            std::copy_n(dryL.begin(), n, L);
            std::copy_n(dryR.begin(), n, R);
        }
        node.stereo = stereoIn;
        return;
    }
    if (inst.wet == 1.0f && goal == 1.0f)
    {
        node.stereo = inst.proc->process(L, R, stereoIn, n);
        return;
    }
    // Accensione o spegnimento: 10 ms di passaggio graduale fra diretto ed effetto.
    if (node.dl.empty())
    {
        std::copy(L, L + n, dryL.begin());
        std::copy(R, R + n, dryR.begin());
    }
    const float step = (goal > inst.wet ? 1.0f : -1.0f) * (float) (1.0 / (0.010 * sampleRate));
    const float start = inst.wet;
    if (inst.proc->hasTail()) // anche l'ingresso sfuma, altrimenti il taglio si risentirebbe nell'eco
    {
        float g = start;
        for (int k = 0; k < n; ++k)
        {
            g = std::clamp(g + step, 0.0f, 1.0f);
            L[k] *= g;
            R[k] *= g;
        }
    }
    if (!inst.proc->process(L, R, stereoIn, n)) std::copy(L, L + n, R);
    for (int k = 0; k < n; ++k)
    {
        inst.wet = std::clamp(inst.wet + step, 0.0f, 1.0f);
        L[k] = dryL[(size_t) k] + inst.wet * (L[k] - dryL[(size_t) k]);
        R[k] = dryR[(size_t) k] + inst.wet * (R[k] - dryR[(size_t) k]);
    }
    node.stereo = true;
    if (inst.wet == 0.0f && inst.proc->hasTail()) inst.proc->reset(); // alla riaccensione niente echi vecchi
}

void ChainEngine::processChunk(const float* in, float* L, float* R, int n) noexcept
{
    const bool waiting = pending.load() != nullptr;
    if (waiting && (active == nullptr || duck <= 0.0f))
    {
        for (auto& r : retired)
            if (r.load() == nullptr)
            {
                if (auto* g = pending.exchange(nullptr))
                {
                    r.store(active.release());
                    active.reset(g);
                }
                break;
            }
    }
    duckStep = (pending.load() != nullptr ? -1.0f : 1.0f) * (float) (1.0 / (0.005 * sampleRate));

    float pin = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        input[(size_t) i] = in[i] * inGain;
        pin = std::max(pin, std::abs(input[(size_t) i]));
    }
    if (active != nullptr)
    {
        applyControls(*active);
        for (auto& node : active->nodes) runNode(node, n);
        mix(active->out, L, R, n); // scrive sempre tutti e due i canali
    }
    else
    {
        std::fill(L, L + n, 0.0f);
        std::fill(R, R + n, 0.0f);
    }

    fade(L, R, n, duck);
    duck = std::clamp(duck + duckStep * (float) n, 0.0f, 1.0f);
    float pout = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        L[i] *= outGain;
        R[i] *= outGain;
        pout = std::max(pout, std::max(std::abs(L[i]), std::abs(R[i])));
    }
    inPeak = pin;
    outPeak = pout;
}
