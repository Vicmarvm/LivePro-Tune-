#pragma once
#include "PluginProcessor.h"
#include <deque>
#include <vector>

class AdvancedLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AdvancedLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                          float sliderPos, float startAngle, float endAngle, juce::Slider& s) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Teclado visual de 2 octavas en capsulas estilo AutoTune Advanced Live
class VisualCapsuleKeyboard : public juce::Component
{
public:
    explicit VisualCapsuleKeyboard(LiveTuneProcessor& p);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    struct KeyDef
    {
        int midiNote;
        int pitchClass;
        bool isSharp;
        juce::String label;
        juce::Rectangle<float> bounds;
    };

    void rebuildLayout();
    void resized() override { rebuildLayout(); }

    LiveTuneProcessor& processor;
    std::vector<KeyDef> keys;
};

// Switch deslizante Modern / Classic
class ModePillSwitch : public juce::Button
{
public:
    ModePillSwitch() : juce::Button("ModeSwitch") { setClickingTogglesState(true); }
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Boton circular de encendido/Bypass con icono vectorial
class PowerCircleButton : public juce::Button
{
public:
    PowerCircleButton() : juce::Button("Power") { setClickingTogglesState(true); }
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Boton de enlace Transpose <-> Formant
class LinkIconButton : public juce::Button
{
public:
    LinkIconButton() : juce::Button("Link") { setClickingTogglesState(true); }
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class LiveTuneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LiveTuneEditor(LiveTuneProcessor&);
    ~LiveTuneEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawValueBadge(juce::Graphics& g, juce::Rectangle<float> area,
                        const juce::String& text, juce::Colour dotColour) const;

    LiveTuneProcessor& processor;
    AdvancedLookAndFeel advLAF;

    juce::ComboBox vocalRangeBox, keyBox, scaleBox;
    juce::Slider retuneKnob, humanizeKnob, flexKnob, transposeKnob, formantKnob, vibBoostKnob;

    juce::TextButton autoKeyBtn { "AutoKey Listen" };
    juce::TextButton octaveSyncBtn { "Octave Sync" };
    juce::TextButton resetNotesBtn { "Reset" };
    juce::TextButton midiPerformBtn { "MIDI Perform" };
    juce::TextButton preserveBtn { "Preserve" };

    LinkIconButton linkFormantBtn;
    ModePillSwitch classicSwitch;
    PowerCircleButton bypassBtn;
    VisualCapsuleKeyboard visualKeyboard;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rangeAtt, keyAtt, scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> retuneAtt, humanizeAtt, flexAtt, transAtt, formAtt, vibBoostAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAtt, preserveAtt, classicAtt, bypassAtt;

    std::deque<float> vibratoHistory;
    bool updatingLinked = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiveTuneEditor)
};
