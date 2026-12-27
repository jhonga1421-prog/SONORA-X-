#pragma once
#include <JuceHeader.h>

class SampleEngine
{
public:
    SampleEngine()
    {
        formatManager.registerBasicFormats();
        for (int i = 0; i < 16; ++i)
            synth.addVoice(new juce::SamplerVoice());
    }

    void prepare(double sampleRate) { synth.setCurrentPlaybackSampleRate(sampleRate); }

    bool loadSample(const juce::File& file, int midiRootNote, int lowNote = -1, int highNote = -1)
    {
        if (!file.existsAsFile()) return false;
        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (!reader) return false;

        juce::BigInteger range;
        if (lowNote >= 0 && highNote >= lowNote) range.setRange(lowNote, (highNote - lowNote) + 1, true);
        else range.setBit(midiRootNote);

        synth.addSound(new juce::SamplerSound(file.getFileNameWithoutExtension(), *reader, range, midiRootNote, 0.004, 0.08, 10.0));
        return true;
    }

    void loadPackFromFolder(const juce::File& folder)
    {
        if (!folder.isDirectory()) return;
        synth.clearSounds();
        loadSample(folder.getChildFile("kick.wav"),    36);
        loadSample(folder.getChildFile("snare.wav"),   38);
        loadSample(folder.getChildFile("cowbell.wav"), 56);
        loadSample(folder.getChildFile("guiro.wav"),   70);
        loadSample(folder.getChildFile("guitar.wav"),  60, 48, 84);
        loadSample(folder.getChildFile("brass.wav"),   60, 48, 84);
        loadSample(folder.getChildFile("bass.wav"),    36, 24, 52);
        loadSample(folder.getChildFile("synth.wav"),   60, 48, 84);
        loadSample(folder.getChildFile("fx.wav"),      60, 58, 62);
    }

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
    {
        synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    }

    int getNumLoadedSounds() const { return synth.getNumSounds(); }

private:
    juce::AudioFormatManager formatManager;
    juce::Synthesiser synth;
};
