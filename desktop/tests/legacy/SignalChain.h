#pragma once
#include <atomic>
#include <vector>
#include "dsp/DelayBlock.h"
#include "dsp/Eq5Band.h"
#include "dsp/IrBlock.h"
#include "dsp/NamBlock.h"
#include "dsp/NoiseGate.h"
#include "ChainParams.h"
#include "dsp/ReverbBlock.h"

// Catena a ordine fisso: in_gain → gate → NAM → IR → EQ → (mono→stereo) delay → riverbero → out_gain.
// Un blocco spento viene saltato. process() accetta qualunque n e lo suddivide in blocchi da maxBlock.
class SignalChain
{
public:
    void prepare(double sampleRate, int maxBlock);
    void setParams(const ChainParams& p); // chiamata dal thread audio: applica solo ciò che cambia
    void process(const float* in, float* outL, float* outR, int n) noexcept;
    void reset();

    NamBlock& nam() { return namBlock; }
    IrBlock& ir() { return irBlock; }
    const NamBlock& nam() const { return namBlock; }
    const IrBlock& ir() const { return irBlock; }
    float inputPeak() const { return inPeak.load(); }
    float outputPeak() const { return outPeak.load(); }
    int latencySamples() const { return irBlock.latencySamples(); }

private:
    void processChunk(const float* in, float* outL, float* outR, int n) noexcept;
    void apply(const ChainParams& p, bool force);

    NoiseGate gate;
    NamBlock namBlock;
    IrBlock irBlock;
    Eq5Band eq;
    DelayBlock delay;
    ReverbBlock reverb;

    ChainParams params, applied;
    bool firstApply = true;
    std::vector<float> mono;
    int maxBlock = 512;
    float inGainLin = 1.0f, outGainLin = 1.0f;
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
};
