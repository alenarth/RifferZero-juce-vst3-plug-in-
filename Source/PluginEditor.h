#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "MidiExporter.h"

// =============================================================================
// RifferLookAndFeel
// Dark metal theme: near-black BG, red accents, custom slider and button draw.
// =============================================================================

class RifferLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RifferLookAndFeel();

    // ── Slider ───────────────────────────────────────────────────────────────
    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    // ── Button ───────────────────────────────────────────────────────────────
    void drawButtonBackground(juce::Graphics&, juce::Button&,
                              const juce::Colour& backgroundColour,
                              bool highlighted, bool down) override;

    void drawButtonText(juce::Graphics&, juce::TextButton&,
                        bool highlighted, bool down) override;

    // ── ComboBox ─────────────────────────────────────────────────────────────
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox&) override;

    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
};

// =============================================================================
// RifferZeroAudioProcessorEditor
// =============================================================================

class RifferZeroAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit RifferZeroAudioProcessorEditor(RifferZeroAudioProcessor&);
    ~RifferZeroAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // ── Timer (polls processor for new MIDI events) ───────────────────────
    void timerCallback() override;

    // ── Button handlers ───────────────────────────────────────────────────
    void onGenerateClicked();
    void onExportClicked();
    void onRandomizeClicked();

    // ── Helpers ───────────────────────────────────────────────────────────
    RiffParameters buildParams() const;
    void           drawMidiDisplay(juce::Graphics&, juce::Rectangle<float> bounds);
    void           paintSectionBlock(juce::Graphics&, juce::Rectangle<int> bounds,
                                     const juce::String& title);

    // ── Core ─────────────────────────────────────────────────────────────
    RifferZeroAudioProcessor& processor;
    RifferLookAndFeel         lnf;

    // ── Header ────────────────────────────────────────────────────────────
    juce::Label titleLabel;
    juce::Label versionLabel;
    juce::Label subtitleLabel;

    // ── Subgênero ─────────────────────────────────────────────────────────
    juce::Label    subgenreLabel;
    juce::ComboBox subgenreCombo;

    // ── Afinação ──────────────────────────────────────────────────────────
    juce::Label    tuningLabel;
    juce::ComboBox tuningCombo;

    // ── Escala ────────────────────────────────────────────────────────────
    juce::Label    scaleLabel;
    juce::ComboBox scaleCombo;

    // ── Sliders ───────────────────────────────────────────────────────────
    juce::Label  bpmLabel,        complexityLabel;
    juce::Label  measuresLabel,   densityLabel,   syncopLabel;
    juce::Slider bpmSlider,       complexitySlider;
    juce::Slider measuresSlider,  densitySlider,  syncopSlider;

    // ── Buttons ───────────────────────────────────────────────────────────
    juce::TextButton generateButton  { "GENERATE"     };
    juce::TextButton exportButton    { "EXPORT MIDI"  };
    juce::TextButton randomizeButton { "RANDOMIZE ALL"};

    // ── Stored bounds for paint() (set in resized()) ─────────────────────
    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> comboSectionBounds;
    juce::Rectangle<int> sliderSectionBounds;
    juce::Rectangle<int> buttonSectionBounds;
    juce::Rectangle<int> displayBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RifferZeroAudioProcessorEditor)
};
