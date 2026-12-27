#include "PluginEditor.h"

SonoraXAudioProcessorEditor::SonoraXAudioProcessorEditor(SonoraXAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(1024, 576);
    bgImage = juce::ImageCache::getFromMemory(BinaryData::SONORA_X_UI_jpg, BinaryData::SONORA_X_UI_jpgSize);

    genreBox.addItem("Afro-Urban / Champeta", 1);
    genreBox.addItem("Champeta Criolla", 2);
    genreBox.addItem("Espeluque / Mambo", 3);
    genreBox.addItem("Romantica", 4);
    genreBox.addItem("Reggaeton", 5);
    genreBox.addItem("Afrobeat", 6);
    genreBox.addItem("Popular", 7);
    genreBox.addItem("Ranchera", 8);
    genreBox.setSelectedId(1);
    genreBox.onChange = [this] { audioProcessor.settings.genre = genreBox.getSelectedId() - 1; audioProcessor.regenerateTrack(); };
    addAndMakeVisible(genreBox);

    keyBox.addItem("A minor", 57); keyBox.addItem("B minor", 59); keyBox.addItem("C minor", 60);
    keyBox.addItem("D minor", 62); keyBox.addItem("E minor", 64); keyBox.addItem("F minor", 65); keyBox.addItem("G minor", 67);
    keyBox.setSelectedId(60);
    keyBox.onChange = [this] { audioProcessor.settings.rootNote = keyBox.getSelectedId(); audioProcessor.regenerateTrack(); };
    addAndMakeVisible(keyBox);

    durationBox.addItem("3:00 min", 76);
    durationBox.addItem("4:00 min", 104);
    durationBox.addItem("5:00 min", 128);
    durationBox.addItem("6:00 min", 156);
    durationBox.setSelectedId(104);
    durationBox.onChange = [this] { audioProcessor.settings.totalBars = durationBox.getSelectedId(); audioProcessor.regenerateTrack(); };
    addAndMakeVisible(durationBox);

    auto setupKnob = [&](juce::Slider& s, double min, double max, double val, juce::Colour col, std::function<void()> fn)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
        s.setColour(juce::Slider::rotarySliderFillColourId, col);
        s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        s.setRange(min, max, 1.0);
        s.setValue(val);
        s.onValueChange = fn;
        addAndMakeVisible(s);
    };

    juce::Colour cyan(0xff00e5ff), gold(0xffffd166);
    setupKnob(bpmSlider, 75, 135, audioProcessor.settings.bpm, cyan, [this] { audioProcessor.settings.bpm = bpmSlider.getValue(); });
    setupKnob(energySlider, 10, 100, audioProcessor.settings.energy * 100.0, cyan, [this] { audioProcessor.settings.energy = (float)(energySlider.getValue() / 100.0); });
    setupKnob(guitarSlider, 10, 100, audioProcessor.settings.guitarGroove * 100.0, gold, [this] { audioProcessor.settings.guitarGroove = (float)(guitarSlider.getValue() / 100.0); });
    setupKnob(guiroSlider, 10, 100, audioProcessor.settings.guiroDensity * 100.0, gold, [this] { audioProcessor.settings.guiroDensity = (float)(guiroSlider.getValue() / 100.0); });
    setupKnob(bassSlider, 10, 100, audioProcessor.settings.bassPunch * 100.0, cyan, [this] { audioProcessor.settings.bassPunch = (float)(bassSlider.getValue() / 100.0); });

    setupKnob(reverbSlider, 0, 100, 20, cyan, [this] { pushFx(); });
    setupKnob(driveSlider, 0, 100, 15, gold, [this] { pushFx(); });
    setupKnob(chorusSlider, 0, 100, 15, cyan, [this] { pushFx(); });
    setupKnob(compSlider, -30, 0, -12, cyan, [this] { pushFx(); });
    setupKnob(eqSlider, -12, 12, 0, gold, [this] { pushFx(); });

    loadLibButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xcc182534));
    loadLibButton.onClick = [this] {
        auto chooser = std::make_shared<juce::FileChooser>(
            "Select WAV Library Folder",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [this, chooser](const juce::FileChooser& fc) {
                auto dir = fc.getResult();
                if (dir.isDirectory()) {
                    audioProcessor.loadSamplePack(dir);
                    libraryLabel.setText(dir.getFileName() + " (" +
                        juce::String(audioProcessor.sampleEngine.getNumLoadedSounds()) + " WAV)",
                        juce::dontSendNotification);
                }
            });
    };
    addAndMakeVisible(loadLibButton);

    libraryLabel.setText("No library loaded", juce::dontSendNotification);
    libraryLabel.setColour(juce::Label::textColourId, juce::Colour(0xff06d6a0));
    addAndMakeVisible(libraryLabel);

    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xd0d4a017));
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    generateButton.onClick = [this] {
        audioProcessor.regenerateTrack();
        statusLabel.setText("Generated: " + genreBox.getText() + " | " + durationBox.getText(), juce::dontSendNotification);
    };
    addAndMakeVisible(generateButton);

    dragMidiButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xd000b4d8));
    dragMidiButton.onClick = [this] { performMidiDrag(); };
    addAndMakeVisible(dragMidiButton);

    statusLabel.setText("SONORA X ready", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffffd166));
    addAndMakeVisible(statusLabel);
}

