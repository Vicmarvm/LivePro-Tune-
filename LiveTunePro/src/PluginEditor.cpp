#include "PluginEditor.h"

namespace Palette
{
    const juce::Colour bgOuter      (0xff101317);
    const juce::Colour bgMain       (0xff15191E);
    const juce::Colour bgRightPanel (0xff1A1F25);
    const juce::Colour divider      (0xff262D35);
    const juce::Colour textPrimary  (0xffF2F6FA);
    const juce::Colour textMuted    (0xff7E8A97);
    const juce::Colour cyan         (0xff42E8D8);
    const juce::Colour purple       (0xff9D7BFF);
    const juce::Colour lime         (0xffD4E157);
    const juce::Colour pillDark     (0xff1E242B);
    const juce::Colour pillBorder   (0xff323B45);
}

// ============================================================================
// AdvancedLookAndFeel
// ============================================================================
AdvancedLookAndFeel::AdvancedLookAndFeel()
{
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1B2027));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff26343B));
    setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::cyan);
}

void AdvancedLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                           float sliderPos, float startAngle, float endAngle, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(w), static_cast<float>(h)).reduced(6.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const auto angle = startAngle + sliderPos * (endAngle - startAngle);
    const auto accent = s.findColour(juce::Slider::rotarySliderFillColourId);
    const bool isMini = (radius < 30.0f);

    const float arcThickness = isMini ? 2.6f : (radius > 60.0f ? 4.8f : 4.0f);
    const float inset = isMini ? 5.5f : (radius > 60.0f ? 11.0f : 8.5f);

    if (!isMini)
    {
        // Sombra profunda debajo del potenciómetro
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cx - radius + inset - 1.0f, cy - radius + inset + 4.0f,
                      (radius - inset + 1.0f) * 2.0f, (radius - inset + 1.0f) * 2.0f);

        // Cuerpo metalico mate
        juce::ColourGradient capGrad(juce::Colour(0xff424952), cx - radius * 0.35f, cy - radius * 0.45f,
                                     juce::Colour(0xff23282E), cx + radius * 0.45f, cy + radius * 0.55f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - radius + inset, cy - radius + inset,
                      (radius - inset) * 2.0f, (radius - inset) * 2.0f);

        // Bisel fino del dial
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawEllipse(cx - radius + inset, cy - radius + inset,
                      (radius - inset) * 2.0f, (radius - inset) * 2.0f, 1.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xff1D2229));
        g.fillEllipse(cx - radius + inset, cy - radius + inset,
                      (radius - inset) * 2.0f, (radius - inset) * 2.0f);
    }

    // Arco base oscuro
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour(juce::Colour(0xff2A313A));
    g.strokePath(bgArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Halo exterior + arco neon activo
    if (sliderPos > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, angle, true);

        g.setColour(accent.withAlpha(0.14f));
        g.strokePath(valArc, juce::PathStrokeType(arcThickness * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(valArc, juce::PathStrokeType(arcThickness * 1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.strokePath(valArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Linea indicadora blanca
    if (!isMini)
    {
        const float r1 = (radius - inset) * 0.56f;
        const float r2 = (radius - inset) * 0.84f;
        juce::Path pointer;
        pointer.startNewSubPath(cx + std::cos(angle - 1.5708f) * r1, cy + std::sin(angle - 1.5708f) * r1);
        pointer.lineTo(cx + std::cos(angle - 1.5708f) * r2, cy + std::sin(angle - 1.5708f) * r2);
        g.setColour(juce::Colours::white.withAlpha(0.92f));
        g.strokePath(pointer, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void AdvancedLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                       int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                       juce::ComboBox& /*box*/)
{
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    g.setColour(juce::Colour(0xff1A1F25));
    g.fillRoundedRectangle(r, 6.0f);

    // Flecha minimalista derecha
    juce::Path arrow;
    const float ax = static_cast<float>(width) - 14.0f;
    const float ay = static_cast<float>(height) * 0.5f - 2.0f;
    arrow.startNewSubPath(ax - 4.0f, ay);
    arrow.lineTo(ax, ay + 4.5f);
    arrow.lineTo(ax + 4.0f, ay);
    g.setColour(Palette::textMuted);
    g.strokePath(arrow, juce::PathStrokeType(1.4f));
}

void AdvancedLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool /*shouldDrawButtonAsDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const float corner = bounds.getHeight() * 0.5f;
    const bool isOn = button.getToggleState();

    auto fill = isOn ? juce::Colour(0xff173435) : backgroundColour;
    if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter(0.10f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, corner);

    g.setColour(isOn ? Palette::cyan.withAlpha(0.75f) : Palette::pillBorder);
    g.drawRoundedRectangle(bounds, corner, isOn ? 1.3f : 1.0f);

    // Punto luminoso izquierdo en botones toggle
    if (button.isToggleable() || button.getClickingTogglesState())
    {
        const float dotR = 3.2f;
        const float dx = bounds.getX() + 12.0f;
        const float dy = bounds.getCentreY();
        if (isOn)
        {
            g.setColour(Palette::cyan.withAlpha(0.35f));
            g.fillEllipse(dx - dotR * 2.0f, dy - dotR * 2.0f, dotR * 4.0f, dotR * 4.0f);
        }
        g.setColour(isOn ? Palette::cyan : juce::Colour(0xff525E6B));
        g.fillEllipse(dx - dotR, dy - dotR, dotR * 2.0f, dotR * 2.0f);
    }
}

void AdvancedLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                         bool /*shouldDrawButtonAsHighlighted*/, bool /*shouldDrawButtonAsDown*/)
{
    const bool isToggle = button.isToggleable() || button.getClickingTogglesState();
    auto area = button.getLocalBounds();
    if (isToggle)
        area.removeFromLeft(14);

    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.setColour(button.getToggleState() ? Palette::textPrimary : Palette::textMuted);
    g.drawText(button.getButtonText(), area, juce::Justification::centred, false);
}

// ============================================================================
// VisualCapsuleKeyboard (Teclado de 2 octavas en capsulas estilo Advanced)
// ============================================================================
VisualCapsuleKeyboard::VisualCapsuleKeyboard(LiveTuneProcessor& p) : processor(p)
{
    rebuildLayout();
}

void VisualCapsuleKeyboard::rebuildLayout()
{
    keys.clear();
    const float w = static_cast<float>(getWidth());
    if (w <= 10.0f) return;

    // 14 notas naturales desde E2 (40) hasta D4 (62) igual que la vista Live
    struct NatSpec { int midi; int pc; const char* lbl; bool hasSharpRight; const char* sharpLbl; };
    const NatSpec naturals[14] = {
        { 40,  4, "E",  false, ""   },
        { 41,  5, "F",  true,  "F#" },
        { 43,  7, "G",  true,  "G#" },
        { 45,  9, "A",  true,  "A#" },
        { 47, 11, "B",  false, ""   },
        { 48,  0, "C3", true,  "C#" },
        { 50,  2, "D",  true,  "D#" },
        { 52,  4, "E",  false, ""   },
        { 53,  5, "F",  true,  "F#" },
        { 55,  7, "G",  true,  "G#" },
        { 57,  9, "A",  true,  "A#" },
        { 59, 11, "B",  false, ""   },
        { 60,  0, "C4", true,  "C#" },
        { 62,  2, "D",  true,  "D#" }
    };

    const float padX = 8.0f;
    const float usableW = w - padX * 2.0f;
    const float step = usableW / 14.0f;
    const float natW = step - 6.0f;
    const float natH = 82.0f;
    const float natY = 50.0f;

    const float sharpW = natW * 0.86f;
    const float sharpH = 38.0f;
    const float sharpY = 4.0f;

    for (int i = 0; i < 14; ++i)
    {
        const float x = padX + static_cast<float>(i) * step + 3.0f;
        keys.push_back({ naturals[i].midi, naturals[i].pc, false, naturals[i].lbl,
                         juce::Rectangle<float>(x, natY, natW, natH) });

        if (naturals[i].hasSharpRight && i < 13)
        {
            const float sx = x + step * 0.5f + (natW - sharpW) * 0.5f;
            keys.push_back({ naturals[i].midi + 1, (naturals[i].pc + 1) % 12, true, naturals[i].sharpLbl,
                             juce::Rectangle<float>(sx, sharpY, sharpW, sharpH) });
        }
    }
}

void VisualCapsuleKeyboard::paint(juce::Graphics& g)
{
    const bool voiced = processor.uiVoiced.load();
    const int sungPc = ((processor.uiNoteMidi.load() % 12) + 12) % 12;
    const float w = static_cast<float>(getWidth());

    for (const auto& k : keys)
    {
        const bool inScale = processor.activeNotes[static_cast<size_t>(k.pitchClass)].load();
        const bool isSung = voiced && (k.pitchClass == sungPc);

        // Atenuacion elegante en los bordes izquierdo y derecho
        const float centerNorm = std::abs((k.bounds.getCentreX() / w) - 0.5f) * 2.0f; // 0 centro .. 1 borde
        const float edgeAlpha = juce::jlimit(0.28f, 1.0f, 1.25f - centerNorm * 0.85f);

        const float corner = k.bounds.getWidth() * 0.5f;

        if (isSung)
        {
            // Resplandor cian brillante en la nota cantada
            g.setColour(Palette::cyan.withAlpha(0.28f * edgeAlpha));
            g.fillRoundedRectangle(k.bounds.expanded(3.0f), corner + 3.0f);

            juce::ColourGradient sungGrad(Palette::cyan.withAlpha(0.95f * edgeAlpha),
                                          k.bounds.getCentreX(), k.bounds.getY(),
                                          juce::Colour(0xff1E9A8E).withAlpha(0.95f * edgeAlpha),
                                          k.bounds.getCentreX(), k.bounds.getBottom(), false);
            g.setGradientFill(sungGrad);
            g.fillRoundedRectangle(k.bounds, corner);

            g.setColour(juce::Colours::white.withAlpha(0.85f * edgeAlpha));
            g.drawRoundedRectangle(k.bounds, corner, 1.4f);
        }
        else if (inScale)
        {
            g.setColour(juce::Colour(0xff1B3033).withAlpha(edgeAlpha));
            g.fillRoundedRectangle(k.bounds, corner);

            g.setColour(Palette::cyan.withAlpha(0.55f * edgeAlpha));
            g.drawRoundedRectangle(k.bounds, corner, 1.2f);
        }
        else
        {
            g.setColour(juce::Colour(0xff181C21).withAlpha(edgeAlpha * 0.85f));
            g.fillRoundedRectangle(k.bounds, corner);

            g.setColour(juce::Colour(0xff2A313A).withAlpha(edgeAlpha * 0.85f));
            g.drawRoundedRectangle(k.bounds, corner, 1.0f);
        }

        g.setFont(juce::Font(juce::FontOptions(k.isSharp ? 11.0f : 12.0f,
                                               isSung ? juce::Font::bold : juce::Font::plain)));
        g.setColour((isSung ? juce::Colour(0xff0E1417)
                            : (inScale ? Palette::textPrimary : Palette::textMuted)).withAlpha(edgeAlpha));
        g.drawText(k.label, k.bounds.toNearestInt(), juce::Justification::centred, false);
    }
}

void VisualCapsuleKeyboard::mouseDown(const juce::MouseEvent& e)
{
    const auto pos = e.position;
    for (const auto& k : keys)
    {
        if (k.bounds.contains(pos))
        {
            const auto pc = static_cast<size_t>(k.pitchClass);
            const bool nextState = !processor.activeNotes[pc].load();
            processor.activeNotes[pc].store(nextState);
            repaint();
            return;
        }
    }
}

// ============================================================================
// ModePillSwitch (Modern <-> Classic)
// ============================================================================
void ModePillSwitch::paintButton(juce::Graphics& g, bool /*highlighted*/, bool /*down*/)
{
    const auto b = getLocalBounds().toFloat();
    const bool isClassic = getToggleState();

    // Etiqueta Modern izquierda
    g.setFont(juce::Font(juce::FontOptions(12.5f)));
    const float dotR = 3.0f;
    g.setColour(!isClassic ? Palette::cyan : juce::Colour(0xff46505C));
    g.fillEllipse(8.0f, b.getCentreY() - dotR, dotR * 2.0f, dotR * 2.0f);
    g.setColour(!isClassic ? Palette::textPrimary : Palette::textMuted);
    g.drawText("Modern", 18, 0, 62, getHeight(), juce::Justification::centredLeft);

    // Pista central del switch
    const auto track = juce::Rectangle<float>(b.getCentreX() - 26.0f, b.getCentreY() - 10.0f, 52.0f, 20.0f);
    g.setColour(juce::Colour(0xff111418));
    g.fillRoundedRectangle(track, 10.0f);
    g.setColour(Palette::pillBorder);
    g.drawRoundedRectangle(track, 10.0f, 1.0f);

    const float thumbX = isClassic ? (track.getRight() - 24.0f) : (track.getX() + 3.0f);
    const auto thumb = juce::Rectangle<float>(thumbX, track.getY() + 2.5f, 21.0f, 15.0f);
    g.setColour(juce::Colour(0xff464E58));
    g.fillRoundedRectangle(thumb, 7.5f);

    // Etiqueta Classic derecha
    g.setColour(isClassic ? Palette::textPrimary : Palette::textMuted);
    g.drawText("Classic", static_cast<int>(track.getRight()) + 12, 0, 56, getHeight(), juce::Justification::centredLeft);
    g.setColour(isClassic ? Palette::cyan : juce::Colour(0xff46505C));
    g.fillEllipse(b.getRight() - 14.0f, b.getCentreY() - dotR, dotR * 2.0f, dotR * 2.0f);
}

// ============================================================================
// PowerCircleButton (Bypass)
// ============================================================================
void PowerCircleButton::paintButton(juce::Graphics& g, bool highlighted, bool /*down*/)
{
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const bool isBypassed = getToggleState(); // true = bypass ON (plugin apagado)
    const bool active = !isBypassed;

    if (active)
    {
        g.setColour(Palette::cyan.withAlpha(0.20f));
        g.fillEllipse(b.expanded(2.0f));
        g.setColour(highlighted ? Palette::cyan.brighter(0.1f) : juce::Colour(0xff2E948C));
        g.fillEllipse(b);
    }
    else
    {
        g.setColour(highlighted ? juce::Colour(0xff2B323B) : juce::Colour(0xff222830));
        g.fillEllipse(b);
    }

    // Icono vectorial de encendido
    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float r = b.getWidth() * 0.25f;
    juce::Path arc;
    arc.addCentredArc(cx, cy + 1.0f, r, r, 0.0f, 0.55f, 5.73f, true);
    g.setColour(active ? juce::Colours::white : Palette::textMuted);
    g.strokePath(arc, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.drawLine(cx, cy - r - 1.5f, cx, cy + 1.0f, 1.9f);
}

// ============================================================================
// LinkIconButton (Transpose <-> Formant)
// ============================================================================
void LinkIconButton::paintButton(juce::Graphics& g, bool highlighted, bool /*down*/)
{
    const auto b = getLocalBounds().toFloat();
    const bool isLinked = getToggleState();
    const auto col = isLinked ? Palette::cyan : (highlighted ? Palette::textPrimary : Palette::textMuted);

    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    g.setColour(col);
    g.drawRoundedRectangle(cx - 11.0f, cy - 4.0f, 10.0f, 8.0f, 4.0f, 1.5f);
    g.drawRoundedRectangle(cx + 1.0f,  cy - 4.0f, 10.0f, 8.0f, 4.0f, 1.5f);
    g.drawLine(cx - 4.0f, cy, cx + 4.0f, cy, 1.5f);
}

// ============================================================================
// LiveTuneEditor
// ============================================================================
LiveTuneEditor::LiveTuneEditor(LiveTuneProcessor& p)
    : AudioProcessorEditor(&p), processor(p), visualKeyboard(p)
{
    setSize(1040, 620);
    setLookAndFeel(&advLAF);

    vocalRangeBox.addItemList({ "Soprano", "Alto/Tenor", "Low Male" }, 1);
    keyBox.addItemList({ "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 1);
    scaleBox.addItemList({ "Chromatic", "Major", "Minor", "Harmonic Minor", "Minor Pentatonic" }, 1);

    for (auto* box : { &vocalRangeBox, &keyBox, &scaleBox })
    {
        box->setColour(juce::ComboBox::textColourId, Palette::textPrimary);
        addAndMakeVisible(box);
    }

    auto onScaleChange = [this]()
    {
        processor.applyScalePreset(keyBox.getSelectedItemIndex(), scaleBox.getSelectedItemIndex());
        visualKeyboard.repaint();
    };
    keyBox.onChange = onScaleChange;
    scaleBox.onChange = onScaleChange;

    auto setupKnob = [&](juce::Slider& s, juce::Colour accent)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setColour(juce::Slider::rotarySliderFillColourId, accent);
        addAndMakeVisible(s);
    };

    setupKnob(retuneKnob,    Palette::cyan);
    setupKnob(humanizeKnob,  Palette::purple);
    setupKnob(flexKnob,      Palette::lime);
    setupKnob(transposeKnob, Palette::cyan);
    setupKnob(formantKnob,   Palette::cyan);
    setupKnob(vibBoostKnob,  Palette::cyan);

    transposeKnob.onValueChange = [this]()
    {
        if (linkFormantBtn.getToggleState() && !updatingLinked)
        {
            updatingLinked = true;
            formantKnob.setValue(transposeKnob.getValue(), juce::sendNotificationSync);
            updatingLinked = false;
        }
        repaint();
    };
    formantKnob.onValueChange = [this]()
    {
        if (linkFormantBtn.getToggleState() && !updatingLinked)
        {
            updatingLinked = true;
            transposeKnob.setValue(formantKnob.getValue(), juce::sendNotificationSync);
            updatingLinked = false;
        }
        repaint();
    };
    retuneKnob.onValueChange   = [this]() { repaint(); };
    humanizeKnob.onValueChange = [this]() { repaint(); };
    flexKnob.onValueChange     = [this]() { repaint(); };
    vibBoostKnob.onValueChange = [this]() { repaint(); };

    auto setupPill = [&](juce::TextButton& b, bool toggleable, bool initial)
    {
        b.setClickingTogglesState(toggleable);
        b.setToggleState(initial, juce::dontSendNotification);
        b.setColour(juce::TextButton::buttonColourId, Palette::pillDark);
        addAndMakeVisible(b);
    };

    setupPill(autoKeyBtn,     true,  false);
    setupPill(octaveSyncBtn,  true,  true);
    setupPill(resetNotesBtn,  false, false);
    setupPill(midiPerformBtn, true,  false);
    setupPill(preserveBtn,    true,  true);

    autoKeyBtn.onClick = [this]() { processor.setAutoKeyListening(autoKeyBtn.getToggleState()); };
    resetNotesBtn.onClick = [this]()
    {
        scaleBox.setSelectedItemIndex(0, juce::sendNotificationSync);
        visualKeyboard.repaint();
    };

    addAndMakeVisible(linkFormantBtn);
    addAndMakeVisible(classicSwitch);
    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(visualKeyboard);

    rangeAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "vocalRange", vocalRangeBox);
    keyAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "keyRoot", keyBox);
    scaleAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "scaleType", scaleBox);
    retuneAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "retune", retuneKnob);
    humanizeAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "humanize", humanizeKnob);
    flexAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "flextune", flexKnob);
    transAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "transpose", transposeKnob);
    formAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "formant", formantKnob);
    vibBoostAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "vibCutBoost", vibBoostKnob);
    linkAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "formantLink", linkFormantBtn);
    preserveAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "vibPreserve", preserveBtn);
    classicAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "classic", classicSwitch);
    bypassAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "bypass", bypassBtn);

    processor.applyScalePreset(keyBox.getSelectedItemIndex(), scaleBox.getSelectedItemIndex());
    vibratoHistory.assign(100, 0.0f);
    startTimerHz(30);
}

