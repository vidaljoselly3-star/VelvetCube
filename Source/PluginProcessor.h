#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>
#include "VelvetCubePresets.h"

class VelvetCubeAudioProcessor : public juce::AudioProcessor
{
public:
    VelvetCubeAudioProcessor();
    ~VelvetCubeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VelvetCube"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyPreset (int index);
    int getCurrentPreset() const { return currentPreset.load(); }

    juce::AudioProcessorValueTreeState apvts;

    // Para la GUI
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f };
    std::atomic<float> currentDelayMs { 110.0f };

private:
    float readHermite (const std::vector<float>& buf, float delaySamples) const noexcept;

    double sr = 44100.0;
    std::array<std::vector<float>, 2> delayBuf;
    int wpos = 0, mask = 0, maxDelaySamples = 0;
    bool firstBlock = true;

    double smDelay = 4800.0;
    double wowPhase = 0.0, flutPhase = 0.0;
    float noiseSm = 0.0f, noiseTarget = 0.0f;
    int noiseCount = 0;
    juce::Random rng;

    // Estados de los filtros del bucle de feedback (por canal)
    std::array<float, 2> hpState {}, lp1 {}, lp2 {}, tapeLp {}, dcX {}, dcY {}, lofiHeld {};
    int lofiCount = 0;

    juce::SmoothedValue<float> fbSm, mixSm, bypSm;
    std::atomic<int> currentPreset { 0 };

    std::atomic<float> *pTime = nullptr, *pNote = nullptr, *pFb = nullptr, *pMix = nullptr,
                       *pAge = nullptr, *pWow = nullptr, *pLow = nullptr, *pHigh = nullptr,
                       *pSync = nullptr, *pPing = nullptr, *pLofi = nullptr, *pBypass = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetCubeAudioProcessor)
};
