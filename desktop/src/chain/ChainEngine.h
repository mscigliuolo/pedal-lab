#pragma once
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "BlockProcessor.h"
#include "ChainModel.h"

// Suona una Chain. setChain() prepara il nuovo grafo sul thread dei messaggi; process() lo prende
// abbassando il volume per 5 ms, scambiando e rialzandolo. I pedali con lo stesso uid conservano il loro stato.
class ChainEngine
{
public:
    struct Issue { int slot; juce::String message; bool missing; };
    struct Info { bool loaded = false; double sampleRate = 0; int length = 0; juce::String warning; };

    ChainEngine();
    ~ChainEngine();

    // ---- Thread dei messaggi ----
    void prepare(double sampleRate, int maxBlock); // audio fermo
    void reset();                                  // audio fermo
    // Da chiamare prima di cambiare i valori dei posti per una nuova catena: il grafo in uso li ignora.
    void beginEdit() { ++epoch; }
    std::vector<Issue> setChain(const Chain&);
    LoadResult loadInto(int slot, const juce::File&); // se fallisce resta la cattura di prima
    void setLinkGain(int from, int to, float db);
    Info info(int slot) const;
    int latencySamples() const { return latency; }

    // Valori dei posti, normalizzati 0…1: interni oppure dei parametri del plugin.
    void bindSlot(int slot, const std::atomic<float>* on, const std::array<const std::atomic<float>*, kMaxControls>& values);
    void setSlotValues(const Chain&); // scrive i valori interni

    // ---- Thread audio ----
    void setGains(float inDb, float outDb) noexcept;
    void process(const float* in, float* L, float* R, int n) noexcept;

    float inputPeak() const { return inPeak.load(); }
    float outputPeak() const { return outPeak.load(); }

    std::function<std::shared_ptr<BlockProcessor>(const juce::String&)> factory = makeBlockProcessor;

private:
    struct Instance
    {
        int uid = 0;
        juce::String type, file;
        std::shared_ptr<BlockProcessor> proc;
        std::array<float, kMaxControls> applied {};
        float wet = 1.0f; // 0 = spento, 1 = acceso
        bool loaded = false;
        LoadResult result;
    };
    struct Input
    {
        int source = -1; // indice del nodo; -1 = ingresso della catena
        std::shared_ptr<std::atomic<float>> gain;
        float current = 1.0f;
        std::vector<float> dl, dr; // ritardo che allinea i percorsi
        int pos = 0;
    };
    struct Node
    {
        int slot = 0;
        const BlockTypeSpec* spec = nullptr;
        std::shared_ptr<Instance> inst;
        std::vector<Input> in;
        std::vector<float> L, R;
        std::vector<float> dl, dr; // ritardo del suono diretto, lungo quanto quello del pedale
        size_t pos = 0;
        bool stereo = false;
    };
    struct Graph
    {
        std::vector<Node> nodes; // in ordine di colonna
        std::vector<Input> out;
        int epoch = 0;
    };
    struct SlotValues
    {
        const std::atomic<float>* on = nullptr;
        std::array<const std::atomic<float>*, kMaxControls> v {};
    };

    std::unique_ptr<Graph> build(const Chain&);
    void sizeBuffers(Graph&);
    void collect();
    void processChunk(const float* in, float* L, float* R, int n) noexcept;
    void applyControls(Graph&) noexcept;
    bool mix(std::vector<Input>&, float* L, float* R, int n) noexcept;
    void runNode(Node&, int n) noexcept;
    void fade(float* L, float* R, int n, float from) const noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512, latency = 0;
    std::map<int, std::shared_ptr<Instance>> instances; // slot → istanza
    std::map<std::pair<int, int>, std::shared_ptr<std::atomic<float>>> gains;

    std::array<SlotValues, kMaxSlots> slots;
    std::array<std::array<std::atomic<float>, kMaxControls + 1>, kMaxSlots> internal; // ultimo = acceso

    std::atomic<int> epoch { 0 };
    std::atomic<Graph*> pending { nullptr };
    std::array<std::atomic<Graph*>, 4> retired {};

    // Solo thread audio (o audio fermo).
    std::unique_ptr<Graph> active;
    std::vector<float> input, dryL, dryR;
    float duck = 1.0f, duckStep = 0.0f, inGain = 1.0f, outGain = 1.0f;
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
};
