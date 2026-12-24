#include "SignalChain.h"
#include <algorithm>
#include <cmath>

static float dbToLin(float db) { return std::pow(10.0f, db / 20.0f); }

void SignalChain::prepare(double sr, int block)
{
    maxBlock = std::max(block, 1);
    mono.assign((size_t) maxBlock, 0.0f);
    gate.prepare(sr);
    namBlock.prepare(sr, maxBlock);
    irBlock.prepare(sr, maxBlock);
    eq.prepare(sr);
    delay.prepare(sr, maxBlock);
    reverb.prepare(sr, maxBlock);
    apply(params, true);
    reset();
}

void SignalChain::reset()
{
    gate.reset();
    irBlock.reset();
    eq.reset();
    delay.reset();
    reverb.reset();
}

void SignalChain::setParams(const ChainParams& p)
{
    params = p;
    apply(p, firstApply);
    firstApply = false;
}

void SignalChain::apply(const ChainParams& p, bool force)
{
    const auto& a = applied;
    auto changed = [force](float x, float y) { return force || x != y; };

    inGainLin = dbToLin(p.inGain);
    outGainLin = dbToLin(p.outGain);
    if (changed(p.gateThresh, a.gateThresh)) gate.setThresholdDb(p.gateThresh);
    if (changed(p.gateRelease, a.gateRelease)) gate.setReleaseMs(p.gateRelease);
    namBlock.setInputDb(p.namIn);
    namBlock.setOutputDb(p.namOut);
    if (changed(p.irLowCut, a.irLowCut)) irBlock.setLowCutHz(p.irLowCut);
    if (changed(p.irHighCut, a.irHighCut)) irBlock.setHighCutHz(p.irHighCut);
    irBlock.setMix(p.irMix / 100.0f);
    for (int b = 0; b < 5; ++b)
        eq.setBandDb(b, p.eqBands[(size_t) b]);
    eq.setLevelDb(p.eqLevel);
    if (changed(p.dlyTime, a.dlyTime)) delay.setTimeMs(p.dlyTime);
    delay.setFeedback(p.dlyFeedback / 100.0f);
    delay.setMix(p.dlyMix / 100.0f);
    if (changed(p.rvbDecay, a.rvbDecay)) reverb.setDecaySeconds(p.rvbDecay);
    if (changed(p.rvbMix, a.rvbMix)) reverb.setMix(p.rvbMix / 100.0f);
    applied = p;
}

void SignalChain::process(const float* in, float* outL, float* outR, int n) noexcept
{
    for (int off = 0; off < n; off += maxBlock)
        processChunk(in + off, outL + off, outR + off, std::min(maxBlock, n - off));
}

void SignalChain::processChunk(const float* in, float* outL, float* outR, int n) noexcept
{
    const auto& p = params;
    float* x = mono.data();
    float pin = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        x[i] = in[i] * inGainLin;
        pin = std::max(pin, std::abs(x[i]));
    }

    if (p.gateOn) gate.process(x, n);
    if (p.namOn) namBlock.process(x, n);
    if (p.irOn) irBlock.process(x, n);
    if (p.eqOn) eq.process(x, n);

    if (p.dlyOn)
        delay.process(x, outL, outR, n);
    else
    {
        std::copy(x, x + n, outL);
        std::copy(x, x + n, outR);
    }
    if (p.rvbOn) reverb.process(outL, outR, n);

    float pout = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        outL[i] *= outGainLin;
        outR[i] *= outGainLin;
        pout = std::max(pout, std::max(std::abs(outL[i]), std::abs(outR[i])));
    }
    inPeak = pin;
    outPeak = pout;
}
