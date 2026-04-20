#pragma once
#include <JuceHeader.h>
#include <vector>
#include <array>
#include "TuningManager.h"

enum class Subgenre
{
    ThrashMetal = 0,
    Metalcore,
    Djent,
    ClassicMetal,
    DeathMetal,
    BlackMetal,
    DoomMetal
};

enum class Scale
{
    NaturalMinor = 0,
    MinorPentatonic,
    Phrygian,
    Locrian,
    PhrygianDominant
};

struct MidiEvent
{
    int    pitch;
    int    velocity;
    double startBeat;
    double durationBeats;
};

struct RiffParameters
{
    Subgenre subgenre    = Subgenre::ThrashMetal;
    Tuning   tuning      = Tuning::StandardE;
    Scale    scale       = Scale::NaturalMinor;
    double   bpm         = 120.0;
    int      complexity  = 5;
    int      measures    = 2;
    int      density     = 5;
    int      syncopation = 5;
};

class RiffGenerator
{
public:
    RiffGenerator();

    void generate(const RiffParameters& params);

    const std::vector<MidiEvent>& getEvents()     const { return events; }
    double                        getTotalBeats()  const { return totalBeats; }

private:
    std::vector<MidiEvent> events;
    double                 totalBeats = 8.0;
    juce::Random           rng;

    std::vector<int> buildScale(int rootMidi, Scale scale,
                                const std::vector<int>& available) const;

    void generateThrash     (const RiffParameters& p, const std::vector<int>& sn);
    void generateMetalcore  (const RiffParameters& p, const std::vector<int>& sn);
    void generateDjent      (const RiffParameters& p, const std::vector<int>& sn);
    void generateClassicMetal(const RiffParameters& p, const std::vector<int>& sn);
    void generateDeathMetal (const RiffParameters& p, const std::vector<int>& sn);
    void generateBlackMetal (const RiffParameters& p, const std::vector<int>& sn);
    void generateDoomMetal  (const RiffParameters& p, const std::vector<int>& sn);

    void addNote(double beat, double duration, int pitch, int velocity);
    int  pickLow(const std::vector<int>& notes, int maxIdx = -1);
};
