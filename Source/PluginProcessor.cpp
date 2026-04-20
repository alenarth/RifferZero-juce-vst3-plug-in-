#include "PluginProcessor.h"
#include "PluginEditor.h"

// ─────────────────────────────────────────────────────────────────────────────
// Constructor / Destructor
// ─────────────────────────────────────────────────────────────────────────────

RifferZeroAudioProcessor::RifferZeroAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

RifferZeroAudioProcessor::~RifferZeroAudioProcessor() {}

// ─────────────────────────────────────────────────────────────────────────────
// Buses
// ─────────────────────────────────────────────────────────────────────────────

bool RifferZeroAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // We produce no meaningful audio, accept stereo/mono/disabled output and no input
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::disabled()
     && out != juce::AudioChannelSet::mono()
     && out != juce::AudioChannelSet::stereo())
        return false;

    auto in = layouts.getMainInputChannelSet();
    if (in != juce::AudioChannelSet::disabled()
     && in != juce::AudioChannelSet::mono()
     && in != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Prepare / Release
// ─────────────────────────────────────────────────────────────────────────────

void RifferZeroAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate  = sampleRate;
    prevPpqPosition    = -1.0;
}

void RifferZeroAudioProcessor::releaseResources() {}

// ─────────────────────────────────────────────────────────────────────────────
// Process block
// ─────────────────────────────────────────────────────────────────────────────

void RifferZeroAudioProcessor::sendAllNotesOff(juce::MidiBuffer& midi, int samplePos)
{
    for (int ch = 1; ch <= 16; ++ch)
        midi.addEvent(juce::MidiMessage::allNotesOff(ch), samplePos);
}

void RifferZeroAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages)
{
    // We generate MIDI, not audio — silence the output buffer
    buffer.clear();

    auto* playHead = getPlayHead();
    if (playHead == nullptr) return;

    auto posOpt = playHead->getPosition();
    if (!posOpt.hasValue()) return;

    if (!posOpt->getIsPlaying()) return;

    double bpm     = posOpt->getBpm().orFallback(120.0);
    double ppqPos  = posOpt->getPpqPosition().orFallback(0.0);

    currentBpm = bpm;

    const int    numSamples     = buffer.getNumSamples();
    const double beatsPerSample = bpm / (currentSampleRate * 60.0);
    const double blockEndBeat   = ppqPos + numSamples * beatsPerSample;

    // Detect transport jump (loop, rewind, etc.) → send notes-off
    if (prevPpqPosition >= 0.0 && ppqPos < prevPpqPosition - 0.5)
        sendAllNotesOff(midiMessages, 0);

    prevPpqPosition = blockEndBeat;

    juce::ScopedTryLock lk(eventsLock);
    if (!lk.isLocked()) return;

    if (playbackEvents.empty() || riffTotalBeats <= 0.0) return;

    const double riffLen = riffTotalBeats;

    for (const auto& ev : playbackEvents)
    {
        // Find every riff cycle that overlaps this block
        double firstBase = std::floor(ppqPos / riffLen) * riffLen;

        for (double base = firstBase; base < blockEndBeat; base += riffLen)
        {
            double noteOn  = base + ev.startBeat;
            double noteOff = noteOn + ev.durationBeats;

            if (noteOn >= ppqPos && noteOn < blockEndBeat)
            {
                int offset = juce::jlimit(0, numSamples - 1,
                    (int)((noteOn - ppqPos) / beatsPerSample));
                midiMessages.addEvent(
                    juce::MidiMessage::noteOn(1, ev.pitch, (juce::uint8)ev.velocity),
                    offset);
            }

            if (noteOff >= ppqPos && noteOff < blockEndBeat)
            {
                int offset = juce::jlimit(0, numSamples - 1,
                    (int)((noteOff - ppqPos) / beatsPerSample));
                midiMessages.addEvent(
                    juce::MidiMessage::noteOff(1, ev.pitch, (juce::uint8)0),
                    offset);
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Riff generation (called from main/editor thread)
// ─────────────────────────────────────────────────────────────────────────────

void RifferZeroAudioProcessor::generateRiff(const RiffParameters& params)
{
    currentBpm = params.bpm;
    generator.generate(params);

    {
        juce::ScopedLock lk(eventsLock);
        playbackEvents = generator.getEvents();
        riffTotalBeats = generator.getTotalBeats();
    }

    newEventsReady.store(true);
}

// ─────────────────────────────────────────────────────────────────────────────
// State
// ─────────────────────────────────────────────────────────────────────────────

void RifferZeroAudioProcessor::getStateInformation(juce::MemoryBlock& /*destData*/) {}
void RifferZeroAudioProcessor::setStateInformation(const void* /*data*/, int /*size*/) {}

// ─────────────────────────────────────────────────────────────────────────────
// Editor
// ─────────────────────────────────────────────────────────────────────────────

juce::AudioProcessorEditor* RifferZeroAudioProcessor::createEditor()
{
    return new RifferZeroAudioProcessorEditor(*this);
}

// ─────────────────────────────────────────────────────────────────────────────
// Plugin entry point
// ─────────────────────────────────────────────────────────────────────────────

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RifferZeroAudioProcessor();
}
