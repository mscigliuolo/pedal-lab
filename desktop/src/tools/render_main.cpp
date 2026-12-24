// pedallab-render <input.wav> <preset.json> <output.wav> [--library <cartella>]
// Elabora un WAV con la catena di Pedal Lab e scrive un WAV stereo a 24 bit alla stessa frequenza.
// Codici di uscita: 0 ok, 2 argomenti errati, 3 ingresso illeggibile, 4 preset non valido, 5 scrittura fallita.
#include <iostream>
#include <juce_audio_formats/juce_audio_formats.h>
#include "chain/ChainEngine.h"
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

    for (const auto& w : report.warnings) warn(w);
    if (!reachesOutput(report.chain)) warn(juce::String::fromUTF8("nessun percorso arriva all'uscita: il file sarà muto"));

    ChainEngine chain;
    chain.setSlotValues(report.chain);
    for (const auto& issue : chain.setChain(report.chain))
        if (!issue.missing) warn(issue.message); // i file mancanti sono già in report.missingFiles
    chain.prepare(rate, kBlock);
    chain.setGains(report.chain.inGain, report.chain.outGain);
    for (const auto& b : report.chain.blocks)
        if (const auto w = chain.info(b.slot).warning; w.isNotEmpty()) warn(w);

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
