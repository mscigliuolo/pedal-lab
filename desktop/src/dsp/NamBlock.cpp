#include "NamBlock.h"
#include <algorithm>
#include <cmath>
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "Text.h"

NamBlock::NamBlock() = default;

NamBlock::~NamBlock()
{
    active.store(nullptr);
    std::lock_guard<std::mutex> lock(garbageMutex);
    garbage.clear();
}

void NamBlock::prepare(double sr, int block)
{
    sampleRate = sr;
    maxBlock = std::max(block, 1);
    scratch.assign((size_t) maxBlock, 0.0f);
    if (auto m = active.load())
        m->Reset(sampleRate, maxBlock); // l'audio è fermo durante prepare
}

LoadResult NamBlock::load(const juce::File& file)
{
    LoadResult r;
    try
    {
        std::unique_ptr<nam::DSP> dsp = nam::get_dsp(std::filesystem::path(file.getFullPathName().toWideCharPointer()));
        if (dsp == nullptr)
            throw std::runtime_error("modello vuoto");
        dsp->Reset(sampleRate, maxBlock); // prepara (e prewarm) qui, non nel thread audio

        const double expected = dsp->GetExpectedSampleRate();
        const double rate = expected > 0 ? expected : 48000.0; // file senza sample_rate: 48 kHz
        arbitraryRate = dsp->SupportsArbitrarySampleRate();

        std::shared_ptr<nam::DSP> fresh(std::move(dsp));
        auto old = active.exchange(fresh);
        modelRate = rate;
        if (old != nullptr)
        {
            std::lock_guard<std::mutex> lock(garbageMutex);
            garbage.push_back(std::move(old));
        }
        collectGarbage();

        r.ok = true;
        r.fileSampleRate = rate;
        r.message = "Modello caricato: " + file.getFileName();
    }
    catch (const std::exception& e)
    {
        r.message = "file .nam non valido: " + file.getFileName() + " (" + juce::String(e.what()) + ")";
    }
    return r;
}

void NamBlock::unload()
{
    if (auto old = active.exchange(nullptr))
    {
        std::lock_guard<std::mutex> lock(garbageMutex);
        garbage.push_back(std::move(old));
    }
    modelRate = 0.0;
    collectGarbage();
}

void NamBlock::collectGarbage()
{
    std::lock_guard<std::mutex> lock(garbageMutex);
    // use_count()==1: solo la lista lo tiene, quindi il thread audio non lo sta usando.
    garbage.erase(std::remove_if(garbage.begin(), garbage.end(),
                                 [](const auto& m) { return m.use_count() == 1; }),
                  garbage.end());
}

void NamBlock::setInputDb(float db) { inGain = std::pow(10.0f, db / 20.0f); }
void NamBlock::setOutputDb(float db) { outGain = std::pow(10.0f, db / 20.0f); }

bool NamBlock::hasModel() const { return active.load() != nullptr; }

juce::String NamBlock::sampleRateWarning(double deviceRate) const
{
    const double m = modelRate.load();
    if (m <= 0 || arbitraryRate.load() || std::abs(m - deviceRate) < 0.5)
        return {};
    const auto M = juce::String((int) std::lround(m)), D = juce::String((int) std::lround(deviceRate));
    return tr("Il modello è a ") + M + " Hz, la scheda a " + D + " Hz: imposta la scheda a " + M + " Hz";
}

void NamBlock::process(float* x, int n) noexcept
{
    const auto model = active.load(std::memory_order_acquire);
    if (model == nullptr)
        return;
    const float gi = inGain.load(), go = outGain.load();
    for (int off = 0; off < n; off += maxBlock)
    {
        const int len = std::min(maxBlock, n - off);
        float* p = x + off;
        for (int i = 0; i < len; ++i) p[i] *= gi;
        float* in[] = { p };
        float* out[] = { scratch.data() };
        model->process(in, out, len);
        for (int i = 0; i < len; ++i) p[i] = scratch[(size_t) i] * go;
    }
}
