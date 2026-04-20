#include "PluginEditor.h"

// =============================================================================
// Layout constants
// =============================================================================

static constexpr int kW         = 480;   // plugin width
static constexpr int kH         = 706;   // plugin height
static constexpr int kMargin    = 12;    // outer margin
static constexpr int kPad       = 8;     // inner padding
static constexpr int kLabelW    = 128;   // left-side label width
static constexpr int kComboH    = 28;    // combo height
static constexpr int kRowH      = 44;    // combo row total height
static constexpr int kSliderH   = 44;    // slider row total height
static constexpr int kBtnH      = 40;    // button height
static constexpr int kSectionGap = 8;   // gap between sections

// Colour palette
static const juce::Colour kBgColour      { 0xff1a1a1a };
static const juce::Colour kPanelColour   { 0xff202020 };
static const juce::Colour kBorderColour  { 0xff383838 };
static const juce::Colour kTextColour    { 0xffe0e0e0 };
static const juce::Colour kMutedColour   { 0xff666666 };
static const juce::Colour kRedAccent     { 0xffcc0000 };
static const juce::Colour kRedDark       { 0xff8b0000 };
static const juce::Colour kRedBright     { 0xffff3333 };

// =============================================================================
// RifferLookAndFeel
// =============================================================================

RifferLookAndFeel::RifferLookAndFeel()
{
    // Window
    setColour(juce::ResizableWindow::backgroundColourId, kBgColour);

    // ComboBox
    setColour(juce::ComboBox::backgroundColourId,  kPanelColour);
    setColour(juce::ComboBox::outlineColourId,      kBorderColour);
    setColour(juce::ComboBox::textColourId,         kTextColour);
    setColour(juce::ComboBox::arrowColourId,        kRedAccent);
    setColour(juce::ComboBox::focusedOutlineColourId, kRedDark);

    // PopupMenu
    setColour(juce::PopupMenu::backgroundColourId,             juce::Colour(0xff1c1c1c));
    setColour(juce::PopupMenu::textColourId,                   kTextColour);
    setColour(juce::PopupMenu::headerTextColourId,             kRedAccent);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,  kRedDark);
    setColour(juce::PopupMenu::highlightedTextColourId,        juce::Colours::white);

    // Slider
    setColour(juce::Slider::trackColourId,               juce::Colour(0xff303030));
    setColour(juce::Slider::thumbColourId,               kRedAccent);
    setColour(juce::Slider::backgroundColourId,          kPanelColour);
    setColour(juce::Slider::textBoxTextColourId,         kTextColour);
    setColour(juce::Slider::textBoxBackgroundColourId,   juce::Colour(0xff1a1a1a));
    setColour(juce::Slider::textBoxOutlineColourId,      kBorderColour);
    setColour(juce::Slider::textBoxHighlightColourId,    kRedDark);

    // Label
    setColour(juce::Label::textColourId,            kTextColour);
    setColour(juce::Label::backgroundColourId,      juce::Colours::transparentBlack);
    setColour(juce::Label::outlineColourId,         juce::Colours::transparentBlack);

    // TextButton
    setColour(juce::TextButton::buttonColourId,    juce::Colour(0xff282828));
    setColour(juce::TextButton::buttonOnColourId,  kRedDark);
    setColour(juce::TextButton::textColourOffId,   kTextColour);
    setColour(juce::TextButton::textColourOnId,    juce::Colours::white);
}

// ─── Custom slider ────────────────────────────────────────────────────────────

void RifferLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float /*minSliderPos*/, float /*maxSliderPos*/,
                                          juce::Slider::SliderStyle style,
                                          juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height,
            sliderPos, 0.f, 0.f, style, slider);
        return;
    }

    const float trackH  = 4.0f;
    const float trackY  = (float)y + ((float)height - trackH) * 0.5f;
    const float thumbW  = 12.0f;
    const float thumbH  = 22.0f;
    const float thumbX  = sliderPos - thumbW * 0.5f;
    const float thumbY  = (float)y + ((float)height - thumbH) * 0.5f;

    // Track background
    g.setColour(juce::Colour(0xff2c2c2c));
    g.fillRoundedRectangle((float)x, trackY, (float)width, trackH, 2.0f);

    // Filled portion (left of thumb) — dark red → red gradient
    float fillW = sliderPos - (float)x;
    if (fillW > 0.5f)
    {
        juce::ColourGradient grad(kRedDark, (float)x, trackY,
                                   kRedAccent, sliderPos, trackY, false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle((float)x, trackY, fillW, trackH, 2.0f);
    }

    // Thumb body
    g.setColour(kRedAccent);
    g.fillRoundedRectangle(thumbX, thumbY, thumbW, thumbH, 3.0f);

    // Thumb highlight (top gloss)
    g.setColour(kRedBright.withAlpha(0.22f));
    g.fillRoundedRectangle(thumbX + 2.0f, thumbY + 2.0f, thumbW - 4.0f, 7.0f, 2.0f);

    // Thumb centre line
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.fillRect(thumbX + thumbW * 0.5f - 0.5f, thumbY + 4.0f, 1.0f, thumbH - 8.0f);
}

// ─── Custom button ────────────────────────────────────────────────────────────

void RifferLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& bgColour,
                                              bool highlighted,
                                              bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);

    juce::Colour fill = bgColour;
    if (down)        fill = fill.brighter(0.20f);
    else if (highlighted) fill = fill.brighter(0.10f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, 4.0f);

    // Border — brighter for generate, subtle for others
    auto border = (bgColour.getRed() > 100 && bgColour.getGreen() < 40)
                    ? kRedBright.withAlpha(0.50f)        // generate button border
                    : kBorderColour.withAlpha(0.80f);    // secondary button border
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
}

void RifferLookAndFeel::drawButtonText(juce::Graphics& g,
                                        juce::TextButton& button,
                                        bool /*highlighted*/, bool /*down*/)
{
    juce::Font f(juce::FontOptions("Courier New", 12.0f, juce::Font::bold));
    g.setFont(f);
    g.setColour(button.findColour(button.getToggleState()
                                  ? juce::TextButton::textColourOnId
                                  : juce::TextButton::textColourOffId));
    g.drawFittedText(button.getButtonText(),
                     button.getLocalBounds(),
                     juce::Justification::centred, 1, 1.0f);
}

// ─── Custom ComboBox ─────────────────────────────────────────────────────────

void RifferLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height,
                                      bool /*isButtonDown*/,
                                      int /*bX*/, int /*bY*/, int /*bW*/, int /*bH*/,
                                      juce::ComboBox& /*box*/)
{
    auto b = juce::Rectangle<float>(0.5f, 0.5f, (float)width - 1.0f, (float)height - 1.0f);

    g.setColour(kPanelColour);
    g.fillRoundedRectangle(b, 4.0f);

    g.setColour(kBorderColour);
    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    // Custom arrow
    auto arrowCx = (float)width - 14.0f;
    auto arrowCy = (float)height * 0.5f;

    juce::Path arrow;
    arrow.startNewSubPath(arrowCx - 4.5f, arrowCy - 2.0f);
    arrow.lineTo(arrowCx,          arrowCy + 3.0f);
    arrow.lineTo(arrowCx + 4.5f,   arrowCy - 2.0f);

    g.setColour(kRedAccent);
    g.strokePath(arrow, juce::PathStrokeType(1.8f,
        juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void RifferLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(8, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont(juce::Font(juce::FontOptions("Courier New", 12.0f, juce::Font::plain)));
}

// =============================================================================
// Constructor
// =============================================================================

RifferZeroAudioProcessorEditor::RifferZeroAudioProcessorEditor(RifferZeroAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    setSize(kW, kH);
    setResizable(false, false);

    // ── Header labels ─────────────────────────────────────────────────────
    titleLabel.setText("RIFFER ZERO", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(juce::FontOptions("Courier New", 26.0f, juce::Font::bold)));
    titleLabel.setColour(juce::Label::textColourId, kRedAccent);
    titleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(titleLabel);

    versionLabel.setText("v1.0.0", juce::dontSendNotification);
    versionLabel.setFont(juce::Font(juce::FontOptions("Courier New", 11.0f, juce::Font::plain)));
    versionLabel.setColour(juce::Label::textColourId, kMutedColour);
    versionLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(versionLabel);

    subtitleLabel.setText("ALGORITHMIC METAL RIFF GENERATOR", juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(juce::FontOptions("Courier New", 9.0f, juce::Font::plain)));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff555555));
    subtitleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(subtitleLabel);

    // ── Combo helper ──────────────────────────────────────────────────────
    auto setupCombo = [&](juce::ComboBox& cb, juce::Label& lb, const juce::String& name)
    {
        lb.setText(name, juce::dontSendNotification);
        lb.setFont(juce::Font(juce::FontOptions("Courier New", 11.0f, juce::Font::plain)));
        lb.setColour(juce::Label::textColourId, kMutedColour);
        addAndMakeVisible(lb);
        addAndMakeVisible(cb);
    };

    setupCombo(subgenreCombo, subgenreLabel, "SUBGÊNERO");
    subgenreCombo.addItem("Thrash Metal",  1);
    subgenreCombo.addItem("Metalcore",     2);
    subgenreCombo.addItem("Djent",         3);
    subgenreCombo.addItem("Classic Metal", 4);
    subgenreCombo.addItem("Death Metal",   5);
    subgenreCombo.addItem("Black Metal",   6);
    subgenreCombo.addItem("Doom Metal",    7);
    subgenreCombo.setSelectedId(1);

    setupCombo(tuningCombo, tuningLabel, "AFINAÇÃO");
    tuningCombo.addItem("Standard E (E A D G B e)", 1);
    tuningCombo.addItem("Drop D (D A D G B e)",     2);
    tuningCombo.addItem("Drop C (C G C F A d)",     3);
    tuningCombo.addItem("Drop B (B F# B E G# c#)",  4);
    tuningCombo.addItem("Open D (D A D F# A d)",    5);
    tuningCombo.addItem("D Standard (D G C F A d)", 6);
    tuningCombo.setSelectedId(1);

    setupCombo(scaleCombo, scaleLabel, "ESCALA");
    scaleCombo.addItem("Menor Natural",     1);
    scaleCombo.addItem("Pentatônica Menor", 2);
    scaleCombo.addItem("Frígio",            3);
    scaleCombo.addItem("Lócrio",            4);
    scaleCombo.addItem("Phrygian Dominant", 5);
    scaleCombo.setSelectedId(1);

    // ── Slider helper ─────────────────────────────────────────────────────
    auto setupSlider = [&](juce::Slider& sl, juce::Label& lb,
                            const juce::String& name,
                            double lo, double hi, double def)
    {
        lb.setText(name, juce::dontSendNotification);
        lb.setFont(juce::Font(juce::FontOptions("Courier New", 11.0f, juce::Font::plain)));
        lb.setColour(juce::Label::textColourId, kMutedColour);
        addAndMakeVisible(lb);

        sl.setRange(lo, hi, 1.0);
        sl.setValue(def, juce::dontSendNotification);
        sl.setSliderStyle(juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 22);
        addAndMakeVisible(sl);
    };

    setupSlider(bpmSlider,        bpmLabel,        "BPM",         40,  280, 120);
    setupSlider(complexitySlider, complexityLabel, "COMPLEXIDADE",  1,   10,   5);
    setupSlider(measuresSlider,   measuresLabel,   "DURAÇÃO",       1,    8,   2);
    setupSlider(densitySlider,    densityLabel,    "DENSIDADE",     1,   10,   5);
    setupSlider(syncopSlider,     syncopLabel,     "SYNCOPATION",   0,   10,   5);

    // ── Buttons ───────────────────────────────────────────────────────────
    generateButton.setColour(juce::TextButton::buttonColourId,   kRedDark);
    generateButton.setColour(juce::TextButton::buttonOnColourId, kRedAccent);
    generateButton.setColour(juce::TextButton::textColourOffId,  juce::Colours::white);
    generateButton.onClick = [this] { onGenerateClicked(); };
    addAndMakeVisible(generateButton);

    exportButton.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xff252525));
    exportButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff999999));
    exportButton.onClick = [this] { onExportClicked(); };
    addAndMakeVisible(exportButton);

    randomizeButton.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xff252525));
    randomizeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff999999));
    randomizeButton.onClick = [this] { onRandomizeClicked(); };
    addAndMakeVisible(randomizeButton);

    startTimerHz(10);
}

