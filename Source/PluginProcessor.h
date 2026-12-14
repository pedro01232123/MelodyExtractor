#pragma once

#include <JuceHeader.h>

class MelodyProcessor : public juce::AudioProcessor
{
public:
    MelodyProcessor();
    ~MelodyProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Melody Extractor"; }
    bool acceptsMidi() const override { return false; }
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

    // ---- Gravação ----
    void startRecording();
    void stopRecording();
    void clearRecording();
    bool isRecording() const { return recording.load(); }
    double getRecordedSeconds() const;
    float getLevel() const { return level.load(); }
    bool saveToWav (const juce::File& file);

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static constexpr double maxSeconds = 300.0; // gravação máxima: 5 minutos

    juce::AudioBuffer<float> recorded;
    std::atomic<bool> recording { false };
    std::atomic<int> writePos { 0 };
    std::atomic<float> level { 0.0f };
    std::atomic<float>* ganhoParam = nullptr;
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodyProcessor)
};
