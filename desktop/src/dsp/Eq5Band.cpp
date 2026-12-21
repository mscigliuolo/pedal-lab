#include "Eq5Band.h"

void Eq5Band::prepare(double sr)
{
    sampleRate = sr;
    for (int b = 0; b < 5; ++b)
        updateBand(b);
    reset();
}

void Eq5Band::setBandDb(int band, float db)
{
    if (band < 0 || band >= 5 || bandDb[(size_t) band] == db)
        return;
    bandDb[(size_t) band] = db;
    updateBand(band);
}

void Eq5Band::setLevelDb(float db) { levelGain = juce::Decibels::decibelsToGain(db); }

void Eq5Band::reset()
{
    for (auto& f : filters)
        f.reset();
}

void Eq5Band::updateBand(int b)
{
    const auto gain = juce::Decibels::decibelsToGain(bandDb[(size_t) b]);
    // I coefficienti si ricalcolano solo quando il valore cambia (setBandDb confronta prima).
    // ArrayCoefficients non alloca: si può chiamare dal thread audio.
    *filters[(size_t) b].coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
        sampleRate, frequencies[(size_t) b], 1.0, gain);
}

void Eq5Band::process(float* x, int n) noexcept
{
    for (int b = 0; b < 5; ++b)
        if (bandDb[(size_t) b] != 0.0f)
            for (int i = 0; i < n; ++i)
                x[i] = filters[(size_t) b].processSample(x[i]);

    if (levelGain != 1.0f)
        for (int i = 0; i < n; ++i)
            x[i] *= levelGain;
}