RifferZeroAudioProcessorEditor::~RifferZeroAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

// =============================================================================
// Timer
// =============================================================================

void RifferZeroAudioProcessorEditor::timerCallback()
{
    if (processor.newEventsReady.exchange(false))
        repaint();
}

// =============================================================================
// resized()  — single pass top-to-bottom layout
// =============================================================================

void RifferZeroAudioProcessorEditor::resized()
{
    int x = kMargin;
    int y = kMargin;
    int w = kW - kMargin * 2;

    // ── Header ────────────────────────────────────────────────────────────
    int headerTop = y;
    titleLabel  .setBounds(x,          y,      w - 60, 30);
    versionLabel.setBounds(x + w - 60, y,      60,     20);
    y += 30;
    subtitleLabel.setBounds(x, y, w, 14);
    y += 18;
    headerBounds = { 0, 0, kW, y + kMargin };
    y += kMargin;

    // ── Combos section ────────────────────────────────────────────────────
    int comboTop = y;
    y += kPad;

    auto comboRow = [&](juce::Label& lb, juce::ComboBox& cb)
    {
        lb.setBounds(x,           y + (kRowH - 14) / 2, kLabelW, 14);
        cb.setBounds(x + kLabelW, y + (kRowH - kComboH) / 2, w - kLabelW, kComboH);
        y += kRowH;
    };

    comboRow(subgenreLabel, subgenreCombo);
    comboRow(tuningLabel,   tuningCombo);
    comboRow(scaleLabel,    scaleCombo);
    y += kPad;
    comboSectionBounds = { 0, comboTop, kW, y - comboTop };

    // ── Sliders section ───────────────────────────────────────────────────
    int sliderTop = y;
    y += kPad;

    auto sliderRow = [&](juce::Label& lb, juce::Slider& sl)
    {
        lb.setBounds(x,           y + (kSliderH - 14) / 2, kLabelW, 14);
        sl.setBounds(x + kLabelW, y,                       w - kLabelW, kSliderH);
        y += kSliderH;
    };

    sliderRow(bpmLabel,        bpmSlider);
    sliderRow(complexityLabel, complexitySlider);
    sliderRow(measuresLabel,   measuresSlider);
    sliderRow(densityLabel,    densitySlider);
    sliderRow(syncopLabel,     syncopSlider);
    y += kPad;
    sliderSectionBounds = { 0, sliderTop, kW, y - sliderTop };

    // ── Buttons row ───────────────────────────────────────────────────────
    int btnTop = y;
    y += kPad;

    int genW  = (int)(w * 0.42f);
    int secW  = (w - genW - 8) / 2;

    generateButton .setBounds(x,                  y, genW,            kBtnH);
    exportButton   .setBounds(x + genW + 4,        y, secW,            kBtnH);
    randomizeButton.setBounds(x + genW + secW + 8, y, secW,            kBtnH);

    y += kBtnH + kPad;
    buttonSectionBounds = { 0, btnTop, kW, y - btnTop };

    // ── MIDI Display panel (fills remaining height) ───────────────────────
    int displayTop = y;
    displayBounds  = { 0, displayTop, kW, kH - displayTop };
}

// =============================================================================
// paint()
// =============================================================================

void RifferZeroAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBgColour);

    // ── Header block ──────────────────────────────────────────────────────
    {
        // Background panel
        g.setColour(juce::Colour(0xff1f1f1f));
        g.fillRect(headerBounds);

        // Left red accent stripe
        g.setColour(kRedAccent);
        g.fillRect(0, 0, 3, headerBounds.getHeight());

        // Bottom border
        g.setColour(kRedDark.withAlpha(0.6f));
        g.fillRect(0, headerBounds.getBottom() - 1, kW, 1);
    }

    // ── Combos section ────────────────────────────────────────────────────
    paintSectionBlock(g, comboSectionBounds, "");

    // ── Sliders section ───────────────────────────────────────────────────
    paintSectionBlock(g, sliderSectionBounds, "");

    // ── Buttons section ───────────────────────────────────────────────────
    {
        g.setColour(kBgColour);
        g.fillRect(buttonSectionBounds);
    }

    // ── MIDI Display panel ────────────────────────────────────────────────
    {
        auto db = displayBounds.toFloat();

        // Panel background
        g.setColour(juce::Colour(0xff1e1e1e));
        g.fillRect(db);

        // Top border line
        g.setColour(kBorderColour);
        g.fillRect(0.0f, db.getY(), (float)kW, 1.0f);

        // "MIDI DISPLAY" header bar
        float headerH = 22.0f;
        g.setColour(juce::Colour(0xff232323));
        g.fillRect(db.getX(), db.getY(), db.getWidth(), headerH);

        // Label text
        g.setFont(juce::Font(juce::FontOptions("Courier New", 9.5f, juce::Font::bold)));
        g.setColour(kMutedColour);
        g.drawText("MIDI DISPLAY",
                   (int)db.getX() + kMargin, (int)db.getY() + 4,
                   150, 14, juce::Justification::centredLeft);

        // Right: note count or placeholder
        int noteCount = (int)processor.getEvents().size();
        juce::String info = noteCount > 0
            ? (juce::String(noteCount) + " NOTES  |  "
               + juce::String(processor.getTotalBeats(), 0) + " BEATS")
            : "NO RIFF LOADED";

        g.setColour(noteCount > 0 ? juce::Colour(0xff4a4a4a) : juce::Colour(0xff383838));
        g.drawText(info,
                   (int)db.getX(), (int)db.getY() + 4,
                   (int)db.getWidth() - kMargin, 14,
                   juce::Justification::centredRight);

        // Header bottom border
        g.setColour(kBorderColour);
        g.fillRect(db.getX(), db.getY() + headerH, db.getWidth(), 1.0f);

        // Grid content area
        auto gridRect = juce::Rectangle<float>(
            db.getX() + 2, db.getY() + headerH + 2,
            db.getWidth() - 4, db.getBottom() - (db.getY() + headerH + 2) - 2);

        if (gridRect.getHeight() > 20.0f)
            drawMidiDisplay(g, gridRect);
    }
}

// =============================================================================
// paintSectionBlock  — slightly elevated panel behind a group of controls
// =============================================================================

void RifferZeroAudioProcessorEditor::paintSectionBlock(juce::Graphics& g,
                                                         juce::Rectangle<int> b,
                                                         const juce::String& /*title*/)
{
    g.setColour(juce::Colour(0xff1e1e1e));
    g.fillRect(b);

    g.setColour(kBorderColour.withAlpha(0.4f));
    g.fillRect(b.getX(), b.getBottom() - 1, b.getWidth(), 1);
}

// =============================================================================
// drawMidiDisplay  — mini piano roll
// =============================================================================

