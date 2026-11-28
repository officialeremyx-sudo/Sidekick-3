#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "SidekickDSP.h"

class SidekickAudioProcessor : public juce::AudioProcessor
{
public:
    SidekickAudioProcessor();
    ~SidekickAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Sidekick By Eremyx"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void resetCurveToPreset();

    juce::AudioProcessorValueTreeState apvts;
    sk::Curve curve;
    std::atomic<float> uiPhase { -1.0f }, uiGain { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    sk::Engine engine;
    double freeRunPpq = 0.0;
    std::atomic<int> lastPreset { -1 };

    std::atomic<float> *pMode, *pRate, *pPreset, *pMix, *pAtk, *pRel, *pDur, *pThresh, *pBass, *pZc, *pPol,
                       *pXover, *pLowMix, *pAlign, *pOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SidekickAudioProcessor)
};
