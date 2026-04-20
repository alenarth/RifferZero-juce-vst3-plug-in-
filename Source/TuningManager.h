#pragma once
#include <JuceHeader.h>
#include <vector>

enum class Tuning
{
    StandardE = 0,
    DropD,
    DropC,
    DropB,
    OpenD,
    DStandard
};

class TuningManager
{
public:
    // MIDI note numbers for open strings, low to high
    static std::vector<int> getOpenStringMidi(Tuning tuning)
    {
        switch (tuning)
        {
            case Tuning::StandardE: return { 40, 45, 50, 55, 59, 64 }; // E2 A2 D3 G3 B3 E4
            case Tuning::DropD:     return { 38, 45, 50, 55, 59, 64 }; // D2 A2 D3 G3 B3 E4
            case Tuning::DropC:     return { 36, 43, 48, 53, 57, 62 }; // C2 G2 C3 F3 A3 D4
            case Tuning::DropB:     return { 35, 42, 47, 52, 56, 61 }; // B1 F#2 B2 E3 G#3 C#4
            case Tuning::OpenD:     return { 38, 45, 50, 54, 57, 62 }; // D2 A2 D3 F#3 A3 D4
            case Tuning::DStandard: return { 38, 43, 48, 53, 57, 62 }; // D2 G2 C3 F3 A3 D4
            default:                return { 40, 45, 50, 55, 59, 64 };
        }
    }

    static int getRootNote(Tuning tuning)
    {
        return getOpenStringMidi(tuning)[0];
    }

    // Notes available for riff generation: 3 lowest strings, frets 0-12
    static std::vector<int> getRiffNotes(Tuning tuning)
    {
        std::vector<int> notes;
        auto strings = getOpenStringMidi(tuning);
        for (int s = 0; s < 3; ++s)
            for (int fret = 0; fret <= 12; ++fret)
            {
                int note = strings[s] + fret;
                if (note >= 24 && note <= 84)
                    notes.push_back(note);
            }
        return notes;
    }

    static juce::String getTuningName(Tuning tuning)
    {
        switch (tuning)
        {
            case Tuning::StandardE: return "Standard E (E A D G B e)";
            case Tuning::DropD:     return "Drop D (D A D G B e)";
            case Tuning::DropC:     return "Drop C (C G C F A d)";
            case Tuning::DropB:     return "Drop B (B F# B E G# c#)";
            case Tuning::OpenD:     return "Open D (D A D F# A d)";
            case Tuning::DStandard: return "D Standard (D G C F A d)";
            default:                return "Standard E";
        }
    }
};
