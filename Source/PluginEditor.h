#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

//==============================================================================
class OudLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OudLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    static const juce::Colour wood, woodDark, panel, brass, cream, muted, quarter, sharp;
};

//==============================================================================
// Keyboard that marks every key whose pitch is shifted by the current maqam / fine tuning
class MaqamKeyboard : public juce::MidiKeyboardComponent
{
public:
    MaqamKeyboard (juce::MidiKeyboardState& s, RishaOudProcessor& p);
    void refresh();

protected:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour noteFillColour) override;

private:
    void drawScaleMark (juce::Graphics&, int note, juce::Rectangle<float> area, bool black);
    void drawBadge (juce::Graphics&, int note, juce::Rectangle<float> area, bool black);
    RishaOudProcessor& proc;
    risha::Params params;
};

//==============================================================================
class RishaOudEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RishaOudEditor (RishaOudProcessor&);
    ~RishaOudEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    Knob& addKnob (const char* paramId, const juce::String& text, const juce::String& tooltip);
    void layoutKnobs (std::initializer_list<Knob*> knobs, juce::Rectangle<int> area);
    void drawPanel (juce::Graphics&, juce::Rectangle<int> area, const juce::String& title);
    void drawRosette (juce::Graphics&, juce::Point<float> c, float r);
    void updateInfo();

    RishaOudProcessor& proc;
    OudLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    juce::ComboBox maqamBox, tonicBox, scaleBox;
    juce::ToggleButton snapButton { "Snap to scale" };
    juce::Label maqamLabel, tonicLabel, scaleLabel, infoLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> maqamAtt, tonicAtt, scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> snapAtt;

    std::vector<std::unique_ptr<Knob>> knobs;
    Knob *kBright {}, *kPluck {}, *kBody {}, *kWidth {}, *kSustain {}, *kRelease {}, *kDetune {}, *kStrum {},
         *kTrem {}, *kGlide {}, *kVib {}, *kBend {}, *kVel {}, *kGain {};

    juce::Slider fine[12];
    juce::Label fineLabel[12];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> fineAtt[12];

    MaqamKeyboard keyboard;

    juce::Rectangle<int> toneArea, stringArea, playArea, fineArea, headerArea;
    juce::String lastTuningSig;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RishaOudEditor)
};
