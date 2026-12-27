#pragma once
#include <JuceHeader.h>

struct FxParams
{
    float reverbMix = 0.20f;
    float drive = 0.15f;
    float chorusMix = 0.15f;
    float compThreshold = -12.0f;
    float eqGainDb = 0.0f;
};

class FxRack
{
public:
    FxRack()
    {
        saturation.functionToUse = [](float x) { return std::tanh(x); };
    }

    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        reverb.prepare(spec);
        chorus.prepare(spec);
        compressor.prepare(spec);
        eqFilter.prepare(spec);
        saturation.prepare(spec);
        updateParams(params);
    }

    void updateParams(const FxParams& p)
    {
        params = p;
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.55f;
        rp.damping = 0.45f;
        rp.wetLevel = p.reverbMix;
        rp.dryLevel = 1.0f - (p.reverbMix * 0.5f);
        reverb.setParameters(rp);

        chorus.setMix(p.chorusMix);
        chorus.setRate(1.2f);
        chorus.setDepth(0.25f);

        compressor.setThreshold(p.compThreshold);
        compressor.setRatio(3.0f);
        compressor.setAttack(15.0f);
        compressor.setRelease(120.0f);

        if (sampleRate > 0.0)
        {
            float gainLin = juce::Decibels::decibelsToGain(p.eqGainDb);
            *eqFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, 3500.0f, 0.707f, gainLin);
        }
    }

    void process(juce::AudioBuffer<float>& buffer)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);

        // Apply gentle drive before saturation
        if (params.drive > 0.01f)
        {
            block.multiplyBy(1.0f + params.drive * 2.5f);
            saturation.process(ctx);
        }
        eqFilter.process(ctx);
        compressor.process(ctx);
        chorus.process(ctx);
        reverb.process(ctx);
    }

private:
    FxParams params;
    double sampleRate = 44100.0;
    juce::dsp::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> eqFilter;
    juce::dsp::WaveShaper<float> saturation;
};
