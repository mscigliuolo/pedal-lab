#include "BlockProcessor.h"
#include <algorithm>
#include "FxBlock.h"
#include "dsp/DelayBlock.h"
#include "dsp/Eq5Band.h"
#include "dsp/IrBlock.h"
#include "dsp/NamBlock.h"
#include "dsp/NoiseGate.h"
#include "dsp/ReverbBlock.h"

namespace
{
struct Gate : BlockProcessor
{
    NoiseGate gate;
    void prepare(double sr, int) override { gate.prepare(sr); }
    void reset() override { gate.reset(); }
    void setControl(int i, float v) noexcept override { i == 0 ? gate.setThresholdDb(v) : gate.setReleaseMs(v); }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        gate.process(L, stereo ? R : nullptr, n);
        return stereo;
    }
};

struct Nam : BlockProcessor
{
    NamBlock nam;
    double rate = 48000.0;
    void prepare(double sr, int block) override { rate = sr; nam.prepare(sr, block); }
    void reset() override {}
    void setControl(int i, float v) noexcept override { i == 0 ? nam.setInputDb(v) : nam.setOutputDb(v); }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        if (!nam.hasModel()) return stereo;
        if (stereo) // il modello è mono
            for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
        nam.process(L, n);
        return false;
    }
    LoadResult load(const juce::File& f) override { return nam.load(f); }
    void unload() override { nam.unload(); }
    juce::String warning() const override { return nam.sampleRateWarning(rate); }
};

struct Ir : BlockProcessor
{
    IrBlock a, b;
    int block = 512;
    void prepare(double sr, int n) override { block = n; a.prepare(sr, n); b.prepare(sr, n); }
    bool hasTail() const override { return true; }
    void reset() override { a.reset(); b.reset(); }
    void setControl(int i, float v) noexcept override
    {
        for (auto* x : { &a, &b })
            i == 0 ? x->setLowCutHz(v) : i == 1 ? x->setHighCutHz(v) : x->setMix(v / 100.0f);
    }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        a.process(L, n);
        if (stereo) b.process(R, n);
        return stereo;
    }
    int latencySamples() const override { return a.latencySamples(); }
    LoadResult load(const juce::File& f) override
    {
        auto r = a.load(f);
        if (r.ok) b.load(f);
        return r;
    }
    void unload() override { a.unload(); b.unload(); }
    void settle() override { a.settle(); b.settle(); }
};

struct Eq : BlockProcessor
{
    Eq5Band a, b;
    void prepare(double sr, int) override { a.prepare(sr); b.prepare(sr); }
    void reset() override { a.reset(); b.reset(); }
    void setControl(int i, float v) noexcept override
    {
        for (auto* x : { &a, &b }) i < 5 ? x->setBandDb(i, v) : x->setLevelDb(v);
    }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        a.process(L, n);
        if (stereo) b.process(R, n);
        return stereo;
    }
};

struct Delay : BlockProcessor
{
    DelayBlock a, b;
    std::vector<float> spare;
    void prepare(double sr, int n) override
    {
        a.prepare(sr, n);
        b.prepare(sr, n);
        spare.assign((size_t) n, 0.0f);
    }
    bool hasTail() const override { return true; }
    void reset() override { a.reset(); b.reset(); }
    void setControl(int i, float v) noexcept override
    {
        for (auto* x : { &a, &b })
            i == 0 ? x->setTimeMs(v) : i == 1 ? x->setFeedback(v / 100.0f) : x->setMix(v / 100.0f);
    }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        // I due ritardi lavorano sempre, così le code restano giuste se l'ingresso passa da mono a stereo.
        if (!stereo) std::copy(L, L + n, R);
        a.process(L, L, spare.data(), n);
        b.process(R, R, spare.data(), n);
        return stereo;
    }
};

struct Reverb : BlockProcessor
{
    ReverbBlock reverb;
    void prepare(double sr, int n) override { reverb.prepare(sr, n); }
    bool hasTail() const override { return true; }
    void reset() override { reverb.reset(); }
    void setControl(int i, float v) noexcept override { i == 0 ? reverb.setDecaySeconds(v) : reverb.setMix(v / 100.0f); }
    bool process(float* L, float* R, bool stereo, int n) noexcept override
    {
        if (!stereo) std::copy(L, L + n, R);
        reverb.process(L, R, n);
        return true;
    }
};
} // namespace

std::shared_ptr<BlockProcessor> makeBlockProcessor(const juce::String& type)
{
    if (type == "gate") return std::make_shared<Gate>();
    if (type == "nam") return std::make_shared<Nam>();
    if (type == "ir") return std::make_shared<Ir>();
    if (type == "eq") return std::make_shared<Eq>();
    if (type == "dly") return std::make_shared<Delay>();
    if (type == "rvb") return std::make_shared<Reverb>();
    for (auto* make : { makeDynamicsFx, makeDriveFx, makeModFx, makePitchFx })
        if (auto fx = make(type)) return fx;
    return nullptr;
}