void SonoraXAudioProcessorEditor::pushFx()
{
    FxParams fp;
    fp.reverbMix = (float)(reverbSlider.getValue() / 100.0);
    fp.drive = (float)(driveSlider.getValue() / 100.0);
    fp.chorusMix = (float)(chorusSlider.getValue() / 100.0);
    fp.compThreshold = (float)compSlider.getValue();
    fp.eqGainDb = (float)eqSlider.getValue();
    audioProcessor.updateFx(fp);
}

void SonoraXAudioProcessorEditor::performMidiDrag()
{
    auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("SONORA_X_" + juce::String((int)audioProcessor.settings.bpm) + "BPM.mid");
    if (audioProcessor.exportMidiToFile(tempFile))
    {
        juce::StringArray files;
        files.add(tempFile.getFullPathName());
        performExternalDragDropOfFiles(files, false);
        statusLabel.setText("MIDI dragged to DAW: " + tempFile.getFileName(), juce::dontSendNotification);
    }
}

SonoraXAudioProcessorEditor::~SonoraXAudioProcessorEditor() {}

void SonoraXAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (bgImage.isValid())
        g.drawImage(bgImage, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll(juce::Colour(0xff090d14));

    // Subtle dark scrim only behind interactive knob zones so everything stays crisp
    g.setColour(juce::Colour(0x99080c12));
    g.fillRoundedRectangle(245, 360, 750, 145, 8);
}

void SonoraXAudioProcessorEditor::resized()
{
    genreBox.setBounds(245, 62, 220, 26);
    keyBox.setBounds(475, 62, 110, 26);
    durationBox.setBounds(595, 62, 110, 26);

    loadLibButton.setBounds(56, 150, 168, 28);
    libraryLabel.setBounds(56, 184, 168, 22);

    // Upper Groove Knobs (right side of timeline)
    int startX = 258;
    bpmSlider.setBounds(startX + 0 * 145, 368, 86, 72);
    energySlider.setBounds(startX + 1 * 145, 368, 86, 72);
    guitarSlider.setBounds(startX + 2 * 145, 368, 86, 72);
    guiroSlider.setBounds(startX + 3 * 145, 368, 86, 72);
    bassSlider.setBounds(startX + 4 * 145, 368, 86, 72);

    // Lower FX Rack Knobs
    reverbSlider.setBounds(startX + 0 * 145, 444, 86, 58);
    driveSlider.setBounds(startX + 1 * 145, 444, 86, 58);
    chorusSlider.setBounds(startX + 2 * 145, 444, 86, 58);
    compSlider.setBounds(startX + 3 * 145, 444, 86, 58);
    eqSlider.setBounds(startX + 4 * 145, 444, 86, 58);

    generateButton.setBounds(838, 398, 128, 42);
    dragMidiButton.setBounds(838, 452, 128, 42);
    statusLabel.setBounds(245, 514, 580, 24);
}