LiveTuneEditor::~LiveTuneEditor() { setLookAndFeel(nullptr); }

void LiveTuneEditor::timerCallback()
{
    if (processor.autoKeyDetectedFlag.exchange(false))
    {
        keyBox.setSelectedItemIndex(processor.autoKeyDetectedRoot.load(), juce::sendNotificationSync);
        scaleBox.setSelectedItemIndex(processor.autoKeyDetectedScale.load(), juce::sendNotificationSync);
        autoKeyBtn.setToggleState(false, juce::dontSendNotification);
    }

    vibratoHistory.pop_front();
    vibratoHistory.push_back(processor.uiVibrato.load());
    visualKeyboard.repaint();
    repaint();
}

void LiveTuneEditor::drawValueBadge(juce::Graphics& g, juce::Rectangle<float> area,
                                    const juce::String& text, juce::Colour dotColour) const
{
    g.setColour(juce::Colour(0xff12161B));
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(juce::Colour(0xff252C35));
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    const float dotR = 2.6f;
    g.setColour(dotColour);
    g.fillEllipse(area.getX() + 9.0f, area.getCentreY() - dotR, dotR * 2.0f, dotR * 2.0f);

    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.drawText(text, area.withTrimmedLeft(16.0f).toNearestInt(), juce::Justification::centred);
}

