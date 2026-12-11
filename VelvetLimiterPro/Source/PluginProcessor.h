#pragma once
#include "Parameters.h"
#include "LimiterCore.h"
#include "LoudnessMeter.h"

class VelvetLimiterProAudioProcessor : public juce::AudioProcessor,
                                       private juce::AsyncUpdater
{
public:
    static constexpr int kScopeCols = 280;      // 280 columnas x 20 ms = 5.6 s de historial

    VelvetLimiterProAudioProcessor();
    ~VelvetLimiterProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void resetMeters();

    juce::AudioProcessorValueTreeState apvts;
    vlp::LoudnessMeter loudness;

    // Medidores: los "acumuladores" guardan el máximo desde la última lectura del editor (exchange)
    std::atomic<float> meterOutL { -100.0f }, meterOutR { -100.0f }, meterTp { -100.0f }, meterGr { 0.0f };
    std::atomic<float> tpHold { -100.0f };

    // Osciloscopio: historial circular (pico de entrada, pico de salida, reducción en dB positivos)
    std::atomic<float> scopeIn[kScopeCols], scopeOut[kScopeCols], scopeGr[kScopeCols];
    std::atomic<int>   scopeWrite { 0 };

private:
    void handleAsyncUpdate() override { setLatencySamples (pendingLatency.load()); }
    void setOversamplingMode (int mode, bool applyLatencyDirectly);
    void refreshLatency (bool direct);
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int n, int numCh);
    void pushScopeColumn (float inPk, float outPk, float grDb);

    static void atomicMax (std::atomic<float>& a, float v)
    {
        float cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    }

    std::atomic<float> *pGain, *pLook, *pAttack, *pRelease, *pCeil, *pLinkT, *pLinkR, *pOs, *pStyle, *pDelta;

    vlp::LimiterCore core;
    std::unique_ptr<juce::dsp::Oversampling<float>> os4, os8, osTp;
    juce::dsp::Oversampling<float>* activeOs = nullptr;
    int osLatency[3] { 0, 0, 0 };
    int activeMode = -1, osFactor = 1, lookBase = 0, latencySamples = 0;
    std::atomic<int> pendingLatency { 0 };

    double fs = 0.0;
    int maxBlock = 512;

    juce::SmoothedValue<float> gainSm, ceilSm, deltaSm;
    std::array<std::vector<float>, 2> dryRing;
    int64_t dryPos = 0;
    std::vector<float> normCeil, inAbs, gainOs;

    int colLen = 960, colCount = 0;
    float colIn = 0.0f, colOut = 0.0f, colGainMin = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetLimiterProAudioProcessor)
};
