#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

namespace vlp
{
namespace ids
{
    inline constexpr const char* gain         = "gain";
    inline constexpr const char* lookahead    = "lookahead";
    inline constexpr const char* attack       = "attack";
    inline constexpr const char* release      = "release";
    inline constexpr const char* ceiling      = "ceiling";
    inline constexpr const char* linkTrans    = "linkTransients";
    inline constexpr const char* linkRelease  = "linkRelease";
    inline constexpr const char* oversampling = "oversampling";
    inline constexpr const char* style        = "style";
    inline constexpr const char* delta        = "delta";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using FA = AudioParameterFloatAttributes;

    auto num = [] (const String& s) { return s.retainCharacters ("0123456789.-+").getFloatValue(); };

    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::gain, 1 }, "Gain",
        NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String ("+") + String (v, 1) + " dB"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::lookahead, 1 }, "Lookahead",
        NormalisableRange<float> (0.0f, 5.0f, 0.01f), 2.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " ms"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::attack, 1 }, "Attack",
        NormalisableRange<float> (0.01f, 20.0f, 0.01f, 0.4f), 1.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " ms"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::release, 1 }, "Release",
        NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.4f), 150.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::ceiling, 1 }, "Ceiling",
        NormalisableRange<float> (-3.0f, 0.0f, 0.1f), -1.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dBTP"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::linkTrans, 1 }, "Link Transients",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::linkRelease, 1 }, "Link Release",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        FA().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })
            .withValueFromStringFunction (num)));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::oversampling, 1 }, "Oversampling",
        StringArray { "1x", "4x", "8x" }, 1));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::style, 1 }, "Style",
        StringArray { "Transparent", "Punchy", "Warm", "Aggressive" }, 0));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::delta, 1 }, "Delta / Audition", false));

    return layout;
}
} // namespace vlp