void LiveTuneEditor::paint(juce::Graphics& g)
{
    // Fondo general oscuro
    g.fillAll(Palette::bgOuter);

    // Panel principal izquierdo
    g.setColour(Palette::bgMain);
    g.fillRoundedRectangle(10.0f, 10.0f, 706.0f, 600.0f, 14.0f);

    // Panel derecho
    g.setColour(Palette::bgRightPanel);
    g.fillRoundedRectangle(724.0f, 10.0f, 306.0f, 600.0f, 14.0f);

    // Divisores sutiles
    g.setColour(Palette::divider);
    g.drawHorizontalLine(74, 24.0f, 702.0f);
    g.drawHorizontalLine(74, 738.0f, 1016.0f);
    g.drawHorizontalLine(496, 24.0f, 702.0f);
    g.drawVerticalLine(240, 22.0f, 62.0f);
    g.drawVerticalLine(400, 22.0f, 62.0f);
    g.drawVerticalLine(596, 22.0f, 62.0f);

    // Logo superior izquierdo
    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
    g.drawText("LiveTune", 26, 28, 96, 26, juce::Justification::left);
    g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::plain)));
    g.setColour(juce::Colour(0xffCBD5E0));
    g.drawText("Advanced", 118, 28, 104, 26, juce::Justification::left);

    // Etiquetas superiores
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.setColour(Palette::textMuted);
    g.drawText("Vocal Range",  254, 18, 120, 14, juce::Justification::left);
    g.drawText("Key & Scale",  414, 18, 150, 14, juce::Justification::left);
    g.drawText("Latency Mode", 610, 18, 90,  14, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.setColour(Palette::textPrimary);
    g.drawText("Live", 610, 38, 60, 20, juce::Justification::left);
    g.setColour(Palette::cyan);
    g.fillEllipse(654.0f, 45.0f, 6.0f, 6.0f);

    // Preset header panel derecho
    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.drawText("Default Preset", 744, 24, 150, 18, juce::Justification::left);
    g.setColour(Palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.drawText("Factory Live", 744, 43, 120, 16, juce::Justification::left);

    // Nota gigante central (letra + sostenido en superindice)
    const char* baseLetters[12] = { "C","C","D","D","E","F","F","G","G","A","A","B" };
    const bool  isSharps[12]    = { false,true,false,true,false,false,true,false,true,false,true,false };
    const int pc = ((processor.uiNoteMidi.load() % 12) + 12) % 12;
    const bool voiced = processor.uiVoiced.load();

    g.setColour(voiced ? Palette::textPrimary : juce::Colour(0xff525D69));
    g.setFont(juce::Font(juce::FontOptions(88.0f, juce::Font::bold)));
    g.drawText(baseLetters[pc], 308, 94, 96, 88, juce::Justification::centred);
    if (isSharps[pc])
    {
        g.setFont(juce::Font(juce::FontOptions(38.0f, juce::Font::plain)));
        g.drawText("#", 386, 98, 34, 42, juce::Justification::left);
    }

    // Detune 440.0 Hz
    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.setColour(Palette::textMuted);
    g.drawText("Detune 440.0 Hz", 118, 174, 120, 16, juce::Justification::left);

    // Medidor de Cents (-100 a +100) con corchetes dinamicos de Flex Tune
    const auto meter = juce::Rectangle<float>(118.0f, 198.0f, 488.0f, 18.0f);
    g.setColour(juce::Colour(0xff1D2228));
    g.fillRoundedRectangle(meter, 4.0f);

    const float cents = juce::jlimit(-100.0f, 100.0f, processor.uiCents.load());
    const float center = meter.getCentreX();
    const float barW = (cents / 100.0f) * (meter.getWidth() * 0.5f);
    const float bx = (barW >= 0.0f) ? center : (center + barW);
    const float bw = std::max(8.0f, std::abs(barW));

    juce::ColourGradient meterGrad(Palette::cyan.withAlpha(0.25f), bx, meter.getCentreY(),
                                   Palette::cyan, bx + bw, meter.getCentreY(), false);
    g.setGradientFill(meterGrad);
    g.fillRoundedRectangle(bx, meter.getY() + 2.0f, bw, meter.getHeight() - 4.0f, 3.0f);

    // Corchetes [ ] de rango Flex Tune
    const float flexNorm = static_cast<float>(flexKnob.getValue() / 100.0);
    const float bracketSpan = (0.18f + flexNorm * 0.30f) * meter.getWidth();
    const float leftBr  = center - bracketSpan;
    const float rightBr = center + bracketSpan;
    g.setColour(juce::Colour(0xffD4E157).withAlpha(0.85f));
    g.drawLine(leftBr,  meter.getY() - 2.0f, leftBr,  meter.getBottom() + 2.0f, 2.0f);
    g.drawLine(leftBr,  meter.getY() - 2.0f, leftBr + 5.0f, meter.getY() - 2.0f, 2.0f);
    g.drawLine(leftBr,  meter.getBottom() + 2.0f, leftBr + 5.0f, meter.getBottom() + 2.0f, 2.0f);

    g.drawLine(rightBr, meter.getY() - 2.0f, rightBr, meter.getBottom() + 2.0f, 2.0f);
    g.drawLine(rightBr, meter.getY() - 2.0f, rightBr - 5.0f, meter.getY() - 2.0f, 2.0f);
    g.drawLine(rightBr, meter.getBottom() + 2.0f, rightBr - 5.0f, meter.getBottom() + 2.0f, 2.0f);

    // Regla de ticks bajo el medidor
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    for (int i = 0; i <= 40; ++i)
    {
        const float tx = meter.getX() + (static_cast<float>(i) / 40.0f) * meter.getWidth();
        const bool major = (i % 10 == 0);
        g.setColour(major ? juce::Colour(0xff6B7785) : juce::Colour(0xff353E48));
        g.drawVerticalLine(static_cast<int>(tx), meter.getBottom() + 6.0f, meter.getBottom() + (major ? 14.0f : 10.0f));
    }
    const char* labels[5] = { "-100", "-50", "0", "+50", "+100" };
    g.setColour(Palette::textMuted);
    for (int i = 0; i < 5; ++i)
    {
        const float tx = meter.getX() + (static_cast<float>(i) / 4.0f) * meter.getWidth();
        g.drawText(labels[i], static_cast<int>(tx) - 20, static_cast<int>(meter.getBottom()) + 16, 40, 14, juce::Justification::centred);
    }

    // Vibrato Graph con brillo cian
    g.setColour(Palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.drawText("Vibrato Graph", 500, 94, 150, 16, juce::Justification::left);

    juce::Path vibPath;
    const float gx = 500.0f, gy = 140.0f, gw = 186.0f;
    for (size_t i = 0; i < vibratoHistory.size(); ++i)
    {
        const float px = gx + (static_cast<float>(i) / static_cast<float>(vibratoHistory.size() - 1)) * gw;
        const float py = gy - juce::jlimit(-24.0f, 24.0f, vibratoHistory[i] * 40.0f);
        if (i == 0) vibPath.startNewSubPath(px, py);
        else        vibPath.lineTo(px, py);
    }
    g.setColour(Palette::cyan.withAlpha(0.22f));
    g.strokePath(vibPath, juce::PathStrokeType(5.0f));
    g.setColour(Palette::cyan);
    g.strokePath(vibPath, juce::PathStrokeType(1.8f));

    // Encabezado Edit Notes
    g.setColour(Palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(13.0f)));
    g.drawText("Edit Notes", 28, 280, 82, 22, juce::Justification::left);

    // Barra inferior: Formant Designer y Vibrato
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.setColour(Palette::textMuted);
    g.drawText("Formant Designer", 120, 504, 140, 16, juce::Justification::centred);
    g.drawText("Vibrato",          486, 504, 120, 16, juce::Justification::centred);

    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.drawText("Transpose", 36, 540, 74, 16, juce::Justification::right);
    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.drawText(juce::String(static_cast<int>(transposeKnob.getValue())) + " st", 36, 558, 74, 18, juce::Justification::right);

    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.setColour(Palette::textMuted);
    g.drawText("Formant", 242, 540, 74, 16, juce::Justification::left);
    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.drawText(juce::String(static_cast<int>(formantKnob.getValue())) + " st", 242, 558, 74, 18, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.setColour(Palette::textMuted);
    g.drawText("Cut/Boost", 602, 540, 80, 16, juce::Justification::left);
    g.setColour(Palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    const int vb = static_cast<int>(vibBoostKnob.getValue());
    g.drawText((vb > 0 ? "+" : "") + juce::String(vb), 602, 558, 80, 18, juce::Justification::left);

    // Panel derecho: titulos y badges de valor
    g.setColour(Palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(13.5f)));
    g.drawText("Retune Speed", 744, 96, 120, 20, juce::Justification::left);
    drawValueBadge(g, { 948.0f, 92.0f, 64.0f, 26.0f },
                   juce::String(static_cast<int>(retuneKnob.getValue())), Palette::cyan);

    g.setColour(Palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(12.5f)));
    g.drawText("Humanize",  744, 336, 118, 18, juce::Justification::centred);
    g.drawText("Flex Tune", 892, 336, 118, 18, juce::Justification::centred);

    drawValueBadge(g, { 770.0f, 456.0f, 66.0f, 24.0f },
                   juce::String(static_cast<int>(humanizeKnob.getValue())), Palette::purple);
    drawValueBadge(g, { 918.0f, 456.0f, 66.0f, 24.0f },
                   juce::String(static_cast<int>(flexKnob.getValue())), Palette::lime);

    // Separador inferior panel derecho
    g.setColour(Palette::divider);
    g.drawHorizontalLine(546, 742.0f, 1012.0f);
}

void LiveTuneEditor::resized()
{
    // Barra superior
    vocalRangeBox.setBounds(252, 36, 134, 26);
    keyBox.setBounds(412, 36, 56, 26);
    scaleBox.setBounds(472, 36, 114, 26);

    // AutoKey Listen
    autoKeyBtn.setBounds(28, 94, 136, 26);

    // Fila Edit Notes
    octaveSyncBtn.setBounds(112, 278, 116, 26);
    resetNotesBtn.setBounds(510, 278, 60, 26);
    midiPerformBtn.setBounds(578, 278, 118, 26);

    // Teclado visual en capsulas (2 octavas)
    visualKeyboard.setBounds(24, 326, 678, 146);

    // Barra inferior
    transposeKnob.setBounds(114, 536, 46, 46);
    linkFormantBtn.setBounds(164, 546, 28, 26);
    formantKnob.setBounds(194, 536, 46, 46);

    preserveBtn.setBounds(430, 545, 108, 28);
    vibBoostKnob.setBounds(550, 536, 46, 46);

    // Panel derecho
    retuneKnob.setBounds(778, 126, 198, 198);
    humanizeKnob.setBounds(756, 356, 94, 94);
    flexKnob.setBounds(904, 356, 94, 94);

    classicSwitch.setBounds(758, 502, 238, 30);
    bypassBtn.setBounds(966, 560, 40, 40);
}