void RifferZeroAudioProcessorEditor::drawMidiDisplay(juce::Graphics& g,
                                                       juce::Rectangle<float> b)
{
    const auto& events    = processor.getEvents();
    const double totalBts = processor.getTotalBeats();

    if (events.empty() || totalBts <= 0.0)
    {
        g.setFont(juce::Font(juce::FontOptions("Courier New", 11.0f, juce::Font::plain)));
        g.setColour(juce::Colour(0xff3a3a3a));
        g.drawFittedText(
            "Pressione GENERATE para criar um riff",
            b.toNearestInt(), juce::Justification::centred, 1);
        return;
    }

    // Find pitch range across all events
    int minP = 127, maxP = 0;
    for (const auto& e : events)
    {
        minP = juce::jmin(minP, e.pitch);
        maxP = juce::jmax(maxP, e.pitch);
    }
    if (minP >= maxP) { --minP; ++maxP; }

    const float bx = b.getX();
    const float bw = b.getWidth();
    const float by = b.getY();
    const float bh = b.getHeight();
    const float pRange = (float)(maxP - minP);

    // Beat vertical guides
    g.setColour(juce::Colour(0xff262626));
    for (int beat = 0; beat <= (int)totalBts; ++beat)
    {
        float fx = bx + (float)(beat / totalBts) * bw;
        g.drawVerticalLine((int)fx, by, by + bh);
    }

    // Measure guides (every 4 beats) — brighter
    g.setColour(juce::Colour(0xff333333));
    for (int m = 0; (double)m * 4.0 <= totalBts; ++m)
    {
        float fx = bx + (float)(m * 4.0 / totalBts) * bw;
        g.fillRect(fx, by, 1.0f, bh);
    }

    // Note bars
    for (const auto& e : events)
    {
        float nx = bx + (float)(e.startBeat / totalBts) * bw;
        float nw = juce::jmax(2.5f, (float)(e.durationBeats / totalBts) * bw - 1.0f);

        float pitchT = (float)(e.pitch  - minP) / pRange;
        float velT   = (float) e.velocity / 127.0f;

        // Y: high pitch → top, low pitch → bottom
        float ny = by + bh - pitchT * bh;
        float nh = juce::jlimit(3.0f, 14.0f, bh / pRange + 2.0f);

        // Colour: dark red (low, quiet) → bright orange-red (high, loud)
        auto noteClr = juce::Colour(
            (juce::uint8)juce::jlimit(0, 255, 140 + (int)(pitchT * 80)),
            (juce::uint8)juce::jlimit(0, 255,  8  + (int)(pitchT * 60)),
            (juce::uint8)8
        ).withAlpha(0.45f + velT * 0.55f);

        g.setColour(noteClr);
        g.fillRoundedRectangle(nx, ny - nh * 0.5f, nw, nh, 1.5f);
    }
}

// =============================================================================
// buildParams
// =============================================================================

RiffParameters RifferZeroAudioProcessorEditor::buildParams() const
{
    RiffParameters p;
    p.subgenre    = static_cast<Subgenre>(subgenreCombo  .getSelectedId() - 1);
    p.tuning      = static_cast<Tuning>  (tuningCombo    .getSelectedId() - 1);
    p.scale       = static_cast<Scale>   (scaleCombo     .getSelectedId() - 1);
    p.bpm         =        bpmSlider     .getValue();
    p.complexity  = (int)  complexitySlider.getValue();
    p.measures    = (int)  measuresSlider  .getValue();
    p.density     = (int)  densitySlider   .getValue();
    p.syncopation = (int)  syncopSlider    .getValue();
    return p;
}

// =============================================================================
// Button handlers
// =============================================================================

void RifferZeroAudioProcessorEditor::onGenerateClicked()
{
    processor.generateRiff(buildParams());
}

void RifferZeroAudioProcessorEditor::onExportClicked()
{
    if (processor.getEvents().empty())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "Export MIDI",
            "Gere um riff primeiro com GENERATE.",
            "OK");
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Salvar arquivo MIDI",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
            .getChildFile("riff.mid"),
        "*.mid");

    chooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result == juce::File{}) return;

            bool ok = MidiExporter::exportToFile(
                processor.getEvents(),
                processor.getBpm(),
                processor.getTotalBeats(),
                result);

            juce::AlertWindow::showMessageBoxAsync(
                ok ? juce::MessageBoxIconType::InfoIcon
                   : juce::MessageBoxIconType::WarningIcon,
                "Export MIDI",
                ok ? "Salvo em:\n" + result.getFullPathName()
                   : "Erro ao salvar o arquivo.",
                "OK");
        });
}

void RifferZeroAudioProcessorEditor::onRandomizeClicked()
{
    juce::Random rnd(juce::Time::currentTimeMillis());

    subgenreCombo  .setSelectedId(1 + rnd.nextInt(7));
    tuningCombo    .setSelectedId(1 + rnd.nextInt(6));
    scaleCombo     .setSelectedId(1 + rnd.nextInt(5));
    bpmSlider      .setValue(60   + rnd.nextInt(181));
    complexitySlider.setValue(1   + rnd.nextInt(10));
    measuresSlider .setValue(1    + rnd.nextInt(8));
    densitySlider  .setValue(1    + rnd.nextInt(10));
    syncopSlider   .setValue(rnd.nextInt(11));

    onGenerateClicked();
}
