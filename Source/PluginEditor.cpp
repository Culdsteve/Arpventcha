#include "PluginEditor.h"
#include "GUI/Widgets.h"
#include "GUI/PianoRoll.h"
#include "GUI/SynthPanel.h"
#include "GUI/FxPanel.h"
#include "GUI/PatternPanel.h"
#include "GUI/InstrumentPanel.h"
#include "GUI/BatchPanel.h"
#include "GUI/SaveFolder.h"
#include "Engine/NameGenerator.h"
#include "Engine/Song.h"
#include "Engine/ExtraModes.h"

#if JucePlugin_Build_Standalone && (JUCE_ANDROID || JUCE_IOS)
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
 #define ARPV_HAS_AUDIO_SETTINGS 1
#else
 #define ARPV_HAS_AUDIO_SETTINGS 0
#endif

using namespace arp;

//==============================================================================
/** A page of the mobile layout: draws the section panels behind its controls. */
class MobilePage : public juce::Component
{
public:
    struct Section { juce::Rectangle<int> r; juce::String title; };
    std::vector<Section> sections;
    void paint (juce::Graphics& g) override
    {
        const auto* lf = dynamic_cast<FantasyLookAndFeel*> (&getLookAndFeel());
        const auto& t = lf ? lf->theme() : Themes::all().front();
        for (auto& sct : sections) drawSection (g, sct.r, sct.title, t, boostOf (*this));
    }
};

/** Scrolls a page by touch-dragging (knobs, the piano roll and the keyboard keep their own drags). */
class MobileViewport : public juce::Viewport
{
public:
    MobileViewport()
    {
        setScrollBarsShown (true, false);
        setScrollOnDragMode (juce::Viewport::ScrollOnDragMode::all);
    }
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    float level = 0;
    void paint (juce::Graphics& g) override
    {
        const auto* lf = dynamic_cast<FantasyLookAndFeel*> (&getLookAndFeel());
        const auto& t = lf ? lf->theme() : Themes::all().front();
        auto r = getLocalBounds().toFloat();
        g.setColour (t.panel2);
        g.fillRoundedRectangle (r, 3);
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto fill = r.withTop (r.getBottom() - r.getHeight() * frac);
        g.setGradientFill (juce::ColourGradient (t.accent2, 0, r.getBottom(), level > 0.95f ? t.danger : t.accent, 0, r.getY(), false));
        g.fillRoundedRectangle (fill, 3);
    }
};

//==============================================================================
class MainView : public juce::Component, public juce::FileDragAndDropTarget, private juce::ChangeListener, private juce::Timer
{
public:
    MainView (ArpventchaProcessor& p, ArpventchaEditor& e)
        : proc (p), editor (e),
          density (p.apvts, IDs::density, "Density", true),
          range (p.apvts, IDs::range, "Range", true),
          speed (p.apvts, IDs::speed, "Speed", true),
          length (p.apvts, IDs::length, "Length", true),
          rest (p.apvts, IDs::rest, "Rest", true),
          loopEnd (p.apvts, IDs::loopEnd, "Loop End"),
          strumKnob (p.apvts, IDs::strum, "Strum"),
          strumVaryKnob (p.apvts, IDs::strumVary, "Vary"),
          octaveKnob (p.apvts, IDs::octave, "Octave"),
          restartBtn (p.apvts, IDs::restart, "RESTART ON RELEASE"),
          fxBtn (p.apvts, IDs::fx, "FX"),
          chordBtn (p.apvts, IDs::chord, "PLAY ARP AS CHORD"),
          hostSyncBtn (p.apvts, IDs::hostSync, "FOLLOW HOST"),
          roll (p),
          tabs (juce::TabbedButtonBar::TabsAtTop),
          keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setWantsKeyboardFocus (true);

        // ---------------- top bar
        nameLabel.setFont (FantasyLookAndFeel::titleFont (30.0f));
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setEditable (false, true, false);
        nameLabel.setTooltip ("Generated name (double-click to rename). Used as the file name for MIDI, MP3 and preset export.");
        nameLabel.onTextChange = [this]
        {
            auto c = proc.getClip();
            c.name = nameLabel.getText().trim();
            if (c.name.isNotEmpty()) proc.commitClip (c, true);
        };
        addAndMakeVisible (nameLabel);
        renameBtn.setTooltip ("Roll a new name that matches the mood");
        renameBtn.onClick = [this]
        {
            auto c = proc.getClip();
            c.name = NameGenerator::generate (c, rng);
            proc.commitClip (c, true);
        };

        undoBtn.onClick = [this] { proc.undo(); };
        redoBtn.onClick = [this] { proc.redo(); };

        presetsBtn.onClick = [this] { showPresetsMenu(); };
        templatesBtn.setTooltip ("Generator templates: save / load every current setting, including the locks (no notes)");
        templatesBtn.onClick = [this] { showTemplatesMenu(); };
        for (auto& t : Themes::all()) themeBox.addItem (t.name, themeBox.getNumItems() + 1);
        themeBox.setTooltip ("Colour theme");
        themeBox.onChange = [this] { editor.applyTheme (themeBox.getText()); };
        for (int z : { 50, 60, 70, 75, 80, 90, 100, 110, 125, 150, 175, 200 }) zoomBox.addItem (juce::String (z) + "%", z);
        zoomBox.setTooltip ("GUI scale");
        zoomBox.onChange = [this] { if (zoomBox.getSelectedId() > 0) editor.setScale ((float) zoomBox.getSelectedId() / 100.0f); };
        maxBtn.setTooltip ("Maximize / restore the window");
        maxBtn.onClick = [this] { editor.toggleMaximize(); };
        panicBtn.setTooltip ("MIDI panic: all notes off everywhere");
        panicBtn.onClick = [this] { proc.panic(); status ("Panic: all notes off"); };

        exportMidiBtn.setTooltip ("Save what you hear as MIDI (chords, strum, octave baked in): Save As with the automatic file name.\n"
                                  "Named \"Key Scale BPM - Name\"; export key / octave are set in the Batch tab.");
        exportMp3Btn.setTooltip ("Render and save an MP3 (instrument, FX and Mixer): Save As with the automatic file name");
        exportWavBtn.setTooltip ("Render and export WAV (instrument, FX and Mixer): choose a folder, like Import MIDI");
        exportMidiBtn.onClick = [this] { exportMidi(); };
        exportMp3Btn.onClick = [this] { exportAudio ("mp3"); };
        exportWavBtn.onClick = [this] { exportAudio ("wav"); };
        exportBothBtn.setTooltip ("Save an MP3 and the MIDI together (one Save As, same name)");
        exportBothBtn.onClick = [this] { exportMp3AndMidi(); };
        dragZone.makeFile = [this] { return proc.writeTempMidiForDrag(); };
        dragZone.setTooltip ("Drag the clip into your DAW as a MIDI file (with a second \"... Bass\" file when Bass is on)");

        // ---------------- generator row
        sectionBox.addItemList (Generator::sectionNames(), 1);
        sectionBox.setTooltip ("Song section: shapes the generated MIDI to fit an intro, verse, chorus, bridge, ending...\n"
                               "Free = no shaping. Works on top of the Arpeggio / Motif style.");
        sectionBox.onChange = [this]
        {
            if (syncing || sectionBox.getSelectedId() <= 0) return;
            proc.setGenSection (sectionBox.getSelectedId() - 1);
            proc.generateNew (false);
            status ("Section: " + sectionBox.getText() + "  -  \"" + proc.getClip().name + "\"");
        };
        modeBox.addItemList (Generator::modeNames(), 1);
        modeBox.setTooltip ("Arpeggio: broken chords - Motif: short melodic shapes - Theme: a melody in a mood (the box below)\n"
                            "Groove: a rhythmic riff on the chord roots - Phrase: whole melodic sentences with cadences\n"
                            "Song: a whole song (intro, verses, repeated chorus, bridge, ending) around one main theme;\n"
                            "melody, bass and counter take turns. Theme and Song switch Bass and Counter on.");
        modeBox.onChange = [this]
        {
            const auto m = genModeFromInt (modeBox.getSelectedId() - 1);
            proc.setGenMode (m);
            if (m == GenMode::Theme || m == GenMode::Song) proc.pickMood (0);
            else { proc.setGenStyle (0); proc.generateNew (false); }
            refreshStyles();
            status (Generator::modeNames()[(int) m] + ": " + styleBox.getText() + describeStyle());
        };
        styleBox.onChange = [this]
        {
            if (styleBox.getSelectedId() <= 0) return;
            if (proc.getGenMode() == GenMode::Theme || proc.getGenMode() == GenMode::Song) proc.pickMood (styleBox.getSelectedId() - 1);
            else
            {
                proc.setGenStyle (styleBox.getSelectedId() - 1);
                proc.generateNew (false);
            }
            status (styleBox.getText() + describeStyle() + "  -  \"" + proc.getClip().name + "\"");
        };
        newBtn.setTooltip ("Generate a brand-new arp/motif with the current settings");
        newBtn.onClick = [this] { proc.generateNew (true); status ("Generated \"" + proc.getClip().name + "\""); };
        variationBtn.setTooltip ("Random variation of the current clip");
        variationBtn.onClick = [this] { proc.makeVariation(); status ("Variation: \"" + proc.getClip().name + "\""); };
        dice.onClick = [this]
        {
            proc.rollDice();
            syncFromProcessor();
            const auto vst = proc.getDiceHostedPreset();
            status ("The dice have spoken: \"" + proc.getClip().name + "\""
                    + (vst.isNotEmpty() ? "  -  VST3 preset: " + vst : juce::String()));
        };

