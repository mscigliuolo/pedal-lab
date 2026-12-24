#pragma once
#include <array>
#include <set>
#include <vector>
#include <juce_core/juce_core.h>

// Descrizione della catena, senza audio. La Fila è una griglia con una riga sola.
constexpr int kMaxSlots = 24, kMaxControls = 8, kRows = 4, kCols = 12;
constexpr int kIn = -1, kOut = -2; // estremi dei collegamenti: ingresso e uscita

struct ControlSpec
{
    const char* id;
    const char* label;
    float min, max, def, step;
    const char* unit;
    const char* legacyId = nullptr;       // ID del parametro nei preset v1
    std::vector<const char*> options {};  // se c'è, il valore è la posizione in questo elenco
};

struct BlockTypeSpec
{
    const char* key;
    const char* name;
    const char* family; // gruppo nell'elenco dei pedali
    const char* hint;   // a cosa serve, in una frase
    int maxCount;
    bool usesFile;
    const char* legacyOn; // nullptr = pedale che nella 0.1 non c'era
    std::vector<ControlSpec> controls;
};

const std::vector<BlockTypeSpec>& blockTypes();
const BlockTypeSpec* findBlockType(const juce::String& key);

struct Block
{
    int slot = 0;          // posto fisso 0…23: è l'identità del pedale e dei suoi parametri nel plugin
    int uid = 0;           // identifica l'istanza audio: cambia quando si carica un preset
    juce::String type;
    int row = 0, col = 0;
    bool on = true;
    std::array<float, kMaxControls> values {}; // nelle unità della tabella
    juce::String file;     // cattura NAM o IR

    const BlockTypeSpec& spec() const { return *findBlockType(type); }
};

struct Link
{
    int from = kIn, to = kOut;
    float gainDb = 0.0f;
};

struct Chain
{
    bool grid = false;
    float inGain = 0.0f, outGain = 0.0f;
    std::vector<Block> blocks;
    std::vector<Link> links { Link {} };

    Block* find(int slot);
    const Block* find(int slot) const;
    Link* findLink(int from, int to);
    const Link* findLink(int from, int to) const;
    int count(const juce::String& type) const;
};

int newUid();
float clampControl(const ControlSpec&, double value);

// In Fila: ordina per colonna, rinumera e ricollega uno dopo l'altro (i volumi esistenti restano).
void relinkRow(Chain&);
// Toglie ciò che non è valido e restituisce gli avvisi da mostrare.
juce::StringArray sanitize(Chain&);
// Posti dei pedali che stanno su un percorso dall'ingresso all'uscita.
std::set<int> connectedSlots(const Chain&);
bool reachesOutput(const Chain&);
// NAM che ricevono un segnale già stereo (dopo un riverbero): lo sommano a mono.
std::set<int> monoSummed(const Chain&);
// Un solo percorso e nessun pedale scollegato: si può passare in Fila senza perdere niente.
bool isSinglePath(const Chain&);
// Il percorso più in alto, come Fila.
Chain mainPath(const Chain&);

juce::var chainToJson(const Chain&);                       // campi mode, in_gain, out_gain, blocks, links
Chain chainFromJson(const juce::var&, juce::StringArray& warnings);
