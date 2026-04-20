#pragma once
#include <JuceHeader.h>
#include "RiffGenerator.h"

class MidiExporter
{
public:
    static bool exportToFile(const std::vector<MidiEvent>& events,
                              double bpm,
                              double totalBeats,
                              const juce::File& file);
};
