#pragma once
#include "PluginProcessor.h"

namespace vlp::col
{
    inline const juce::Colour cream       { 0xfff4ecd8 };   // chasis
    inline const juce::Colour ink         { 0xff3a342b };   // textos y valores numéricos
    inline const juce::Colour amber       { 0xffeaa23a };
    inline const juce::Colour screen      { 0xff17140f };
    inline const juce::Colour screenLight { 0xffe8dcc0 };
    inline const juce::Colour muted       { 0xff8a7f6a };
}

// Geometría única del editor (820x440). Margen exterior de 20 px en todos los lados.
namespace vlp::layout
{
    constexpr int W = 820, H = 440, margin = 20;
    inline const juce::Rectangle<int> scope      { 20, 40, 578, 180 };
    inline const juce::Rectangle<int> meters     { 610, 40, 190, 180 };
    constexpr int knobsY = 246, knobsH = 128, knobCols = 7, knobColW = 111;      // 7 x 111 = 777 px desde x = 21
    constexpr int stripLineY = 382;
    inline const juce::Rectangle<int> styleBox   { 20, 394, 316, 38 };
    inline const juce::Rectangle<int> osBox      { 350, 394, 180, 38 };
    inline const juce::Rectangle<int> deltaBtn   { 548, 401, 156, 24 };
    inline const juce::Rectangle<int> resetBtn   { 716, 401, 84, 24 };
}

inline juce::Font vlpFont (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

//==============================================================================
class VelvetLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VelvetLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    // Valores numéricos bajo las perillas: SIEMPRE #3a342b sobre fondo transparente
    juce::Label* createSliderTextBox (juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

//==============================================================================
class ScopeView : public juce::Component
{
public:
    explicit ScopeView (VelvetLimiterProAudioProcessor& p) : proc (p) {}
    void setReadout (float grDb, float ceilingDb) { grNow = grDb; ceilDb = ceilingDb; }
    void paint (juce::Graphics&) override;
private:
    VelvetLimiterProAudioProcessor& proc;
    float grNow = 0.0f, ceilDb = -1.0f;
};

//==============================================================================
class MeterView : public juce::Component
{
public:
    struct Data { float outL = -100, outR = -100, outHold = -100, tp = -100, tpHold = -100, lufsS = -100, lufsI = -100; };

    void setData (const Data& d) { data = d; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
private:
    Data data;
};

//==============================================================================
class PillGroup : public juce::Component
{
public:
    PillGroup (juce::RangedAudioParameter& p, const juce::StringArray& names);
    void resized() override;
private:
    void setSelected (int idx);
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment attachment;
};

//==============================================================================
class VelvetLimiterProAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit VelvetLimiterProAudioProcessorEditor (VelvetLimiterProAudioProcessor&);
    ~VelvetLimiterProAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String title;
    };

    void timerCallback() override;
    void addKnob (Knob& k, const char* paramId, const juce::String& title);

    VelvetLimiterProAudioProcessor& proc;
    VelvetLookAndFeel laf;

    ScopeView scope;
    MeterView meters;
    Knob kGain, kLook, kAttack, kRelease, kCeil, kLinkT, kLinkR;
    Knob* knobs[7] { &kGain, &kLook, &kAttack, &kRelease, &kCeil, &kLinkT, &kLinkR };

    PillGroup stylePills, osPills;
    juce::TextButton deltaButton { "DELTA / AUDITION" }, resetButton { "RESET" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> deltaAttachment;

    MeterView::Data md;
    float grDisp = 0.0f, outHoldL = -100.0f, outHoldR = -100.0f;
    int holdFrames = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetLimiterProAudioProcessorEditor)
};