        juce::StringArray chordNames;
        for (auto& c : Theory::chordTypes()) chordNames.add (c.name);
        chordTypeBox.addItemList (chordNames, 1);
        chordTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, IDs::chordType, chordTypeBox);
        chordBtn.setTooltip ("ON: hold one key and every sequencer note becomes the selected chord, transposed to your key.\n"
                             "OFF: held keys play the arp/motif at the key(s) you hold.\n"
                             "Hold several keys: the shape you hold is applied to every note. Release to stop.");
        restartBtn.setTooltip ("Restart on release: when you let go of every key, the arp/motif goes back to its start.\n"
                               "Off: it pauses where it was and continues on the next key press.");
        {
            juce::StringArray names;
            for (auto& n : ArpPlayer::strumTypeNames()) names.add ("Strum: " + n);
            strumTypeBox.addItemList (names, 1);
            strumTypeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, IDs::strumType, strumTypeBox);
            strumTypeBox.setTooltip ("Strum type: how notes that start together (chords) are spread in time.\n"
                                     "Down, Up, alternating, random, inside-out, harp glide, lazy drag, swell, rake, flam...");
            strumKnob.slider.setTooltip ("Strum time: total spread of one strum, 0 ms (block chord) to 2 s (slow harp roll)");
            strumVaryKnob.slider.setTooltip ("Strum variation: randomises strum time, note timing and velocity for a human feel");
            octaveKnob.slider.setTooltip ("Octave shift for everything the arp plays (-3 to +3)");
        }
        loopBtn.setRadioGroupId (77);
        singleBtn.setRadioGroupId (77);
        loopBtn.setClickingTogglesState (true);
        singleBtn.setClickingTogglesState (true);
        loopBtn.onClick = [this] { setParam (IDs::loop, 1.0f); };
        singleBtn.onClick = [this] { setParam (IDs::loop, 0.0f); };
        loopBtn.setTooltip ("Loop: plays the arp/motif over and over");
        singleBtn.setTooltip ("Single: one play-through");
        hostSyncBtn.setTooltip ("In a DAW: follow host tempo and transport");

        // ---------------- toolbar
        playBtn.setClickingTogglesState (true);
        playBtn.onClick = [this] { proc.setPlaying (playBtn.getToggleState()); };
        stopBtn.onClick = [this]
        {
            const bool wasStopped = ! proc.playing.load() && ! proc.recording.load() && ! proc.hostDriving.load();
            proc.stopPressed();
            playBtn.setToggleState (false, juce::dontSendNotification);
            status (wasStopped ? "Back to the beginning" : "Stopped (press Stop again to return to the beginning)");
        };
        stopBtn.setTooltip ("Stop: pauses at the playhead. Press again to go back to the beginning.");
        playBtn.setTooltip ("Play from the playhead (click anywhere in the sequencer to move it) - Space");
        recBtn.setClickingTogglesState (true);
        recBtn.setTooltip ("Record everything you hear: your keyboard, the arp/motif, chord-mode chords and strums");
        recBtn.onClick = [this] { proc.setRecording (recBtn.getToggleState()); status (recBtn.getToggleState() ? "Recording..." : "Recording finished"); };
        soundBtn.attach (proc.apvts, IDs::sound);
        soundBtn.setTooltip ("Sound: instruments on/off (turn off to use MIDI out only)");
        fxBtn.setTooltip ("Effects on/off");
        bassBtn.setClickingTogglesState (true);
        bassBtn.getProperties().set ("bass", true);
        bassBtn.setTooltip ("Bass: adds a bass line that follows the chord progression and the rhythm of the sequence.\n"
                            "Drawn in its own colour. While on, every new clip gets a matching bass. MIDI export writes\n"
                            "a second file with \"Bass\" after the name.");
        bassBtn.onClick = [this]
        {
            proc.setBassOn (bassBtn.getToggleState());
            roll.zoomToFit();
            status (bassBtn.getToggleState() ? "Bass added (" + juce::String ((int) proc.getClip().bass.size()) + " notes)" : "Bass removed");
        };
        counterBtn.setClickingTogglesState (true);
        counterBtn.getProperties().set ("bass", true);
        counterBtn.setTooltip ("Counter: adds a counter melody that answers the melody (it moves where the melody holds,\n"
                               "mostly in contrary motion, below it) on its own instrument (the box next to it).\n"
                               "MIDI export writes \"... Counter.mid\" and \"... All Parts.mid\" too.");
        counterBtn.onClick = [this]
        {
            proc.setCounterOn (counterBtn.getToggleState());
            roll.zoomToFit();
            status (counterBtn.getToggleState() ? "Counter melody added (" + juce::String ((int) proc.getClip().counter.size()) + " notes) on "
                                                   + proc.getPartPreset (ArpventchaProcessor::counterPart)
                                                : juce::String ("Counter melody removed"));
        };
        bassInstBox.setTooltip ("The bass part's instrument: Same as melody (default: the melody's preset or the loaded VST3 / AUv3),\n"
                                "or its own (double bass, low strings, cello, tuba...)");
        counterInstBox.setTooltip ("The counter melody's instrument (solo cello, viola, flute, clarinet, choir...)");
        syncPartBox (bassInstBox, ArpventchaProcessor::bassPart);
        syncPartBox (counterInstBox, ArpventchaProcessor::counterPart);
        bassInstBox.onChange = [this]
        {
            if (syncing || bassInstBox.getSelectedId() <= 0) return;
            proc.setPartPreset (ArpventchaProcessor::bassPart, bassInstBox.getText());
            status ("Bass instrument: " + bassInstBox.getText());
        };
        counterInstBox.onChange = [this]
        {
            if (syncing || counterInstBox.getSelectedId() <= 0) return;
            proc.setPartPreset (ArpventchaProcessor::counterPart, counterInstBox.getText());
            status ("Counter instrument: " + counterInstBox.getText());
        };

        auto transform = [this] (juce::TextButton& b, const juce::String& tip, std::function<void (Clip&)> fn)
        {
            b.setTooltip (tip);
            b.onClick = [this, fn] { proc.applyTransform (fn); };   // the selected bar only, or all
        };
        transform (quantizeBtn, "Quantize selected (or all) notes to the grid", [this] (Clip& c) { Transforms::quantize (c, roll.getSnap()); });
        transform (humanizeBtn, "Humanize timing, length and velocity", [this] (Clip& c) { Transforms::humanize (c, rng, 0.7f); });
        transform (lengthsBtn, "Randomly make notes shorter or longer", [this] (Clip& c) { Transforms::randomLengths (c, rng); });
        transform (slideBtn, "Slide notes dramatically left/right at random", [this] (Clip& c) { Transforms::slideRandom (c, rng); });
        inversionBtn.setTooltip ("Inversion: every bar plays bar 1's figure on its own chord, each in a random inversion\n"
                                 "(root position, 1st or 2nd; neighbouring bars always differ). Click again for new ones.\n"
                                 "With a bar selected, only that bar (bar 1 selected: bar 1 gets a 1st or 2nd inversion).");
        inversionBtn.onClick = [this]
        {
            const auto inv = proc.makeInversions();
            if (inv.empty()) { status ("Inversion: bar 1 has no notes to invert"); return; }
            juce::StringArray parts;
            for (size_t b = 0; b < inv.size(); ++b)
                if (inv[b] >= 0) parts.add ("bar " + juce::String ((int) b + 1) + " " + Transforms::inversionName (inv[b]));
            status ("Inversions: " + parts.joinIntoString (", "));
        };
        transform (scatterBtn, "Move notes up/down at random, staying in scale", [this] (Clip& c) { Transforms::scatterPitch (c, rng); });
        leftBtn.onClick  = [this] { applyMove ([] (Clip& c) { Transforms::moveTime (c, -1); }); };
        rightBtn.onClick = [this] { applyMove ([] (Clip& c) { Transforms::moveTime (c, 1); }); };
        upBtn.onClick    = [this] { applyMove ([] (Clip& c) { Transforms::moveScale (c, 1); }); };
        downBtn.onClick  = [this] { applyMove ([] (Clip& c) { Transforms::moveScale (c, -1); }); };

        for (auto* b : std::initializer_list<juce::Button*> { &toolSelect, &toolDraw, &toolPaint, &toolErase })
        {
            b->setRadioGroupId (88);
            b->setClickingTogglesState (true);
        }
        toolSelect.setToggleState (true, juce::dontSendNotification);
        toolSelect.setTooltip ("Select: pointer tool to select / move / resize (1). Drag empty space for a marquee. Double-click to add/remove.");
        toolDraw.setTooltip ("Draw notes with length (2)");
        toolPaint.setTooltip ("Paint single grid notes by dragging (3)");
        toolErase.setTooltip ("Erase notes (4). Right-click erases with any tool.");
        toolSelect.onClick = [this] { roll.setTool (PianoRoll::Tool::Select); };
        toolDraw.onClick   = [this] { roll.setTool (PianoRoll::Tool::Draw); };
        toolPaint.onClick  = [this] { roll.setTool (PianoRoll::Tool::Paint); };
        toolErase.onClick  = [this] { roll.setTool (PianoRoll::Tool::Erase); };
        selectAllBtn.onClick = [this] { proc.applyTransform ([] (Clip& c) { Transforms::selectAll (c, true); }); };
        selectNoneBtn.onClick = [this] { auto c = proc.getClip(); Transforms::selectAll (c, false); proc.commitClip (c); };
        deleteBtn.onClick = [this] { auto c = proc.getClip(); Transforms::deleteSelected (c); proc.commitClip (c); };
        dupBtn.onClick = [this] { auto c = proc.getClip(); Transforms::duplicateSelected (c); proc.commitClip (c); };
        clearAllBtn.getProperties().set ("danger", true);
        clearAllBtn.setTooltip ("Clear: delete every note in the sequencer (undoable)");
        deleteBtn.setTooltip ("Delete the selected notes");
        selectAllBtn.setTooltip ("Select all notes");
        selectNoneBtn.setTooltip ("None: deselect all notes");
        dupBtn.setTooltip ("Duplicate the selected notes");
        octUpBtn.onClick = [this] { applyMove ([] (Clip& c) { Transforms::transposeOctave (c, 1); }); };
        octDownBtn.onClick = [this] { applyMove ([] (Clip& c) { Transforms::transposeOctave (c, -1); }); };
        clearAllBtn.onClick = [this]
        {
            proc.clearAll();
            status (proc.getSelectedBar() >= 0 ? "Cleared bar " + juce::String (proc.getSelectedBar() + 1) + " (Undo brings it back)"
                                               : juce::String ("Cleared all notes (Undo brings them back)"));
        };
        barBtn.setTooltip ("Bar select: pick one bar. While a bar is selected, the dice, knobs and buttons change only that bar.\n"
                           "Double-click a bar number in the sequencer's bar ruler to select it too.");
        barBtn.onClick = [this] { showBarMenu(); };
        roll.onBarSelect = [this] (int bar)
        {
            proc.setSelectedBar (bar == proc.getSelectedBar() ? -1 : bar);
            status (proc.getSelectedBar() >= 0 ? "Bar " + juce::String (proc.getSelectedBar() + 1) + " selected: only this bar changes"
                                               : juce::String ("All bars"));
        };
        importBtn.setTooltip ("Import a MIDI file into the sequencer (or drag a .mid file onto the window)");
        importBtn.onClick = [this] { importMidiDialog(); };
        recLoopBtn.setClickingTogglesState (true);
        recLoopBtn.setToggleState (proc.recLoop, juce::dontSendNotification);
        recLoopBtn.setTooltip ("Loop recording: notes land at their position in the looping clip");
        recLoopBtn.onClick = [this] { proc.recLoop = recLoopBtn.getToggleState(); };
        overdubBtn.setClickingTogglesState (true);
        overdubBtn.setToggleState (proc.recOverdub, juce::dontSendNotification);
        overdubBtn.setTooltip ("Overdub: add the recording to the existing notes instead of replacing them");
        overdubBtn.onClick = [this] { proc.recOverdub = overdubBtn.getToggleState(); };
        const std::pair<const char*, double> snaps[] = { { "1/4", 1.0 }, { "1/8", 0.5 }, { "1/16", 0.25 }, { "1/32", 0.125 }, { "1/8 T", 1.0 / 3.0 }, { "1/16 T", 1.0 / 6.0 }, { "Off", 0.0 } };
        for (int i = 0; i < 7; ++i) { snapBox.addItem (snaps[i].first, i + 1); snapValues[(size_t) i] = snaps[i].second; }
        snapBox.setSelectedId (3, juce::dontSendNotification);
        snapBox.setTooltip ("Grid / snap");
        snapBox.onChange = [this]
        {
            const double v = snapValues[(size_t) juce::jlimit (0, 6, snapBox.getSelectedId() - 1)];
            roll.setSnap (v);
            if (v > 0) { auto c = proc.getClip(); c.grid = v; proc.updateClipNoUndo (c); }
        };
        fitBtn.onClick = [this] { roll.zoomToFit(); };
        fitBtn.setTooltip ("Zoom to fit (Ctrl+wheel zooms, Shift+wheel scrolls, Alt+wheel edits velocity)");

        // ---------------- info strip (note, key, scale, sig, bpm, progression)
        noteInfo.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        keyBox.addItemList (Theory::keyNames(), 1);
        for (int i = 0; i < (int) Theory::scales().size(); ++i) scaleBox.addItem (Theory::scales()[(size_t) i].name, i + 1);
        for (int i = 0; i < (int) Theory::timeSigs().size(); ++i) sigBox.addItem (Theory::timeSigName (Theory::timeSigs()[(size_t) i]), i + 1);
        progBox.setEditableText (true);
        progBox.addItemList (Theory::progressionPresets(), 1);
        progBox.setTooltip ("Chord progression in roman numerals (e.g. i VI III VII). Click a chord in the lane above the notes to edit one bar.");
        {
            const auto names = Transforms::noteLengthNames();
            for (int i = 0; i < names.size(); ++i) noteLenBox.addItem (i == 0 ? juce::String ("Length: Free") : "Length: " + names[i], i + 1);
        }
        noteLenBox.setTooltip ("Note length: sets every note in the sequencer (and the bass) to this length.\n"
                               "Free keeps the generated lengths. Legato holds each note until the next one.");
        noteLenBox.onChange = [this]
        {
            if (syncing || noteLenBox.getSelectedId() <= 0) return;
            proc.setNoteLength (noteLenBox.getSelectedId() - 1);
            status (noteLenBox.getSelectedId() == 1 ? "Note length: Free (generated lengths)" : "All notes set to " + noteLenBox.getText().fromFirstOccurrenceOf (": ", false, false));
        };
        bpmSlider.setSliderStyle (juce::Slider::IncDecButtons);
        bpmSlider.setRange (30, 240, 1);
        bpmSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 46, 24);
        keyBox.onChange = [this] { if (! syncing) { auto c = proc.getClip(); Transforms::conformTo (c, keyBox.getSelectedId() - 1, c.scaleIndex); proc.commitClip (c, true); } };
        scaleBox.onChange = [this] { if (! syncing) { auto c = proc.getClip(); Transforms::conformTo (c, c.key, scaleBox.getSelectedId() - 1); proc.commitClip (c, true); } };
        sigBox.onChange = [this]
        {
            if (syncing) return;
            auto c = proc.getClip();
            c.sig = Theory::timeSigs()[(size_t) juce::jmax (0, sigBox.getSelectedId() - 1)];
            proc.updateClipNoUndo (c);
            proc.regenerateFromKnobs();
        };
        bpmSlider.onValueChange = [this] { if (! syncing) { auto c = proc.getClip(); c.bpm = bpmSlider.getValue(); proc.commitClip (c, true); } };
        progBox.onChange = [this]
        {
            if (syncing) return;
            auto c = proc.getClip();
            c.progression = Theory::parseProgression (progBox.getText());
            proc.updateClipNoUndo (c);
            proc.regenerateFromKnobs();
        };
        recQuantize.setClickingTogglesState (true);
        recQuantize.setToggleState (proc.snapRecording, juce::dontSendNotification);
        recQuantize.setTooltip ("Quantize recordings to the grid (MIDI is quantized by default)");
        recQuantize.onClick = [this] { proc.snapRecording = recQuantize.getToggleState(); };
        statusLabel.setJustificationType (juce::Justification::centredRight);
        statusLabel.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::italic)));

        roll.onHover = [this] (const juce::String& s) { noteInfo.setText (s.isEmpty() ? "Note: -" : "Note: " + s, juce::dontSendNotification); };
        roll.onChordLaneEdit = [this] (int bar, int degree)
        {
            auto c = proc.getClip();
            std::vector<int> prog;
            for (int b = 0; b < c.numBars(); ++b) prog.push_back (c.degreeAtBeat (b * c.beatsPerBar() + 0.001));
            if (bar < (int) prog.size()) prog[(size_t) bar] = degree;
            c.progression = prog;
            proc.updateClipNoUndo (c);
            proc.regenerateFromKnobs();
        };

        // ---------------- lock wiring
        auto bindLock = [this] (LockButton& l, const juce::String& key)
        {
            l.setToggleState (proc.isLocked (key), juce::dontSendNotification);
            l.onClick = [this, &l, key] { proc.setLocked (key, l.getToggleState()); };
        };
        bindLock (density.lock, "density");
        bindLock (range.lock, "range");
        bindLock (speed.lock, "speed");
        bindLock (length.lock, "length");
        bindLock (rest.lock, "rest");
        rest.slider.setTooltip ("Rest: removes notes at random to leave space (seeded, so more rest removes more of the same notes)");
        loopEnd.slider.setTooltip ("Loop End: deletes notes in the last part of the very last bar (default 1/4 bar)\n"
                                   "so delay, echo and reverb can ring out before the loop starts again");
        bindLock (sectionLock, "section");
        bindLock (modeLock, "mode");
        bindLock (styleLock, "style");
        bindLock (chordLock, "chordType");
        bindLock (keyLock, "key");
        bindLock (scaleLock, "scale");
        bindLock (sigLock, "sig");
        bindLock (bpmLock, "bpm");
        bindLock (progLock, "progression");
        bindLock (noteLenLock, "noteLength");
        noteLenLock.setTooltip ("Lock the note length from the dice");
        bindLock (instLock, "instrument");
        instLock.setTooltip ("Lock the instrument preset from the dice");

        // ---------------- tabs (desktop) / pages (mobile)
        synthPanel = std::make_unique<SynthPanel> (proc);
        fxPanel = std::make_unique<FxPanel> (proc);
        patternPanel = std::make_unique<PatternPanel> (proc);
        instPanel = std::make_unique<InstrumentPanel> (proc);
        mixerPanel = std::make_unique<MixerPanel> (proc);
        batchPanel = std::make_unique<BatchPanel> (proc);
        synthPanel->onStatus = fxPanel->onStatus = patternPanel->onStatus = instPanel->onStatus = mixerPanel->onStatus
            = batchPanel->onStatus = [this] (const juce::String& s) { status (s); };
        tabs.setTabBarDepth (30);
        tabs.setOutline (0);

        // ---------------- mobile layout pieces
        const char* pageNames[] = { "Generator", "SEQ", "VST3", "Synth", "FX", "Mixer", "Batch" };
        for (int i = 0; i < numPages; ++i)
        {
            auto& b = pageBtns[(size_t) i];
            b.setButtonText (pageNames[i]);
            b.setRadioGroupId (4321);
            b.setClickingTogglesState (true);
            b.onClick = [this, i] { showPage (i); };
        }
        pageBtns[0].setTooltip ("Generator: everything that makes a new clip, plus import and export");
        pageBtns[1].setTooltip ("SEQ: the piano roll and the buttons that edit the notes");
        layoutBtn.setTooltip ("Switch between the desktop layout and the mobile layout (pages, big touch controls)");
        layoutBtn.onClick = [this] { editor.setMobileLayout (! mobile); };
        patternsBtn.setClickingTogglesState (true);
        patternsBtn.setTooltip ("Show the clip library and pattern chain in place of the piano roll");
        patternsBtn.onClick = [this] { resized(); };
        audioBtn.setTooltip ("Audio output and MIDI input devices");
        audioBtn.onClick = [this]
        {
           #if ARPV_HAS_AUDIO_SETTINGS
            if (auto* h = juce::StandalonePluginHolder::getInstance()) h->showAudioSettingsDialog();
           #endif
        };
        instLabel.setJustificationType (juce::Justification::centredLeft);
        instLabel.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        for (auto* c : std::initializer_list<juce::Component*> { &roll, &keyboard, &density, &range, &speed, &length, &rest, &loopEnd,
                                                                 &strumKnob, &strumVaryKnob, &octaveKnob, &bpmSlider })
            c->setViewportIgnoreDragFlag (true);
        genView.setViewedComponent (&genPage, false);
        seqToolsView.setViewedComponent (&seqTools, false);
        for (auto* v : { &genView, &seqToolsView, &vstView, &synthView, &fxView, &mixerView, &batchView, &patternView })
            v->setScrollBarThickness (22);   // wide enough to grab with a finger

        keyboard.setAvailableRange (24, 108);
        keyboard.setKeyWidth (16.0f);
        keyboard.setLowestVisibleKey (36);
        keyboard.setWantsKeyboardFocus (false);

        for (auto* c : desktopControls())
            addAndMakeVisible (c);
        addAndMakeVisible (layoutBtn);
        if (proc.mobileLayout) setMobile (true);
        else addDesktopTabs();

        proc.addChangeListener (this);
        syncFromProcessor();
        startTimerHz (30);
    }

    std::vector<juce::Component*> desktopControls()
    {
        return {
                 &renameBtn, &undoBtn, &redoBtn, &presetsBtn, &templatesBtn, &themeBox, &zoomBox, &maxBtn, &panicBtn,
                 &exportMidiBtn, &dragZone, &exportMp3Btn, &exportWavBtn, &exportBothBtn, &counterBtn, &bassInstBox, &counterInstBox,
                 &sectionBox, &sectionLock, &modeBox, &modeLock, &styleBox, &styleLock, &density, &range, &speed, &length, &rest, &loopEnd, &dice, &newBtn, &variationBtn,
                 &chordBtn, &chordTypeBox, &chordLock, &loopBtn, &singleBtn, &hostSyncBtn, &instLock, &meter,
                 &restartBtn, &strumTypeBox, &strumKnob, &strumVaryKnob, &octaveKnob, &clearAllBtn, &importBtn, &recLoopBtn, &overdubBtn,
                 &playBtn, &stopBtn, &recBtn, &soundBtn, &fxBtn, &bassBtn, &quantizeBtn, &humanizeBtn, &lengthsBtn, &slideBtn, &scatterBtn, &inversionBtn,
                 &leftBtn, &rightBtn, &upBtn, &downBtn, &toolSelect, &toolDraw, &toolPaint, &toolErase,
                 &selectAllBtn, &selectNoneBtn, &deleteBtn, &dupBtn, &barBtn, &snapBox, &fitBtn, &octUpBtn, &octDownBtn,
                 &noteInfo, &keyBox, &keyLock, &scaleBox, &scaleLock, &sigBox, &sigLock, &bpmSlider, &bpmLock, &progBox, &progLock, &noteLenBox, &noteLenLock,
                 &recQuantize, &roll, &tabs, &statusLabel, &keyboard, &nameLabel };
    }

    ~MainView() override
    {
        proc.removeChangeListener (this);
        tabs.clearTabs();
        for (auto* v : { &genView, &seqToolsView, &vstView, &synthView, &fxView, &mixerView, &batchView, &patternView })
            v->setViewedComponent (nullptr, false);
    }

    void firstLayoutDone() { roll.zoomToFit(); }
    void selectTab (int i) { if (mobile) showPage (i); else tabs.setCurrentTabIndex (juce::jlimit (0, tabs.getNumTabs() - 1, i)); }
    void testSaveDialog (bool mp3) { if (mp3) exportMp3AndMidi(); else exportMidi(); }   // snapshot hook: ARPV_DIALOG=save / savemp3
    bool isMobile() const { return mobile; }

    void addDesktopTabs()
    {
        tabs.clearTabs();
        tabs.addTab ("Synth", juce::Colours::transparentBlack, synthPanel.get(), false);
        tabs.addTab ("FX", juce::Colours::transparentBlack, fxPanel.get(), false);
        tabs.addTab ("Mixer", juce::Colours::transparentBlack, mixerPanel.get(), false);
        tabs.addTab ("Patterns", juce::Colours::transparentBlack, patternPanel.get(), false);
        tabs.addTab ("Instrument (VST3)", juce::Colours::transparentBlack, instPanel.get(), false);
        tabs.addTab ("Batch", juce::Colours::transparentBlack, batchPanel.get(), false);
    }

    /** Switch between the desktop layout (one big screen, tabs at the bottom) and the mobile layout
        (page buttons across the top, every control big enough for a finger, pages that scroll). */
    void setMobile (bool m)
    {
        if (m == mobile && (m ? genView.getParentComponent() == this : tabs.getNumTabs() > 0)) return;
        mobile = m;
        editor.getLnf().boost = m ? 1.5f : 1.0f;

        // detach every control from wherever it lives now
        auto all = desktopControls();
        for (auto* c : { (juce::Component*) synthPanel.get(), (juce::Component*) fxPanel.get(), (juce::Component*) mixerPanel.get(),
                         (juce::Component*) patternPanel.get(), (juce::Component*) instPanel.get(), (juce::Component*) batchPanel.get(),
                         (juce::Component*) &layoutBtn, (juce::Component*) &instLabel, (juce::Component*) &patternsBtn, (juce::Component*) &audioBtn })
            all.push_back (c);
        for (auto& b : pageBtns) all.push_back (&b);
        for (auto* c : all)
            if (auto* parent = c->getParentComponent()) parent->removeChildComponent (c);
        removeAllChildren();
        genPage.removeAllChildren();
        seqTools.removeAllChildren();
        seqPage.removeAllChildren();
        tabs.clearTabs();
        for (auto* v : { &vstView, &synthView, &fxView, &mixerView, &batchView, &patternView })
            v->setViewedComponent (nullptr, false);

        bpmSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, m ? 80 : 46, m ? 40 : 24);
        synthPanel->mobile = fxPanel->mobile = mixerPanel->mobile = m;
        patternPanel->mobile = instPanel->mobile = batchPanel->mobile = m;

        if (! m)
        {
            for (auto* c : desktopControls()) addAndMakeVisible (c);
            addAndMakeVisible (layoutBtn);
            layoutBtn.setButtonText ("Mobile");
            addDesktopTabs();
            roll.setVisible (true);
        }
        else
        {
            for (auto& b : pageBtns) addAndMakeVisible (b);
            for (auto* c : { (juce::Component*) &playBtn, (juce::Component*) &stopBtn, (juce::Component*) &recBtn,
                             (juce::Component*) &statusLabel, (juce::Component*) &meter })
                addAndMakeVisible (c);
            for (auto* c : genControls()) genPage.addAndMakeVisible (c);
            for (auto* c : seqControls()) seqTools.addAndMakeVisible (c);
            seqPage.addAndMakeVisible (roll);
            seqPage.addAndMakeVisible (keyboard);
            seqPage.addAndMakeVisible (seqToolsView);
            seqPage.addChildComponent (patternView);
            vstView.setViewedComponent (instPanel.get(), false);
            synthView.setViewedComponent (synthPanel.get(), false);
            fxView.setViewedComponent (fxPanel.get(), false);
            mixerView.setViewedComponent (mixerPanel.get(), false);
            batchView.setViewedComponent (batchPanel.get(), false);
            patternView.setViewedComponent (patternPanel.get(), false);
            for (auto* c : { (juce::Component*) &genView, (juce::Component*) &seqPage, (juce::Component*) &vstView, (juce::Component*) &synthView,
                             (juce::Component*) &fxView, (juce::Component*) &mixerView, (juce::Component*) &batchView })
                addChildComponent (c);
            layoutBtn.setButtonText ("Desktop Layout");
            showPage (page);
        }
        editor.sendLookAndFeelChange();
        resized();
        if (getWidth() > 0) roll.zoomToFit();
        repaint();
    }

    void showPage (int i)
    {
        page = juce::jlimit (0, numPages - 1, i);
        for (int k = 0; k < numPages; ++k) pageBtns[(size_t) k].setToggleState (k == page, juce::dontSendNotification);
        juce::Component* pages[] = { &genView, &seqPage, &vstView, &synthView, &fxView, &mixerView, &batchView };
        for (int k = 0; k < numPages; ++k) pages[k]->setVisible (mobile && k == page);
        if (mobile) resized();
    }

    /** The Generator page: generator options, performance, knobs, the generating buttons and drop-downs, import and export. */
    std::vector<juce::Component*> genControls()
    {
        std::vector<juce::Component*> v {
            &nameLabel, &renameBtn, &undoBtn, &redoBtn, &presetsBtn, &templatesBtn,
            &dice, &newBtn, &variationBtn, &bassBtn, &counterBtn, &sectionBox, &sectionLock, &modeBox, &modeLock, &styleBox, &styleLock,
            &instLabel, &instLock,
            &density, &range, &rest, &speed, &length, &loopEnd,
            &keyBox, &keyLock, &scaleBox, &scaleLock, &sigBox, &sigLock, &bpmSlider, &bpmLock, &progBox, &progLock, &noteLenBox, &noteLenLock,
            &chordBtn, &restartBtn, &chordTypeBox, &chordLock, &strumTypeBox, &loopBtn, &singleBtn, &hostSyncBtn,
            &strumKnob, &strumVaryKnob, &octaveKnob, &soundBtn, &fxBtn, &panicBtn,
            &importBtn, &exportMidiBtn, &exportMp3Btn, &exportWavBtn, &exportBothBtn, &themeBox,
            &counterBtn, &bassInstBox, &counterInstBox };
       #if ARPV_HAS_AUDIO_SETTINGS
        v.push_back (&audioBtn);
       #endif
       #if ! (JUCE_ANDROID || JUCE_IOS)
        v.push_back (&dragZone);
        v.push_back (&layoutBtn);
       #endif
        return v;
    }

    /** The SEQ page: the buttons that edit the MIDI after it was generated. */
    std::vector<juce::Component*> seqControls()
    {
        return { &noteInfo, &quantizeBtn, &humanizeBtn, &lengthsBtn, &slideBtn, &scatterBtn, &inversionBtn,
                 &leftBtn, &rightBtn, &upBtn, &downBtn, &octUpBtn, &octDownBtn,
                 &toolSelect, &toolDraw, &toolPaint, &toolErase, &selectAllBtn, &selectNoneBtn, &deleteBtn, &dupBtn, &clearAllBtn,
                 &barBtn, &snapBox, &fitBtn, &recQuantize, &recLoopBtn, &overdubBtn, &patternsBtn };
    }

    // ---- mobile layout (logical units; the editor scales the whole view to the screen)
    int layoutGenPage (int width, bool apply)
    {
        const float bf = editor.getLnf().boost;
        const int b = juce::roundToInt (bf * 10);                 // 15 in the mobile layout
        const int rowH = juce::roundToInt (40 * bf), gap = 8, title = juce::roundToInt (26 * bf);
        const float knobRows = 2.6f;
        if (apply) genPage.sections.clear();
        int y = 6;
        auto section = [&] (const juce::String& name, std::vector<FlowItem> items)
        {
            const juce::Rectangle<int> inner (16, y + title, width - 32, 100000);
            const int h = layoutFlow (inner, items, rowH, gap, apply);
            if (apply) genPage.sections.push_back ({ { 6, y, width - 12, h + title + 14 }, name });
            y += h + title + 14 + gap;
        };
        section ("Clip", { { &nameLabel, 1000, nullptr, 1.2f, true },
                           { &renameBtn, 12 * b, nullptr, 1, true }, { &undoBtn, 6 * b }, { &redoBtn, 6 * b },
                           { &presetsBtn, 12 * b }, { &templatesBtn, 14 * b } });
        section ("Generator", { { &dice, 2 * rowH, nullptr, 2.0f, true }, { &newBtn, 12 * b, nullptr, 2.0f }, { &variationBtn, 10 * b, nullptr, 2.0f },
                                { &sectionBox, 22 * b, &sectionLock, 1, true }, { &modeBox, 20 * b, &modeLock }, { &styleBox, 24 * b, &styleLock },
                                { &instLabel, 30 * b, &instLock, 1, true },
                                { &bassBtn, 10 * b, nullptr, 1, true }, { &bassInstBox, 24 * b },
                                { &counterBtn, 12 * b, nullptr, 1, true }, { &counterInstBox, 24 * b } });
        section ("Knobs", { { &density, 10 * b, nullptr, knobRows, true }, { &range, 10 * b, nullptr, knobRows }, { &rest, 10 * b, nullptr, knobRows },
                            { &speed, 10 * b, nullptr, knobRows }, { &length, 10 * b, nullptr, knobRows }, { &loopEnd, 10 * b, nullptr, knobRows } });
        section ("Key, scale, tempo & chords", { { &keyBox, 12 * b, &keyLock, 1, true }, { &scaleBox, 22 * b, &scaleLock }, { &sigBox, 14 * b, &sigLock },
                                                 { &bpmSlider, 18 * b, &bpmLock }, { &progBox, 22 * b, &progLock }, { &noteLenBox, 20 * b, &noteLenLock } });
        section ("Performance", { { &chordBtn, 22 * b, nullptr, 1, true }, { &restartBtn, 22 * b }, { &chordTypeBox, 18 * b, &chordLock },
                                  { &strumTypeBox, 18 * b }, { &loopBtn, 10 * b }, { &singleBtn, 10 * b }, { &hostSyncBtn, 14 * b },
                                  { &strumKnob, 10 * b, nullptr, knobRows, true }, { &strumVaryKnob, 10 * b, nullptr, knobRows }, { &octaveKnob, 10 * b, nullptr, knobRows },
                                  { &soundBtn, 6 * b, nullptr, 1, true }, { &fxBtn, 6 * b }, { &panicBtn, 6 * b } });
        std::vector<FlowItem> io { { &importBtn, 16 * b, nullptr, 1, true }, { &exportMidiBtn, 12 * b }, { &exportMp3Btn, 10 * b }, { &exportWavBtn, 10 * b },
                                       { &exportBothBtn, 16 * b } };
       #if ! (JUCE_ANDROID || JUCE_IOS)
        io.push_back ({ &dragZone, 16 * b });
       #endif
        io.push_back ({ &themeBox, 18 * b, nullptr, 1, true });
       #if ARPV_HAS_AUDIO_SETTINGS
        io.push_back ({ &audioBtn, 18 * b });
       #endif
       #if ! (JUCE_ANDROID || JUCE_IOS)
        io.push_back ({ &layoutBtn, 18 * b });
       #endif
        section ("Import & export", io);
        return y + 6;
    }

    int layoutSeqTools (int width, bool apply)
    {
        const float bf = editor.getLnf().boost;
        const int b = juce::roundToInt (bf * 10), rowH = juce::roundToInt (40 * bf), gap = 8, title = juce::roundToInt (26 * bf);
        if (apply) seqTools.sections.clear();
        int y = 4;
        auto section = [&] (const juce::String& name, std::vector<FlowItem> items)
        {
            const int h = layoutFlow (juce::Rectangle<int> (12, y + title, width - 24, 100000), items, rowH, gap, apply);
            if (apply) seqTools.sections.push_back ({ { 4, y, width - 8, h + title + 12 }, name });
            y += h + title + 12 + gap;
        };
        section ("Edit the notes", { { &quantizeBtn, 13 * b, nullptr, 1, true }, { &humanizeBtn, 13 * b }, { &lengthsBtn, 12 * b },
                                     { &slideBtn, 10 * b }, { &scatterBtn, 12 * b }, { &inversionBtn, 13 * b } });
        section ("Move", { { &leftBtn, 6 * b, nullptr, 1, true }, { &rightBtn, 6 * b }, { &upBtn, 6 * b }, { &downBtn, 6 * b },
                           { &octUpBtn, 6 * b }, { &octDownBtn, 6 * b } });
        section ("Tools & selection", { { &toolSelect, 6 * b, nullptr, 1, true }, { &toolDraw, 6 * b }, { &toolPaint, 6 * b }, { &toolErase, 6 * b },
                                        { &selectAllBtn, 6 * b, nullptr, 1, true }, { &selectNoneBtn, 6 * b }, { &deleteBtn, 6 * b },
                                        { &dupBtn, 13 * b }, { &clearAllBtn, 10 * b } });
        section ("Bars, grid & recording", { { &barBtn, 12 * b, nullptr, 1, true }, { &snapBox, 12 * b }, { &fitBtn, 8 * b },
                                             { &recQuantize, 16 * b, nullptr, 1, true }, { &recLoopBtn, 13 * b }, { &overdubBtn, 13 * b },
                                             { &patternsBtn, 16 * b, nullptr, 1, true }, { &noteInfo, 16 * b } });
        return y + 4;
    }

    void resizedMobile()
    {
        if (getWidth() < 50 || getHeight() < 50) return;
        const float bf = editor.getLnf().boost;
        const int b = juce::roundToInt (bf * 10), gap = 6;
        auto r = getLocalBounds().reduced (6);

        // page buttons + transport across the top (wrapping onto a second row on a narrow screen)
        std::vector<FlowItem> top;
        for (int i = 0; i < numPages; ++i) top.push_back ({ &pageBtns[(size_t) i], i == 0 ? 100 : 80 });   // one row on a landscape phone
        top.push_back ({ &playBtn, 56 });
        top.push_back ({ &stopBtn, 56 });
        top.push_back ({ &recBtn, 56 });
        top.push_back ({ &meter, 12 });
        const int topH = layoutFlow (r, top, juce::roundToInt (36 * bf), gap, true);
        r.removeFromTop (topH + gap);
        statusLabel.setBounds (r.removeFromBottom (juce::roundToInt (22 * bf)));
        r.removeFromBottom (4);
        pageArea = r;

        const int sb = genView.getScrollBarThickness();
        for (auto* v : { &genView, &vstView, &synthView, &fxView, &mixerView, &batchView })
            v->setBounds (r);
        seqPage.setBounds (r);

        const int w = r.getWidth() - sb - 2;
        genPage.setSize (w, layoutGenPage (w, false));
        layoutGenPage (w, true);
        instPanel->setSize (w, juce::jmax (r.getHeight() - 4, instPanel->mobileHeight (w)));
        synthPanel->setSize (w, synthPanel->mobileHeight (w));
        fxPanel->setSize (w, fxPanel->mobileHeight (w));
        mixerPanel->setSize (w, mixerPanel->mobileHeight (w));
        batchPanel->setSize (w, juce::jmax (r.getHeight() - 4, batchPanel->mobileHeight (w)));

        // SEQ: piano roll (or the patterns) + keyboard, with the editing buttons beside it (landscape) or below it (portrait)
        auto a = seqPage.getLocalBounds();
        juce::Rectangle<int> tools;
        if (a.getWidth() > a.getHeight() * 6 / 5)
            tools = a.removeFromRight (juce::jlimit (300, 460, a.getWidth() * 38 / 100));
        else
            tools = a.removeFromBottom (a.getHeight() * 42 / 100);
        a.reduce (0, 0);
        tools.removeFromLeft (a.getRight() < tools.getX() + 1 ? gap : 0);
        seqToolsView.setBounds (tools.withTrimmedLeft (tools.getX() > a.getX() ? gap : 0).withTrimmedTop (tools.getY() > a.getY() ? gap : 0));
        const int tw = seqToolsView.getWidth() - sb - 2;
        seqTools.setSize (tw, layoutSeqTools (tw, false));
        layoutSeqTools (tw, true);
        auto kb = a.removeFromBottom (juce::jlimit (60, 120, a.getHeight() / 5));
        keyboard.setBounds (kb);
        keyboard.setKeyWidth (juce::jmax (22.0f, (float) kb.getWidth() / 22.0f));
        a.removeFromBottom (4);
        const bool showPatterns = patternsBtn.getToggleState();
        roll.setVisible (! showPatterns);
        patternView.setVisible (showPatterns);
        roll.setBounds (a);
        patternView.setBounds (a);
        const int pw = a.getWidth() - sb - 2;
        patternPanel->setSize (pw, juce::jmax (a.getHeight(), patternPanel->mobileHeight (pw)));
    }


    void paint (juce::Graphics& g) override
    {
        const auto& t = editor.getLnf().theme();
        g.fillAll (t.bg);
        // subtle starfield / vignette
        juce::Random r (1234);
        for (int i = 0; i < 90; ++i)
        {
            g.setColour (t.accent2.withAlpha (0.05f + r.nextFloat() * 0.12f));
            const float s = 1.0f + r.nextFloat() * 1.8f;
            g.fillEllipse (r.nextFloat() * getWidth(), r.nextFloat() * 70.0f, s, s);
        }
        if (mobile) return;
        drawSection (g, genArea, "Generator", t);
        drawSection (g, chordArea, "Performance", t);
        drawSection (g, toolArea, {}, t);

        // logo
        g.setFont (FantasyLookAndFeel::titleFont (26.0f));
        g.setGradientFill (juce::ColourGradient (t.accent2, (float) logoArea.getX(), 0, t.accent, (float) logoArea.getRight(), 0, false));
        g.drawText ("Arpventcha", logoArea, juce::Justification::centredLeft);
        g.setColour (t.textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText ("ambient fantasy arps & motifs", logoArea.translated (2, 20), juce::Justification::centredLeft);

        // name plate
        g.setColour (t.panel.withAlpha (0.85f));
        g.fillRoundedRectangle (nameLabel.getBounds().toFloat().expanded (4, 0), 10.0f);
        g.setColour (t.accent.withAlpha (0.6f));
        g.drawRoundedRectangle (nameLabel.getBounds().toFloat().expanded (4, 0), 10.0f, 1.3f);
    }

    void resized() override
    {
        if (mobile) { resizedMobile(); return; }
        auto r = getLocalBounds().reduced (8);

        // ---------------- top bar
        auto top = r.removeFromTop (54);
        logoArea = top.removeFromLeft (220);
        layoutBtn.setBounds (logoArea.removeFromRight (64).reduced (2, 12));
        auto right = top.removeFromRight (600);
        panicBtn.setBounds (right.removeFromRight (48).reduced (3, 8));
        maxBtn.setBounds (right.removeFromRight (48).reduced (3, 8));
        zoomBox.setBounds (right.removeFromRight (74).reduced (3, 12));
        themeBox.setBounds (right.removeFromRight (140).reduced (3, 12));
        presetsBtn.setBounds (right.removeFromRight (84).reduced (3, 10));
        templatesBtn.setBounds (right.removeFromRight (96).reduced (3, 10));
        right.removeFromRight (6);
        redoBtn.setBounds (right.removeFromRight (44).reduced (2, 7));
        undoBtn.setBounds (right.removeFromRight (44).reduced (2, 7));
        top.removeFromRight (8);
        // the instruments of the bass and counter parts
        counterInstBox.setBounds (top.removeFromRight (150).reduced (3, 12));
        bassInstBox.setBounds (top.removeFromRight (150).reduced (3, 12));
        top.removeFromRight (6);
        renameBtn.setBounds (top.removeFromRight (70).reduced (2, 12));
        nameLabel.setBounds (top.reduced (10, 4));
        r.removeFromTop (6);

        // ---------------- generator + performance row
        auto row = r.removeFromTop (124);
        chordArea = row.removeFromRight (540);
        row.removeFromRight (6);
        genArea = row;
        {
            auto a = genArea.reduced (10, 6).withTrimmedTop (14);
            auto combos = a.removeFromLeft (180);
            const int ch = combos.getHeight() / 3;
            auto c0 = combos.removeFromTop (ch);
            sectionLock.setBounds (c0.removeFromRight (22).reduced (0, 6));
            sectionBox.setBounds (c0.reduced (2, 4));
            auto c1 = combos.removeFromTop (ch);
            modeLock.setBounds (c1.removeFromRight (22).reduced (0, 6));
            modeBox.setBounds (c1.reduced (2, 4));
            styleLock.setBounds (combos.removeFromRight (22).reduced (0, 6));
            styleBox.setBounds (combos.reduced (2, 4));
            a.removeFromLeft (8);
            for (auto* k : { &density, &range, &rest, &speed, &length, &loopEnd })
                k->setBounds (a.removeFromLeft (76).reduced (2, 0));
            a.removeFromLeft (8);
            dice.setBounds (a.removeFromLeft (96));
            a.removeFromLeft (8);
            auto btns = a.removeFromLeft (130);
            newBtn.setBounds (btns.removeFromTop (btns.getHeight() / 2).reduced (2, 5));
            variationBtn.setBounds (btns.reduced (2, 5));
            a.removeFromLeft (10);
            auto inst = a.removeFromLeft (juce::jmax (100, a.getWidth() - 22));
            instLock.setBounds (inst.removeFromTop (24).removeFromLeft (24));
            instLabelArea = inst;
            meter.setBounds (a.removeFromRight (14).reduced (0, 6));
        }
        {
            auto a = chordArea.reduced (10, 6).withTrimmedTop (14);
            auto knobs = a.removeFromRight (234);
            for (auto* k : { &strumKnob, &strumVaryKnob, &octaveKnob })
                k->setBounds (knobs.removeFromLeft (78).reduced (2, 0));
            a.removeFromRight (6);
            const int rh = a.getHeight() / 3;
            auto r1 = a.removeFromTop (rh);
            chordBtn.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (2, 3));
            restartBtn.setBounds (r1.reduced (2, 3));
            auto r2 = a.removeFromTop (rh);
            strumTypeBox.setBounds (r2.removeFromRight (r2.getWidth() / 2).reduced (2, 4));
            chordLock.setBounds (r2.removeFromRight (22).reduced (0, 7));
            chordTypeBox.setBounds (r2.reduced (2, 4));
            auto r3 = a;
            hostSyncBtn.setBounds (r3.removeFromRight (r3.getWidth() * 2 / 5).reduced (2, 3));
            loopBtn.setBounds (r3.removeFromLeft (r3.getWidth() / 2).reduced (2, 3));
            singleBtn.setBounds (r3.reduced (2, 3));
        }
        r.removeFromTop (6);

        // ---------------- toolbar
        toolArea = r.removeFromTop (44);
        {
            auto a = toolArea.reduced (6, 6);
            auto put = [&a] (juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w).reduced (2, 0)); };
            auto gap = [&a] (int w) { a.removeFromLeft (w); };
            put (playBtn, 42); put (stopBtn, 42); put (recBtn, 42); gap (6);
            put (soundBtn, 42); put (fxBtn, 42); put (bassBtn, 50); put (counterBtn, 66); gap (10);
            put (quantizeBtn, 74); put (humanizeBtn, 80); put (lengthsBtn, 66); put (slideBtn, 52); put (scatterBtn, 64); put (inversionBtn, 74); gap (6);
            put (leftBtn, 32); put (rightBtn, 32); put (upBtn, 32); put (downBtn, 32); gap (4);
            put (octUpBtn, 34); put (octDownBtn, 34); gap (10);
            put (toolDraw, 38); put (toolPaint, 38); put (toolErase, 38); gap (6);
            put (toolSelect, 38); put (selectAllBtn, 38); put (selectNoneBtn, 38); put (deleteBtn, 38); put (dupBtn, 76); put (clearAllBtn, 58); gap (6);
            put (barBtn, 74); gap (4);
            put (snapBox, 74); put (fitBtn, 42);
        }
        r.removeFromTop (4);

        // ---------------- info strip
        {
            auto a = r.removeFromTop (30);
            noteInfo.setBounds (a.removeFromLeft (110));
            auto put = [&a] (juce::Component& c, int w) { c.setBounds (a.removeFromLeft (w).reduced (2, 2)); };
            put (keyBox, 62); put (keyLock, 22);
            put (scaleBox, 150); put (scaleLock, 22);
            put (sigBox, 70); put (sigLock, 22);
            put (bpmSlider, 118); put (bpmLock, 22);
            put (progBox, 150); put (progLock, 22);
            put (noteLenBox, 112); put (noteLenLock, 22);
            a.removeFromLeft (6);
            put (recQuantize, 92); put (recLoopBtn, 80); put (overdubBtn, 78);
            a.removeFromLeft (6);
            exportBothBtn.setBounds (a.removeFromRight (84).reduced (2, 1));
            exportWavBtn.setBounds (a.removeFromRight (50).reduced (2, 1));
            exportMp3Btn.setBounds (a.removeFromRight (50).reduced (2, 1));
            exportMidiBtn.setBounds (a.removeFromRight (50).reduced (2, 1));
            dragZone.setBounds (a.removeFromRight (88).reduced (2, 0));
            importBtn.setBounds (a.removeFromRight (juce::jmin (96, a.getWidth())).reduced (2, 1));
        }
        r.removeFromTop (4);

        // ---------------- bottom: keyboard + tabs, rest is the piano roll
        keyboard.setBounds (r.removeFromBottom (54));
        keyboard.setKeyWidth ((float) keyboard.getWidth() / 50.0f);
        r.removeFromBottom (4);
        tabs.setBounds (r.removeFromBottom (242));
        statusLabel.setBounds (tabs.getBounds().removeFromTop (30).withTrimmedLeft (480).reduced (6, 2));
        r.removeFromBottom (4);
        roll.setBounds (r);
    }

    void status (const juce::String& s) { statusLabel.setText (s, juce::dontSendNotification); }

    void syncFromProcessor()
    {
        syncing = true;
        const auto& c = proc.getClip();
        nameLabel.setText (c.name, juce::dontSendNotification);
        sectionBox.setSelectedId (proc.getGenSection() + 1, juce::dontSendNotification);
        modeBox.setSelectedId ((int) proc.getGenMode() + 1, juce::dontSendNotification);
        refreshStyles();
        keyBox.setSelectedId (c.key + 1, juce::dontSendNotification);
        scaleBox.setSelectedId (c.scaleIndex + 1, juce::dontSendNotification);
        int sigIdx = 0;
        for (int i = 0; i < (int) Theory::timeSigs().size(); ++i)
            if (Theory::timeSigs()[(size_t) i].num == c.sig.num && Theory::timeSigs()[(size_t) i].den == c.sig.den) sigIdx = i;
        sigBox.setSelectedId (sigIdx + 1, juce::dontSendNotification);
        bpmSlider.setValue (c.bpm, juce::dontSendNotification);
        progBox.setText (Theory::progressionToText (c.progression, c.scale()), juce::dontSendNotification);
        noteLenBox.setSelectedId (proc.getNoteLength() + 1, juce::dontSendNotification);
        barBtn.setButtonText (proc.getSelectedBar() >= 0 ? "Bar " + juce::String (proc.getSelectedBar() + 1) : juce::String ("Bar: All"));
        barBtn.setToggleState (proc.getSelectedBar() >= 0, juce::dontSendNotification);
        bassBtn.setToggleState (proc.isBassOn(), juce::dontSendNotification);
        bassBtn.setColour (juce::TextButton::buttonOnColourId, Themes::bassColour (editor.getLnf().theme()));
        counterBtn.setToggleState (proc.isCounterOn(), juce::dontSendNotification);
        counterBtn.setColour (juce::TextButton::buttonOnColourId, Themes::counterColour (editor.getLnf().theme()));
        syncPartBox (bassInstBox, ArpventchaProcessor::bassPart);
        syncPartBox (counterInstBox, ArpventchaProcessor::counterPart);
        undoBtn.setEnabled (proc.canUndo());
        redoBtn.setEnabled (proc.canRedo());
        recBtn.setToggleState (proc.recording.load(), juce::dontSendNotification);
        recLoopBtn.setToggleState (proc.recLoop, juce::dontSendNotification);
        overdubBtn.setToggleState (proc.recOverdub, juce::dontSendNotification);
        const bool loop = proc.apvts.getRawParameterValue (IDs::loop)->load() > 0.5f;
        loopBtn.setToggleState (loop, juce::dontSendNotification);
        singleBtn.setToggleState (! loop, juce::dontSendNotification);
        themeBox.setText (proc.themeName, juce::dontSendNotification);
        {
            const int z = (int) std::round (proc.uiScale * 100.0f);
            zoomBox.setSelectedId (z, juce::dontSendNotification);
            if (zoomBox.getSelectedId() != z) zoomBox.setText (juce::String (z) + "%", juce::dontSendNotification);
        }
        for (auto* l : { &modeLock, &styleLock, &chordLock, &keyLock, &scaleLock, &sigLock, &bpmLock, &progLock, &instLock })
            juce::ignoreUnused (l);
        density.lock.setToggleState (proc.isLocked ("density"), juce::dontSendNotification);
        range.lock.setToggleState (proc.isLocked ("range"), juce::dontSendNotification);
        speed.lock.setToggleState (proc.isLocked ("speed"), juce::dontSendNotification);
        length.lock.setToggleState (proc.isLocked ("length"), juce::dontSendNotification);
        rest.lock.setToggleState (proc.isLocked ("rest"), juce::dontSendNotification);
        sectionLock.setToggleState (proc.isLocked ("section"), juce::dontSendNotification);
        modeLock.setToggleState (proc.isLocked ("mode"), juce::dontSendNotification);
        styleLock.setToggleState (proc.isLocked ("style"), juce::dontSendNotification);
        chordLock.setToggleState (proc.isLocked ("chordType"), juce::dontSendNotification);
        keyLock.setToggleState (proc.isLocked ("key"), juce::dontSendNotification);
        scaleLock.setToggleState (proc.isLocked ("scale"), juce::dontSendNotification);
        sigLock.setToggleState (proc.isLocked ("sig"), juce::dontSendNotification);
        bpmLock.setToggleState (proc.isLocked ("bpm"), juce::dontSendNotification);
        progLock.setToggleState (proc.isLocked ("progression"), juce::dontSendNotification);
        noteLenLock.setToggleState (proc.isLocked ("noteLength"), juce::dontSendNotification);
        instLock.setToggleState (proc.isLocked ("instrument"), juce::dontSendNotification);
        syncing = false;

        const bool lengthChanged = std::abs (c.lengthBeats - lastLength) > 1.0e-6;
        lastLength = c.lengthBeats;
        roll.refreshFromProcessor();
        if (lengthChanged) roll.zoomToFit();
        repaint (instLabelArea);
        {
            const auto* h = proc.getHostedPlugin();
            instLabel.setText ("Instrument: " + (h != nullptr ? "VST3 " + h->getName() : proc.currentPresetName + "  (" + proc.currentPresetCategory + ")"),
                               juce::dontSendNotification);
        }
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
        if (k == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0)
            || k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0)) { proc.redo(); return true; }
        if (k == juce::KeyPress (juce::KeyPress::spaceKey))
        {
            playBtn.setToggleState (! playBtn.getToggleState(), juce::sendNotification);
            return true;
        }
        return false;
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (mobile) return;
        const auto& t = editor.getLnf().theme();
        auto a = instLabelArea;
        g.setColour (t.textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText ("INSTRUMENT", a.removeFromTop (16).translated (0, -22).withTrimmedLeft (28), juce::Justification::centredLeft);
        g.setColour (t.text);
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        const auto* h = proc.getHostedPlugin();
        g.drawFittedText (h != nullptr ? "VST3: " + h->getName() : proc.currentPresetName, a.removeFromTop (40), juce::Justification::topLeft, 2);
        g.setColour (t.textDim);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawFittedText (h != nullptr ? juce::String ("hosted instrument") : proc.currentPresetCategory, a.removeFromTop (28), juce::Justification::topLeft, 1);
    }

