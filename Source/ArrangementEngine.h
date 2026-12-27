#pragma once
#include <JuceHeader.h>
#include <vector>
#include <random>

struct SonoraSettings
{
    double bpm = 105.0;          // 75 - 135 BPM
    int rootNote = 60;           // C4
    int totalBars = 104;         // 76 (~3m), 104 (~4m), 128 (~5m), 156 (~6m)
    float energy = 0.85f;
    float guitarGroove = 0.80f;
    float guiroDensity = 0.78f;
    float bassPunch = 0.82f;
    // 0=Afro-Urban/Champeta Urbana, 1=Champeta Criolla, 2=Espeluque/Mambo,
    // 3=Romantica, 4=Reggaeton, 5=Afrobeat, 6=Popular, 7=Ranchera
    int genre = 0;
    uint32_t seed = 1001;
};

class ArrangementEngine
{
public:
    static juce::MidiFile generateFullTrack(const SonoraSettings& s)
    {
        juce::MidiFile midi;
        const int tpq = 480;
        midi.setTicksPerQuarterNote(tpq);
        const int ticksPerBar = tpq * 4;
        std::mt19937 rng(s.seed);

        juce::MidiMessageSequence metaTrack;
        metaTrack.addEvent(juce::MidiMessage::tempoMetaEvent(static_cast<int>(60000000.0 / s.bpm)), 0);
        metaTrack.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0);
        metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "SONORA X - Master Arrangement"), 0);
        midi.addTrack(metaTrack);

        juce::MidiMessageSequence guitarTrack, brassTrack, bassTrack, guiroTrack, percTrack, fxTrack;
        guitarTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "1 - Guitar / Melody"), 0);
        brassTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "2 - Brass / Sax / Synth"), 0);
        bassTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "3 - Sub Bass"), 0);
        guiroTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "4 - Guiro / Shaker"), 0);
        percTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "5 - Kick / Snare / Perc"), 0);
        fxTrack.addEvent(juce::MidiMessage::textMetaEvent(0x03, "6 - FX / Transitions"), 0);

        const int progressions[8][4] = {
            { 0, -2, -4, -2 },  // 0: Afro-Urban / Champeta Urbana
            { 0, 5, 7, 5 },     // 1: Champeta Criolla
            { 0, -4, -2, 0 },   // 2: Espeluque / Mambo
            { 0, -3, -5, -2 },  // 3: Romantica
            { 0, -4, -2, -5 },  // 4: Reggaeton
            { 0, 3, 5, 7 },     // 5: Afrobeat
            { 0, 5, 7, 0 },     // 6: Popular
            { 0, 7, 5, 0 }      // 7: Ranchera
        };
        const int* prog = progressions[s.genre % 8];
        std::uniform_int_distribution<int> varDist(0, 3);
        std::uniform_int_distribution<int> velJitter(-8, 10);

        const int bars = juce::jmax(32, s.totalBars);

        for (int bar = 0; bar < bars; ++bar)
        {
            const int barStart = bar * ticksPerBar;
            const int chordRoot = s.rootNote + prog[bar % 4];
            const float pos = (float)bar / (float)bars;

            const bool isIntro     = (pos < 0.08f);
            const bool isPreChorus = (pos >= 0.23f && pos < 0.31f);
            const bool isChorus    = (pos >= 0.31f && pos < 0.46f) || (pos >= 0.77f && pos < 0.92f);
            const bool isDrop      = (pos >= 0.46f && pos < 0.62f);
            const bool isOutro     = (pos >= 0.92f);

            // Section markers
            if (bar == 0) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "INTRO"), barStart);
            if (bar == (int)(bars * 0.08f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "VERSO"), barStart);
            if (bar == (int)(bars * 0.23f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "PRE-CORO"), barStart);
            if (bar == (int)(bars * 0.31f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "CORO"), barStart);
            if (bar == (int)(bars * 0.46f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "DROP / ESPELUQUE"), barStart);
            if (bar == (int)(bars * 0.62f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "PUENTE"), barStart);
            if (bar == (int)(bars * 0.77f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "CORO FINAL"), barStart);
            if (bar == (int)(bars * 0.92f)) metaTrack.addEvent(juce::MidiMessage::textMetaEvent(0x06, "OUTRO"), barStart);

            // 1. Güiro / Shaker
            if (!isOutro)
            {
                for (int step = 0; step < 16; ++step)
                {
                    if (step % 2 == 0 || s.guiroDensity > 0.42f || isChorus || isDrop)
                    {
                        int vel = (step % 4 == 0 ? 114 : (step % 2 == 0 ? 82 : 58)) + velJitter(rng);
                        if (isIntro) vel = (int)(vel * 0.6f);
                        int t = barStart + step * 120;
                        guiroTrack.addEvent(juce::MidiMessage::noteOn(10, 70, (juce::uint8)juce::jlimit(24, 127, vel)), t);
                        guiroTrack.addEvent(juce::MidiMessage::noteOff(10, 70), t + 82);
                    }
                }
            }

            // 2. Bass (genre-specific syncopation)
            if (!isIntro && !isOutro)
            {
                std::vector<int> bassSteps;
                if (s.genre == 4)      bassSteps = { 0, 6, 12 };
                else if (s.genre == 5) bassSteps = { 0, 3, 6, 10, 14 };
                else if (s.genre >= 6) bassSteps = { 0, 8 };
                else                   bassSteps = { 0, 6, 8, 14 }; // Afro-Urban / Champeta

                for (size_t i = 0; i < bassSteps.size(); ++i)
                {
                    int t = barStart + bassSteps[i] * 120;
                    int vel = (int)(88 + s.bassPunch * 36) + velJitter(rng);
                    int note = chordRoot - 24 + ((i == bassSteps.size() - 1 && isDrop) ? 7 : 0);
                    bassTrack.addEvent(juce::MidiMessage::noteOn(2, note, (juce::uint8)juce::jlimit(35, 127, vel)), t);
                    bassTrack.addEvent(juce::MidiMessage::noteOff(2, note), t + 210);
                }
            }

            // 3. Guitar / Lead Melody (Soukous octaves & infinite seed variations)
            if (!isOutro || bar < bars - 2)
            {
                const int density = isDrop ? 16 : 8;
                const int stepTicks = ticksPerBar / density;
                const int riff[4] = { 0, 3, 7, 12 };
                for (int i = 0; i < density; ++i)
                {
                    if (i % 2 == 0 || s.guitarGroove > 0.45f || isDrop)
                    {
                        int offset = riff[(i + bar + varDist(rng)) % 4];
                        if (isDrop && varDist(rng) == 3) offset += 12;
                        int t = barStart + i * stepTicks;
                        int vel = (isChorus || isDrop ? 106 : 84) + velJitter(rng);
                        guitarTrack.addEvent(juce::MidiMessage::noteOn(1, chordRoot + offset, (juce::uint8)juce::jlimit(30, 127, vel)), t);
                        guitarTrack.addEvent(juce::MidiMessage::noteOff(1, chordRoot + offset), t + stepTicks - 28);
                    }
                }
            }

            // 4. Kick / Snare / Cowbell
            if (!isIntro && !isOutro)
            {
                if (s.genre == 4) // Reggaeton dembow
                {
                    for (int k : { 0, 4, 8, 12 }) { int t = barStart + k * 120; percTrack.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)118), t); percTrack.addEvent(juce::MidiMessage::noteOff(10, 36), t + 100); }
                    for (int sn : { 3, 6, 11, 14 }) { int t = barStart + sn * 120; percTrack.addEvent(juce::MidiMessage::noteOn(10, 38, (juce::uint8)104), t); percTrack.addEvent(juce::MidiMessage::noteOff(10, 38), t + 100); }
                }
                else
                {
                    for (int beat = 0; beat < 4; ++beat)
                    {
                        int t = barStart + beat * tpq;
                        percTrack.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)juce::jlimit(70, 127, (int)(108 + s.energy * 16))), t);
                        percTrack.addEvent(juce::MidiMessage::noteOff(10, 36), t + 100);
                        if (beat == 1 || beat == 3)
                        {
                            percTrack.addEvent(juce::MidiMessage::noteOn(10, 38, (juce::uint8)104), t);
                            percTrack.addEvent(juce::MidiMessage::noteOff(10, 38), t + 100);
                        }
                        if (isPreChorus || isChorus || isDrop)
                        {
                            percTrack.addEvent(juce::MidiMessage::noteOn(10, 56, (juce::uint8)90), t + 240);
                            percTrack.addEvent(juce::MidiMessage::noteOff(10, 56), t + 320);
                        }
                    }
                }
            }

            // 5. Brass / Sax / Synth Chords
            if (isIntro || isChorus || isDrop)
            {
                for (int ct : { 0, 3, 7 })
                {
                    brassTrack.addEvent(juce::MidiMessage::noteOn(3, chordRoot + ct, (juce::uint8)(isIntro ? 74 : 92)), barStart);
                    brassTrack.addEvent(juce::MidiMessage::noteOff(3, chordRoot + ct), barStart + ticksPerBar - 40);
                }
            }

            // 6. FX Transitions
            if (bar == (int)(bars * 0.08f) - 1 || bar == (int)(bars * 0.31f) - 1 || bar == (int)(bars * 0.46f) - 1 || bar == (int)(bars * 0.77f) - 1)
            {
                fxTrack.addEvent(juce::MidiMessage::noteOn(4, 60, (juce::uint8)112), barStart);
                fxTrack.addEvent(juce::MidiMessage::noteOff(4, 60), barStart + ticksPerBar - 20);
            }
        }

        guitarTrack.updateMatchedPairs();
        brassTrack.updateMatchedPairs();
        bassTrack.updateMatchedPairs();
        guiroTrack.updateMatchedPairs();
        percTrack.updateMatchedPairs();
        fxTrack.updateMatchedPairs();

        midi.addTrack(guitarTrack);
        midi.addTrack(brassTrack);
        midi.addTrack(bassTrack);
        midi.addTrack(guiroTrack);
        midi.addTrack(percTrack);
        midi.addTrack(fxTrack);
        return midi;
    }
};
