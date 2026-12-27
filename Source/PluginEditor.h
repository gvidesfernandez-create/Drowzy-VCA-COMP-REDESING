#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <utility>
#include <vector>
#include "PluginProcessor.h"

class DrowzyLook : public juce::LookAndFeel_V4 {
public:
    DrowzyLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

// Medidor analógico individual: una instancia para la entrada y otra para la salida.
class VuMeter : public juce::Component {
public:
    explicit VuMeter(juce::String title) : caption(std::move(title)) {}
    void paint(juce::Graphics&) override;
    void setLevel(float linear);
private:
    float position(float db) const;
    juce::String caption;
    float shownDb = -60.0f;
};

class DrowzyEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit DrowzyEditor(DrowzyProcessor&);
    ~DrowzyEditor() override;
    void resized() override {}

private:
    struct Content : public juce::Component {
        explicit Content(DrowzyEditor& e) : owner(e) {}
        void paint(juce::Graphics& g) override { owner.paintPanel(g); }
        void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) owner.showScaleMenu(); }
        DrowzyEditor& owner;
    };
    struct Label { juce::String text; juce::Rectangle<int> area; float size; };

    void timerCallback() override;
    void paintPanel(juce::Graphics&);
    void showScaleMenu();
    void setScale(int percent);
    void stepOversampling(int direction);
    void addKnob(int pid, juce::Rectangle<int> area, const juce::String& name, const juce::String& ticks = {});
    void addSwitch(int pid, juce::Rectangle<int> area, const juce::String& name, const juce::String& top,
                   const juce::String& bottom, bool topMeansOn);
    void savePreset();
    void loadPreset();

    DrowzyProcessor& proc;
    DrowzyLook look;
    Content content { *this };
    VuMeter inputMeter { "INPUT" }, outputMeter { "OUTPUT" };
    juce::Slider osKnob;
    juce::TextButton osDownButton { "<" }, osUpButton { ">" };
    juce::ComboBox presetBox, scaleBox;
    juce::TextButton saveButton { "S" }, loadButton { "L" };
    std::array<juce::Slider*, dz::NumParams> knobs {};
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::ToggleButton>> switches;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderLinks;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonLinks;
    std::vector<Label> labels;
    std::unique_ptr<juce::FileChooser> chooser;
    bool autoReleaseShown = false;
    float protectHold = 0.0f;
    float grDisplayDb = 0.0f;
    bool grSplit = false;
};