private:
    ArpventchaProcessor& proc;
    ArpventchaEditor& editor;
    juce::Random rng;
    bool syncing = false;
    double lastLength = -1;
    juce::Rectangle<int> logoArea, genArea, chordArea, toolArea, instLabelArea;

    juce::Label nameLabel;
    juce::TextButton renameBtn { "Rename" }, presetsBtn { "Presets" }, templatesBtn { "Templates" };
    juce::TextButton bassBtn { "Bass" }, counterBtn { "Counter" }, barBtn { "Bar: All" };
    juce::ComboBox bassInstBox, counterInstBox;   // the instruments of the bass and counter parts (built-in synth presets)

    void syncPartBox (juce::ComboBox& box, int part)
    {
        const auto names = ArpventchaProcessor::partPresetNames (part);
        if (box.getNumItems() != names.size()) { box.clear (juce::dontSendNotification); box.addItemList (names, 1); }
        const int i = names.indexOf (proc.getPartPreset (part));
        if (i >= 0) box.setSelectedId (i + 1, juce::dontSendNotification);
    }
    juce::ComboBox noteLenBox;
    LockButton noteLenLock;
    IconButton maxBtn { IconButton::Square, "Maximize" }, panicBtn { IconButton::Skull, "Panic", true };
    UndoRedoButton undoBtn { false, "Undo (Ctrl+Z)" }, redoBtn { true, "Redo (Ctrl+Y)" };
    juce::ComboBox themeBox, zoomBox;
    juce::TextButton exportMidiBtn { "MIDI" }, exportMp3Btn { "MP3" }, exportWavBtn { "WAV" }, exportBothBtn { "MP3+MIDI" };
    MidiDragZone dragZone;

    juce::ComboBox sectionBox, modeBox, styleBox, chordTypeBox;
    LockButton sectionLock, modeLock, styleLock, chordLock, instLock;
    LabeledKnob density, range, speed, length, rest, loopEnd, strumKnob, strumVaryKnob, octaveKnob;
    ParamToggle restartBtn;
    juce::ComboBox strumTypeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> strumTypeAtt;
    juce::TextButton clearAllBtn { "Clear" }, importBtn { "Import MIDI" }, recLoopBtn { "LOOP REC" }, overdubBtn { "OVERDUB" };
    DiceButton dice;
    juce::TextButton newBtn { "New Arp / Motif" }, variationBtn { "Variation" };
    ParamToggle fxBtn, chordBtn, hostSyncBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> chordTypeAtt;
    juce::TextButton loopBtn { "LOOP" }, singleBtn { "SINGLE" };
    LevelMeter meter;

    IconButton playBtn { IconButton::Play, "Play" }, stopBtn { IconButton::Stop, "Stop" }, recBtn { IconButton::Record, "Record" },
               soundBtn { IconButton::Speaker, "Sound" };
    IconButton octUpBtn { IconButton::FatUp, "Transpose octave up (selected notes, or all)" },
               octDownBtn { IconButton::FatDown, "Transpose octave down (selected notes, or all)" };
    juce::TextButton quantizeBtn { "Quantize" }, humanizeBtn { "Humanize" }, lengthsBtn { "Lengths" }, slideBtn { "Slide" }, scatterBtn { "Scatter" }, inversionBtn { "Inversion" };
    ArrowButton leftBtn { ArrowButton::Left, "Move notes left one grid step" }, rightBtn { ArrowButton::Right, "Move notes right one grid step" },
                upBtn { ArrowButton::Up, "Move notes up one scale step" }, downBtn { ArrowButton::Down, "Move notes down one scale step" };
    IconButton toolSelect { IconButton::Pointer, "Select (pointer)" };
    IconButton toolDraw { IconButton::Pencil, "Draw" }, toolPaint { IconButton::Brush, "Paint" }, toolErase { IconButton::Eraser, "Erase" };
    IconButton selectAllBtn { IconButton::SelectAll, "Select All" }, selectNoneBtn { IconButton::Cancel, "None (deselect)" };
    juce::TextButton dupBtn { "Duplicate" }, fitBtn { "Fit" };
    IconButton deleteBtn { IconButton::Trash, "Delete" };
    juce::ComboBox snapBox;
    std::array<double, 7> snapValues {};

    juce::Label noteInfo { {}, "Note: -" }, statusLabel;
    juce::ComboBox keyBox, scaleBox, sigBox, progBox;
    juce::Slider bpmSlider;
    LockButton keyLock, scaleLock, sigLock, bpmLock, progLock;
    juce::TextButton recQuantize { "Rec Quantize" };

    PianoRoll roll;
    juce::TabbedComponent tabs;
    std::unique_ptr<SynthPanel> synthPanel;
    std::unique_ptr<FxPanel> fxPanel;
    std::unique_ptr<MixerPanel> mixerPanel;
    std::unique_ptr<PatternPanel> patternPanel;
    std::unique_ptr<InstrumentPanel> instPanel;
    std::unique_ptr<BatchPanel> batchPanel;

    // mobile layout
    static constexpr int numPages = 7;
    bool mobile = false;
    int page = 0;
    std::array<juce::TextButton, numPages> pageBtns;
    juce::TextButton layoutBtn { "Mobile" }, patternsBtn { "Patterns" }, audioBtn { "Audio / MIDI Settings" };
    juce::Label instLabel;
    MobilePage genPage, seqTools;
    juce::Component seqPage;
    MobileViewport genView, seqToolsView, vstView, synthView, fxView, mixerView, batchView, patternView;
    juce::Rectangle<int> pageArea;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;

    void setParam (const juce::String& id, float v)
    {
        if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    }

    void refreshStyles()
    {
        styleBox.clear (juce::dontSendNotification);
        styleBox.addItemList (Generator::stylesFor (proc.getGenMode()), 1);
        styleBox.setSelectedId (proc.getGenStyle() + 1, juce::dontSendNotification);
        const auto d = ExtraModes::describe (proc.getGenMode(), proc.getGenStyle());
        const bool moods = proc.getGenMode() == GenMode::Theme || proc.getGenMode() == GenMode::Song;
        styleBox.setTooltip (moods
                                 ? "Mood: " + d + "\nPicking a mood also sets its scale, tempo and progression (unless locked)"
                                   + (proc.getGenMode() == GenMode::Song ? "\nSong form: " + Song::describe (Song::formFor (proc.getSeed())) : juce::String())
                                 : d.isNotEmpty() ? d : juce::String ("Style of the arpeggio / motif"));
    }

    juce::String describeStyle() const
    {
        const auto d = ExtraModes::describe (proc.getGenMode(), proc.getGenStyle());
        if (d.isEmpty()) return {};
        if (proc.getGenMode() != GenMode::Theme && proc.getGenMode() != GenMode::Song) return " - " + d;
        if (proc.getGenMode() == GenMode::Song)
            return " - " + Song::formNames()[Song::formFor (proc.getSeed())] + " - " + d;
        const auto& c = proc.getClip();
        return " - " + d + " (" + Theory::scales()[(size_t) c.scaleIndex].name + ", " + juce::String ((int) c.bpm) + " BPM)";
    }

    void applyMove (std::function<void (Clip&)> fn) { proc.applyTransform (fn); }   // the selected bar only, or all

    void changeListenerCallback (juce::ChangeBroadcaster*) override { syncFromProcessor(); }

    void timerCallback() override
    {
        roll.tick();
        meter.level = proc.getOutputLevel();
        meter.repaint();
        const bool audible = proc.playing.load() || proc.hostDriving.load();
        if (playBtn.getToggleState() != audible) playBtn.setToggleState (audible, juce::dontSendNotification);
        if (recBtn.getToggleState() != proc.recording.load()) recBtn.setToggleState (proc.recording.load(), juce::dontSendNotification);
    }

    juce::File exportFolder() const { return ClipIO::userSubDir ("Exports"); }

    static bool isMidiFile (const juce::String& path)
    {
        return path.endsWithIgnoreCase (".mid") || path.endsWithIgnoreCase (".midi");
    }

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (auto& f : files) if (isMidiFile (f)) return true;
        return false;
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        for (auto& f : files)
            if (isMidiFile (f)) { importMidiFile (juce::File (f)); return; }
    }

    void importMidiFile (const juce::File& f)
    {
        juce::String err;
        if (proc.importMidi (f, err)) { status ("Imported " + f.getFileName() + " (Undo to revert)"); roll.zoomToFit(); }
        else status (err);
    }

    void importMidiDialog()
    {
        SaveFolder::openFile (chooser, this, mobile, "Import MIDI", exportFolder(), "*.mid;*.midi",
            [this] (const juce::File& f, const juce::String& name)
            {
                juce::String err;
                if (proc.importMidi (f, err)) { status ("Imported " + name + " (Undo to revert)"); roll.zoomToFit(); }
                else status (err);
            });
    }

    /** Saving stops the music first (and rendering an MP3 / WAV needs the instrument to itself). */
    void stopForSave()
    {
        if (proc.recording.load()) proc.setRecording (false);
        proc.setPlaying (false);
        proc.panic();
        playBtn.setToggleState (false, juce::dontSendNotification);
        recBtn.setToggleState (false, juce::dontSendNotification);
    }

    // MIDI, MP3 and WAV export: Save As with the automatic name "Key Scale BPM - Name" filled in
    // (plus "... Bass.mid", "... Counter.mid" and "... All Parts.mid" next to it when those parts exist).
    // The files are written on a background thread while the save panel shows a progress bar, so the
    // write functions only use the processor and a copy of the clip.
    static juce::Array<juce::File> midiFilesWritten (const juce::File& f)
    {
        juce::Array<juce::File> out;
        for (auto& x : { f, ClipIO::bassFileFor (f), ClipIO::counterFileFor (f), ClipIO::allPartsFileFor (f) })
            if (x.existsAsFile()) out.add (x);
        return out;
    }

    std::function<void (const juce::String&)> statusReporter()
    {
        juce::Component::SafePointer<MainView> safe (this);
        return [safe] (const juce::String& msg) { if (safe != nullptr) safe->status (msg); };
    }

    void exportMidi()
    {
        stopForSave();
        SaveFolder::saveAs (chooser, this, mobile, "Save MIDI",
            ClipIO::safeFileName (proc.exportBaseName()) + ".mid",
            [pp = &proc, c = proc.getClip()] (const juce::File& f) -> juce::Array<juce::File>
            {
                if (! pp->exportClipMidi (c, f)) return {};
                return midiFilesWritten (f);
            },
            statusReporter());
    }

    void exportAudio (const juce::String& ext)
    {
        stopForSave();
        const bool loop = proc.apvts.getRawParameterValue (IDs::loop)->load() > 0.5f;
        status ("Choose where to save the " + ext.toUpperCase() + "...");
        SaveFolder::saveAs (chooser, this, mobile, "Save " + ext.toUpperCase(),
            ClipIO::safeFileName (proc.exportBaseName()) + "." + ext,
            [pp = &proc, c = proc.getClip(), loop] (const juce::File& f) -> juce::Array<juce::File>
            {
                if (! pp->exportClipAudio (c, f, loop ? 2 : 1, 5.0)) return {};
                return { f };
            },
            statusReporter());
    }

    /** MP3 + MIDI: one Save As, both files (and the part MIDI files) with the same name. */
    void exportMp3AndMidi()
    {
        stopForSave();
        const bool loop = proc.apvts.getRawParameterValue (IDs::loop)->load() > 0.5f;
        SaveFolder::saveAs (chooser, this, mobile, "Save MP3 + MIDI",
            ClipIO::safeFileName (proc.exportBaseName()) + ".mp3",
            [pp = &proc, c = proc.getClip(), loop] (const juce::File& f) -> juce::Array<juce::File>
            {
                const auto mid = f.withFileExtension (".mid");
                juce::Array<juce::File> out;
                if (pp->exportClipMidi (c, mid)) out.addArray (midiFilesWritten (mid));
                if (pp->exportClipAudio (c, f, loop ? 2 : 1, 5.0)) out.insert (0, f);
                return out;
            },
            statusReporter());
    }

    void showBarMenu()
    {
        juce::PopupMenu m;
        const int sel = proc.getSelectedBar();
        m.addItem (1, "All bars", true, sel < 0);
        m.addSeparator();
        for (int b = 0; b < proc.getClip().numBars(); ++b)
            m.addItem (100 + b, "Bar " + juce::String (b + 1) + "  (" + Theory::diatonicChordName (proc.getClip().key, proc.getClip().scale(),
                                                                                                     proc.getClip().degreeAtBeat (b * proc.getClip().beatsPerBar() + 0.001)) + ")",
                       true, sel == b);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&barBtn), [this] (int r)
        {
            if (r == 0) return;
            proc.setSelectedBar (r == 1 ? -1 : r - 100);
            status (proc.getSelectedBar() >= 0 ? "Bar " + juce::String (proc.getSelectedBar() + 1) + " selected: dice, knobs and buttons change only this bar"
                                               : juce::String ("All bars"));
        });
    }

    void showTemplatesMenu()
    {
        const auto dir = ArpventchaProcessor::generatorTemplateDir();
        const auto ext = ArpventchaProcessor::generatorTemplateExt();
        juce::PopupMenu m;
        m.addItem (1, "Save generator template...");
        m.addItem (2, "Load template file...");
        m.addItem (3, "Open template folder");
        juce::PopupMenu list;
        auto files = dir.findChildFiles (juce::File::findFiles, false, "*" + ext);
        files.sort();
        for (int i = 0; i < files.size(); ++i) list.addItem (100 + i, files[i].getFileNameWithoutExtension());
        m.addSeparator();
        m.addSubMenu ("Load template", list, files.size() > 0);
        auto loaded = [this] (const juce::File& f)
        {
            if (proc.loadGeneratorTemplate (f)) { syncFromProcessor(); status ("Loaded template " + f.getFileNameWithoutExtension() + " (Undo restores the clip)"); }
            else status ("Could not load " + f.getFileName());
        };
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&templatesBtn), [this, files, dir, ext, loaded] (int r)
        {
            if (r == 1)
            {
                chooser = std::make_unique<juce::FileChooser> ("Save generator template",
                    dir.getChildFile (ClipIO::safeFileName (proc.getClip().name) + " Template" + ext), "*" + ext);
                chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                    [this, ext] (const juce::FileChooser& fc)
                    {
                        auto f = fc.getResult();
                        if (f == juce::File()) return;
                        f = f.withFileExtension (ext);
                        status (proc.saveGeneratorTemplate (f) ? "Saved template " + f.getFileNameWithoutExtension() + " (settings + locks)"
                                                               : juce::String ("Template save failed"));
                    });
            }
            else if (r == 2)
            {
                chooser = std::make_unique<juce::FileChooser> ("Load generator template", dir, "*" + ext);
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [loaded] (const juce::FileChooser& fc) { auto f = fc.getResult(); if (f.existsAsFile()) loaded (f); });
            }
            else if (r == 3) dir.revealToUser();
            else if (r >= 100 && r - 100 < files.size()) loaded (files[r - 100]);
        });
    }

    void showPresetsMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Save preset as \"" + proc.getClip().name + "\"");
        m.addItem (2, "Save preset as...");
        m.addItem (3, "Load preset file...");
        m.addItem (4, "Open preset folder");
        juce::PopupMenu list;
        auto files = ArpventchaProcessor::presetDir().findChildFiles (juce::File::findFiles, false, "*.arpv");
        files.sort();
        for (int i = 0; i < files.size(); ++i) list.addItem (100 + i, files[i].getFileNameWithoutExtension());
        m.addSeparator();
        m.addSubMenu ("Load saved preset", list, files.size() > 0);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetsBtn), [this, files] (int r)
        {
            if (r == 1)
            {
                auto f = ArpventchaProcessor::presetDir().getChildFile (ClipIO::safeFileName (proc.getClip().name) + ".arpv");
                status (proc.savePreset (f) ? "Saved preset " + f.getFileName() : "Preset save failed");
            }
            else if (r == 2)
            {
                chooser = std::make_unique<juce::FileChooser> ("Save preset",
                    ArpventchaProcessor::presetDir().getChildFile (ClipIO::safeFileName (proc.getClip().name) + ".arpv"), "*.arpv");
                chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                    [this] (const juce::FileChooser& fc)
                    {
                        auto f = fc.getResult();
                        if (f != juce::File()) status (proc.savePreset (f.withFileExtension ("arpv")) ? "Saved preset" : "Preset save failed");
                    });
            }
            else if (r == 3)
            {
                chooser = std::make_unique<juce::FileChooser> ("Load preset", ArpventchaProcessor::presetDir(), "*.arpv");
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [this] (const juce::FileChooser& fc)
                    {
                        auto f = fc.getResult();
                        if (f.existsAsFile()) { proc.loadPreset (f); editor.applyTheme (proc.themeName); status ("Loaded preset " + f.getFileName()); }
                    });
            }
            else if (r == 4) ArpventchaProcessor::presetDir().revealToUser();
            else if (r >= 100 && r - 100 < files.size())
            {
                proc.loadPreset (files[r - 100]);
                editor.applyTheme (proc.themeName);
                status ("Loaded preset " + files[r - 100].getFileNameWithoutExtension());
            }
        });
    }
};

