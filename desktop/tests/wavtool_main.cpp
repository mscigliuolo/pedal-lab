// Strumento dei test: "make-di <out.wav>" genera 10 s di DI sintetica (accordi) a 48 kHz mono 24 bit;
// "info <file.wav>" stampa "channels=<n> samples=<n> rate=<n> bits=<n>".
#include <cmath>
#include <iostream>
#include <juce_audio_formats/juce_audio_formats.h>

int main(int argc, char* argv[])
{
    if (argc != 3) return 2;
    const juce::String cmd(argv[1]);
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[2]));

    if (cmd == "info")
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file));
        if (r == nullptr) return 3;
        std::cout << "channels=" << r->numChannels << " samples=" << r->lengthInSamples
                  << " rate=" << (int) r->sampleRate << " bits=" << r->bitsPerSample << "\n";
        return 0;
    }
    if (cmd == "make-di")
    {
        constexpr double rate = 48000.0;
        const int len = (int) (rate * 10);
        // Quattro accordi da 2,5 s (Mi, La, Re, Si minore), corde pizzicate con decadimento.
        const double chords[4][3] = { { 82.41, 123.47, 164.81 }, { 110.0, 164.81, 220.0 },
                                      { 146.83, 220.0, 293.66 }, { 123.47, 185.0, 246.94 } };
        juce::AudioBuffer<float> b(1, len);
        for (int i = 0; i < len; ++i)
        {
            const int c = std::min(3, (int) (i / (rate * 2.5)));
            const double t = std::fmod(i / rate, 2.5);
            double s = 0;
            for (double f : chords[c])
                for (int h = 1; h <= 4; ++h)
                    s += std::sin(2 * juce::MathConstants<double>::pi * f * h * t) / (h * h);
            b.setSample(0, i, (float) (0.12 * s * std::exp(-1.5 * t)));
        }
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
        juce::WavAudioFormat wav;
        auto w = wav.createWriterFor(stream, juce::AudioFormatWriterOptions {}
                                                 .withSampleRate(rate)
                                                 .withNumChannels(1)
                                                 .withBitsPerSample(24));
        return w != nullptr && w->writeFromAudioSampleBuffer(b, 0, len) ? 0 : 5;
    }
    return 2;
}
