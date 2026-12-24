#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

/** The piano roll: wash, arpeggios and pad, the chords above, the playhead while the loop plays. */
class DungeonRoll : public juce::Component
{
public:
    explicit DungeonRoll (MagicDungeonProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    MagicDungeonProcessor& proc;
};

/** Drag this into the DAW to drop the loop's MIDI (all parts, one track each). */
class MidiDragZone : public juce::Component
{
public:
    explicit MidiDragZone (MagicDungeonProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
private:
    MagicDungeonProcessor& proc;
    bool dragging = false;
};

class MagicDungeonEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit MagicDungeonEditor (MagicDungeonProcessor&);
    ~MagicDungeonEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    MagicDungeonProcessor& proc;
    arp::dungeon::Core& core;
    juce::LookAndFeel_V4 laf;

    juce::Label title, nameLabel, info, desc, status, synthDesc;
    DungeonRoll roll;
    MidiDragZone dragZone;
    juce::TextButton playBtn { "Play" }, diceBtn { "Dice" }, newBtn { "New" }, varyBtn { "Vary" }, undoBtn { "Undo" }, redoBtn { "Redo" };
    juce::ComboBox scene, progPick, chordBars, arpStyle, synth, washPreset, arpPreset, padPreset, space, atmosphere, key, scale;
    juce::TextEditor prog;
    juce::Slider pause, wash, noteLength, echo, arps, atmosLevel, tempo, gain;
    juce::ToggleButton sevenths { "7th chords" }, washOn { "Wash" }, arpsOn { "Arpeggios" }, padOn { "Pad" }, fxOn { "FX (reverb & echo)" }, midiOut { "Send MIDI" };
    juce::TextButton importBtn { "Import..." }, midiBtn { "MIDI" }, mp3Btn { "MP3" }, wavBtn { "WAV" }, bothBtn { "MP3+MIDI" },
                     atmosBtn { "Atmosphere WAV" }, ideaBtn { "Save idea" }, soundsBtn { "Export sounds" };
    std::vector<std::unique_ptr<juce::Label>> captions;
    std::unique_ptr<juce::FileChooser> chooser;
    int presetsShown = -1;

    juce::Label& caption (const juce::String& text, juce::Component& forComp);
    std::map<juce::Component*, juce::Label*> captionOf;
    void setupSlider (juce::Slider&, double lo, double hi, double step);
    void fillPresets (juce::ComboBox&);
    void refresh();
    void timerCallback() override;
    /** After a change: `music` recomposes (same seed and name), otherwise the change is recorded for undo. */
    void apply (bool music);
    void say (const juce::String&);
    void importFile (const juce::File&);
    void exportAudio (const juce::String& ext, bool withMidi);
    void exportMidi();
    void exportAtmosphere();
    void saveIdea();
    void exportSounds();
    juce::File exportFolder() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MagicDungeonEditor)
};
