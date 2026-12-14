// pedallab-render <input.wav> <preset.json> <output.wav> [--library <cartella>]
// Elabora un WAV con la catena di Pedal Lab e scrive un WAV stereo a 24 bit alla stessa frequenza.
// Codici di uscita: 0 ok, 2 argomenti errati, 3 ingresso illeggibile, 4 preset non valido, 5 scrittura fallita.
#include <chrono>
#include <iostream>
#include <thread>
#include "dsp/SignalChain.h"
#include "preset/Preset.h"

namespace
{
constexpr int kBlock = 256;

void warn(const juce::String& s) { std::cerr << "avviso: " << s.toStdString() << "\n"; }

int usage()
{
    std::cerr << "uso: pedallab-render <input.wav> <preset.json> <output.wav> [--library <cartella>]\n";
    return 2;
}

// La convoluzione carica l'IR in modo asincrono: elabora silenzio finché il cambio è avvenuto.
void settle(SignalChain& chain)
{
    std::vector<float> in(kBlock, 0.0f), l(kBlock), r(kBlock);
    for (int i = 0; i < 100; ++i)
    {
        chain.process(in.data(), l.data(), r.data(), kBlock);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    chain.reset();
}
} // namespace

int main(int argc, char* argv[])
{
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add(juce::String::fromUTF8(argv[i]));

    const auto cwd = juce::File::getCurrentWorkingDirectory();
    juce::File library;
    if (const int li = args.indexOf("--library"); li >= 0)
    {
        if (li + 1 >= args.size()) return usage();
        library = cwd.getChildFile(args[li + 1]);
        args.removeRange(li, 2);
    }
    if (args.size() != 3) return usage();

    const auto inFile = cwd.getChildFile(args[0]), presetFile = cwd.getChildFile(args[1]),
               outFile = cwd.getChildFile(args[2]);
    if (library == juce::File()) library = presetFile.getParentDirectory();

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(inFile));
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        std::cerr << "errore: impossibile leggere " << inFile.getFullPathName().toStdString() << "\n";
        return 3;
    }
    const double rate = reader->sampleRate;
    const int len = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> input((int) reader->numChannels, len);
    reader->read(&input, 0, len, 0, true, true);

    const auto report = loadPresetFile(presetFile, library);
    if (!report.ok)
    {
        std::cerr << "errore: preset non valido: " << report.error.toStdString() << "\n";
        return 4;
    }
    for (const auto& b : report.unsupportedBlocks) warn("blocco non supportato: " + b);
    for (const auto& f : report.missingFiles) warn("file non trovato: " + f);

    SignalChain chain;
    chain.prepare(rate, kBlock);
    auto params = ChainParams::defaults();
    for (const auto& [id, v] : report.preset.params) params.set(id, v);
    chain.setParams(params);

    if (report.preset.namPath.isNotEmpty() && juce::File(report.preset.namPath).existsAsFile())
    {
        const auto r = chain.nam().load(juce::File(report.preset.namPath));
        if (!r.ok) warn(r.message);
        else if (auto w = chain.nam().sampleRateWarning(rate); w.isNotEmpty()) warn(w);
    }
    if (report.preset.irPath.isNotEmpty() && juce::File(report.preset.irPath).existsAsFile())
    {
        const auto r = chain.ir().load(juce::File(report.preset.irPath));
        if (!r.ok) warn(r.message);
        else settle(chain);
    }

    // Ingresso mono: media dei canali.
    std::vector<float> mono((size_t) len, 0.0f);
    for (int c = 0; c < input.getNumChannels(); ++c)
        juce::FloatVectorOperations::addWithMultiply(mono.data(), input.getReadPointer(c),
                                                     1.0f / (float) input.getNumChannels(), len);

    juce::AudioBuffer<float> output(2, len);
    for (int pos = 0; pos < len; pos += kBlock)
    {
        const int n = std::min(kBlock, len - pos);
        chain.process(mono.data() + pos, output.getWritePointer(0, pos), output.getWritePointer(1, pos), n);
    }

    outFile.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(outFile);
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions {}
                                                  .withSampleRate(rate)
                                                  .withNumChannels(2)
                                                  .withBitsPerSample(24));
    if (writer == nullptr || !writer->writeFromAudioSampleBuffer(output, 0, len))
    {
        std::cerr << "errore: impossibile scrivere " << outFile.getFullPathName().toStdString() << "\n";
        return 5;
    }
    return 0;
}
