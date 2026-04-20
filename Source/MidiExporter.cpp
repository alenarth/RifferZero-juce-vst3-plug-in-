#include "MidiExporter.h"

bool MidiExporter::exportToFile(const std::vector<MidiEvent>& events,
                                 double bpm,
                                 double totalBeats,
                                 const juce::File& file)
{
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(480);

    juce::MidiMessageSequence track;

    // Tempo meta event (microseconds per beat)
    int usPerBeat = juce::roundToInt(60000000.0 / bpm);
    track.addEvent(juce::MidiMessage::tempoMetaEvent(usPerBeat), 0);

    // 4/4 time signature
    track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);

    const double ticksPerBeat = 480.0;

    for (const auto& e : events)
    {
        int startTick = juce::roundToInt(e.startBeat * ticksPerBeat);
        int endTick   = juce::roundToInt((e.startBeat + e.durationBeats) * ticksPerBeat);
        endTick = juce::jmax(startTick + 1, endTick);

        track.addEvent(juce::MidiMessage::noteOn (1, e.pitch, (juce::uint8)e.velocity), startTick);
        track.addEvent(juce::MidiMessage::noteOff(1, e.pitch, (juce::uint8)64),         endTick);
    }

    int endTick = juce::roundToInt(totalBeats * ticksPerBeat) + 480;
    track.addEvent(juce::MidiMessage::endOfTrack(), endTick);

    track.updateMatchedPairs();
    midiFile.addTrack(track);

    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) return false;

    return midiFile.writeTo(stream);
}
