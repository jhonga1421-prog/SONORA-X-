#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "BinaryData.h"

class SonoraXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    public juce::DragAndDropContainer
{
public:
    explicit SonoraXAudioProcessorEditor(SonoraXAudioProcessor&);
    ~SonoraXAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    SonoraXAudioProcessor& audioProcessor;
    juce::Image bgImage;

    juce::ComboBox genreBox, keyBox, durationBox;
    juce::Slider bpmSlider, energySlider, guitarSlider, guiroSlider, bassSlider;
    juce::Slider reverbSlider, driveSlider, chorusSlider, compSlider, eqSlider;
    juce::Label statusLabel, libraryLabel;
    juce::TextButton loadLibButton  { "LOAD WAV FOLDER" };
    juce::TextButton generateButton { "GENERATE TRACK" };
    juce::TextButton dragMidiButton { "DRAG MIDI TO DAW" };

    void performMidiDrag();
    void pushFx();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonoraXAudioProcessorEditor)
};