//==============================================================================
ArpventchaEditor::ArpventchaEditor (ArpventchaProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    lnf.setTheme (Themes::byName (proc.themeName));
    setLookAndFeel (&lnf);
   #if JUCE_ANDROID || JUCE_IOS
    proc.mobileLayout = true;    // phones and tablets always use the mobile layout
   #endif
    lnf.boost = proc.mobileLayout ? 1.5f : 1.0f;
    view = std::make_unique<MainView> (proc, *this);
    view->setBounds (0, 0, baseW, baseH);
    addAndMakeVisible (*view);

   #if JUCE_ANDROID || JUCE_IOS
    setResizable (true, false);    // the app fills the screen: no resize corner
   #else
    setResizable (true, true);
   #endif
    applySizeLimits();

    float s = proc.uiScale;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = d->userArea;
        if (area.getWidth() > 400 && area.getHeight() > 300)
            s = juce::jmin (s, (float) (area.getWidth() - 40) / baseW, (float) (area.getHeight() - 80) / baseH);
    }
    s = juce::jlimit (0.4f, 3.0f, s);
   #if JUCE_ANDROID || JUCE_IOS
    constexpr bool onPhone = true;
   #else
    constexpr bool onPhone = false;
   #endif
    if (proc.mobileLayout && ! onPhone)
        setSize (juce::roundToInt (mobileLandscapeW * juce::jmin (s, 1.0f)), juce::roundToInt (600 * juce::jmin (s, 1.0f)));   // a phone-shaped window
    else
        setSize ((int) (baseW * s), (int) (baseH * s));
    {
        // snapshot hook for the README: ARPV_MOBILE=WxH lays out the mobile view at that size
        const auto mob = juce::SystemStats::getEnvironmentVariable ("ARPV_MOBILE", {});
        if (mob.containsChar ('x'))
        {
            setMobileLayout (true);
            setSize (mob.upToFirstOccurrenceOf ("x", false, false).getIntValue(), mob.fromFirstOccurrenceOf ("x", false, false).getIntValue());
        }
    }
    view->firstLayoutDone();

    // Developer hook used to produce the README screenshots: ARPV_SNAPSHOT=out.png [ARPV_THEME=name] [ARPV_TAB=n] [ARPV_SONG=1] [ARPV_BASS=1] [ARPV_BAR=n] [ARPV_MOOD=n]
    const auto snap = juce::SystemStats::getEnvironmentVariable ("ARPV_SNAPSHOT", {});
    if (snap.isNotEmpty())
    {
        const auto themeEnv = juce::SystemStats::getEnvironmentVariable ("ARPV_THEME", {});
        if (themeEnv.isNotEmpty()) applyTheme (themeEnv);
        view->selectTab (juce::SystemStats::getEnvironmentVariable ("ARPV_TAB", "0").getIntValue());
        if (juce::SystemStats::getEnvironmentVariable ("ARPV_SONG", {}).isNotEmpty())
        {
            // fill the pattern chain with a small song built from sections
            for (auto sec : { Section::Intro, Section::Verse, Section::Chorus, Section::Ending })
            {
                proc.setGenSection ((int) sec);
                proc.generateNew (false);
                proc.addSequencerToChain();
            }
            proc.chain[1].repeats = proc.chain[2].repeats = 2;
            proc.sendChangeMessage();
        }
        if (juce::SystemStats::getEnvironmentVariable ("ARPV_BASS", {}).isNotEmpty()) { proc.setBassOn (true); view->firstLayoutDone(); }
        const int modeEnv = juce::SystemStats::getEnvironmentVariable ("ARPV_GENMODE", "0").getIntValue();   // 1 = Arp ... 6 = Song
        if (modeEnv > 0)
        {
            proc.setGenMode (genModeFromInt (modeEnv - 1));
            proc.setGenStyle (0);
            proc.generateNew (false);
            view->syncFromProcessor();
            view->firstLayoutDone();
        }
        const int moodEnv = juce::SystemStats::getEnvironmentVariable ("ARPV_MOOD", "0").getIntValue();   // 1 = first mood
        if (moodEnv > 0) { proc.pickMood (moodEnv - 1); view->syncFromProcessor(); }
        const int barEnv = juce::SystemStats::getEnvironmentVariable ("ARPV_BAR", "0").getIntValue();
        if (barEnv > 0) { proc.setSelectedBar (barEnv - 1); proc.rollDice(); }
        const auto dialogEnv = juce::SystemStats::getEnvironmentVariable ("ARPV_DIALOG", {});
        if (dialogEnv.startsWith ("save"))
            juce::Timer::callAfterDelay (1200, [this, mp3 = dialogEnv.contains ("mp3")] { view->testSaveDialog (mp3); });
        if (dialogEnv.endsWith ("go"))   // press Save in the panel (self-test of the export)
            juce::Timer::callAfterDelay (1800, [this]
            {
                if (auto* panel = view->getChildComponent (view->getNumChildComponents() - 1))
                    panel->keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
            });
        juce::Timer::callAfterDelay (juce::jmax (2500, juce::SystemStats::getEnvironmentVariable ("ARPV_SNAPDELAY", "0").getIntValue()), [this, snap]
        {
            const bool mob = view->isMobile();
            if (! mob) proc.uiScale = 1.0f;          // the view is captured at 100 %
            view->syncFromProcessor();
            auto img = mob ? createComponentSnapshot (getLocalBounds(), true, 2.0f)       // the phone-sized editor, sharp
                           : view->createComponentSnapshot (view->getLocalBounds(), true, 1.0f);
            juce::File f (snap);
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat png;
            png.writeImageToStream (img, os);
            os.flush();
            juce::JUCEApplicationBase::quit();
        });
    }
}

