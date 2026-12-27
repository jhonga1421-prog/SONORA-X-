#pragma once
#include <JuceHeader.h>
#include "ArrangementEngine.h"
#include "SampleEngine.h"
#include "FxRack.h"

class SonoraXAudioProcessor : public juce::AudioProcessor
{
public:
    SonoraXAudioProcessor();
    ~SonoraXAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override { return "SONORA X"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    void regenerateTrack();
    bool exportMidiToFile(const juce::File& file);
    void loadSamplePack(const juce::File& folder);
    void updateFx(const FxParams& p);

    SonoraSettings settings;
    FxParams fxParams;
    juce::MidiFile currentMidi;
    SampleEngine sampleEngine;
    FxRack fxRack;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonoraXAudioProcessor)
};
