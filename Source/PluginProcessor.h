#pragma once
#include <JuceHeader.h>
#include "RiffGenerator.h"
#include <atomic>

class RifferZeroAudioProcessor : public juce::AudioProcessor
{
public:
    RifferZeroAudioProcessor();
    ~RifferZeroAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool   acceptsMidi()        const override  { return true;  }
    bool   producesMidi()       const override  { return true;  }
    bool   isMidiEffect()       const override  { return false; }
    double getTailLengthSeconds() const override { return 0.0;  }

    int  getNumPrograms()                                   override { return 1;  }
    int  getCurrentProgram()                                override { return 0;  }
    void setCurrentProgram(int)                             override {}
    const juce::String getProgramName(int)                  override { return {}; }
    void changeProgramName(int, const juce::String&)        override {}

    void getStateInformation(juce::MemoryBlock& destData)              override;
    void setStateInformation(const void* data, int sizeInBytes)        override;

    // Called from the editor thread to produce a new riff
    void generateRiff(const RiffParameters& params);

    const std::vector<MidiEvent>& getEvents()    const { return playbackEvents; }
    double                        getTotalBeats() const { return riffTotalBeats; }
    double                        getBpm()        const { return currentBpm; }

    std::atomic<bool> newEventsReady { false };

private:
    RiffGenerator          generator;
    double                 currentSampleRate = 44100.0;
    double                 currentBpm        = 120.0;
    double                 riffTotalBeats    = 0.0;

    // Shared between audio thread (read) and main thread (write)
    std::vector<MidiEvent> playbackEvents;
    juce::CriticalSection  eventsLock;

    // Detect transport position jumps to avoid stuck notes
    double prevPpqPosition = -1.0;

    void sendAllNotesOff(juce::MidiBuffer& midi, int samplePos);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RifferZeroAudioProcessor)
};