ArpventchaEditor::~ArpventchaEditor()
{
    view.reset();
    setLookAndFeel (nullptr);
}

void ArpventchaEditor::paint (juce::Graphics& g) { g.fillAll (lnf.theme().bg); }

void ArpventchaEditor::resized()
{
    if (view->isMobile())
    {
        // lay the view out at a fixed design width and scale it to fill the screen: big controls on any phone
        const float w = (float) juce::jmax (1, getWidth()), h = (float) juce::jmax (1, getHeight());
        const float designW = (float) (w >= h ? mobileLandscapeW : mobilePortraitW);
        const float s = juce::jmax (0.2f, w / designW);
        view->setTransform (juce::AffineTransform::scale (s));
        view->setBounds (0, 0, juce::roundToInt (designW), juce::roundToInt (h / s));
        return;
    }
    // Uniform scale; if a host/window forces a different aspect, centre the view.
    view->setBounds (0, 0, baseW, baseH);
    const float s = juce::jmin ((float) getWidth() / (float) baseW, (float) getHeight() / (float) baseH);
    const float ox = ((float) getWidth() - baseW * s) * 0.5f;
    const float oy = ((float) getHeight() - baseH * s) * 0.5f;
    view->setTransform (juce::AffineTransform::scale (s).translated (ox, oy));
    proc.uiScale = s;
}

