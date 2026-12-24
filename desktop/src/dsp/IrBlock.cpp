#include "IrBlock.h"
#include <algorithm>
#include "Text.h"

void IrBlock::prepare(double sr, int block)
{
    sampleRate = sr;
    maxBlock = std::max(block, 1);
    dry.assign((size_t) maxBlock, 0.0f);
    convolution.prepare({ sr, (juce::uint32) maxBlock, 1 });
    updateFilters();
    reset();
}

LoadResult IrBlock::load(const juce::File& file)
{
    LoadResult r;
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        r.message = "\"" + file.getFileName() + tr("\" non è un file audio valido");
        return r;
    }
    const int len = (int) std::min<juce::int64>(reader->lengthInSamples, (juce::int64) reader->sampleRate * 20);
    juce::AudioBuffer<float> buf(1, len);
    reader->read(&buf, 0, len, 0, true, false); // solo il primo canale

    r.ok = true;
    r.fileSampleRate = reader->sampleRate;
    r.lengthSamples = len;
    r.message = "IR caricata: " + file.getFileName();
    // La convoluzione di JUCE ricampiona e scambia l'IR in sicurezza rispetto al thread audio.
    convolution.loadImpulseResponse(std::move(buf), reader->sampleRate,
                                    juce::dsp::Convolution::Stereo::no,
                                    juce::dsp::Convolution::Trim::no,
                                    juce::dsp::Convolution::Normalise::yes);
    loaded = true;
    return r;
}

void IrBlock::settle()
{
    // prepare() completa i caricamenti in attesa e installa l'IR subito, senza dissolvenza.
    if (loaded.load()) convolution.prepare({ sampleRate, (juce::uint32) maxBlock, 1 });
}

void IrBlock::setLowCutHz(float hz) { if (hz != lowCutHz) { lowCutHz = hz; updateFilters(); } }
void IrBlock::setHighCutHz(float hz) { if (hz != highCutHz) { highCutHz = hz; updateFilters(); } }
void IrBlock::setMix(float m) { mix = std::clamp(m, 0.0f, 1.0f); }

void IrBlock::reset()
{
    convolution.reset();
    lowCut.reset();
    highCut.reset();
}

void IrBlock::updateFilters()
{
    const float nyq = (float) sampleRate * 0.49f;
    *lowCut.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sampleRate, std::clamp(lowCutHz, 10.0f, nyq));
    *highCut.coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(sampleRate, std::clamp(highCutHz, 100.0f, nyq));
}

void IrBlock::process(float* x, int n) noexcept
{
    if (! loaded.load())
        return;

    for (int off = 0; off < n; off += maxBlock)
    {
        const int len = std::min(maxBlock, n - off);
        float* p = x + off;
        std::copy(p, p + len, dry.begin());

        float* chans[] = { p };
        juce::dsp::AudioBlock<float> block(chans, 1, (size_t) len);
        convolution.process(juce::dsp::ProcessContextReplacing<float>(block));

        const bool useLow = lowCutHz > 20.0f, useHigh = highCutHz < 20000.0f;
        for (int i = 0; i < len; ++i)
        {
            float y = p[i];
            if (useLow) y = lowCut.processSample(y);
            if (useHigh) y = highCut.processSample(y);
            p[i] = dry[(size_t) i] * (1.0f - mix) + y * mix;
        }
    }
}
