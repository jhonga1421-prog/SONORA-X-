#include "PluginProcessor.h"
#include "PluginEditor.h"

SonoraXAudioProcessor::SonoraXAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    regenerateTrack();
}

SonoraXAudioProcessor::~SonoraXAudioProcessor() {}

void SonoraXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sampleEngine.prepare(sampleRate);
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
    spec.numChannels = (juce::uint32)getTotalNumOutputChannels();
    fxRack.prepare(spec);
}

void SonoraXAudioProcessor::releaseResources() {}

bool SonoraXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SonoraXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    buffer.clear();
    sampleEngine.processBlock(buffer, midiMessages);
    fxRack.process(buffer);
}

void SonoraXAudioProcessor::regenerateTrack()
{
    settings.seed += 1;
    currentMidi = ArrangementEngine::generateFullTrack(settings);
}

bool SonoraXAudioProcessor::exportMidiToFile(const juce::File& file)
{
    juce::FileOutputStream stream(file);
    if (!stream.openedOk()) return false;
    stream.setPosition(0);
    stream.truncate();
    return currentMidi.writeTo(stream);
}

void SonoraXAudioProcessor::loadSamplePack(const juce::File& folder)
{
    sampleEngine.loadPackFromFolder(folder);
}

void SonoraXAudioProcessor::updateFx(const FxParams& p)
{
    fxParams = p;
    fxRack.updateParams(p);
}

bool SonoraXAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SonoraXAudioProcessor::createEditor()
{
    return new SonoraXAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SonoraXAudioProcessor();
}