void ArpventchaEditor::applySizeLimits()
{
    if (proc.mobileLayout)
    {
        getConstrainer()->setFixedAspectRatio (0.0);
        setResizeLimits (240, 240, 8000, 8000);
    }
    else
    {
        setResizeLimits (baseW / 3, baseH / 3, baseW * 3, baseH * 3);
        getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    }
}

bool ArpventchaEditor::isMobileLayout() const { return view != nullptr && view->isMobile(); }

void ArpventchaEditor::setMobileLayout (bool m)
{
   #if JUCE_ANDROID || JUCE_IOS
    m = true;
   #endif
    proc.mobileLayout = m;
    applySizeLimits();
    view->setMobile (m);
    if (m)
    {
        if (getWidth() > getHeight() * 2 || getWidth() > 1400)
            setSize (mobileLandscapeW, 600);
    }
    else
        setScale (juce::jmax (0.5f, proc.uiScale > 0.0f ? juce::jmin (proc.uiScale, 1.0f) : 0.8f));
    resized();
}

void ArpventchaEditor::setScale (float s)
{
    s = juce::jlimit (0.3f, 3.0f, s);
    setSize ((int) std::round (baseW * s), (int) std::round (baseH * s));
}

void ArpventchaEditor::applyTheme (const juce::String& name)
{
    lnf.setTheme (Themes::byName (name));
    proc.themeName = lnf.theme().name;
    sendLookAndFeelChange();
    if (view != nullptr) view->syncFromProcessor();
    repaint();
}

void ArpventchaEditor::toggleMaximize()
{
    // Standalone: maximize the host window; plugin: grow the editor to the display.
    if (auto* dw = findParentComponentOfClass<juce::DocumentWindow>())
        if (proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
        {
            dw->setFullScreen (! dw->isFullScreen());
            return;
        }

    if (! maximized)
    {
        restoreScale = (float) getWidth() / baseW;
        auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
        if (d == nullptr) return;
        const auto area = d->userArea;
        setScale (juce::jmin ((float) (area.getWidth() - 20) / baseW, (float) (area.getHeight() - 60) / baseH));
        maximized = true;
    }
    else
    {
        setScale (restoreScale);
        maximized = false;
    }
}
