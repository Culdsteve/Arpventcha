#include "PluginEditor.h"
#include "Atmosphere.h"

using namespace arp;
using namespace arp::dungeon;

namespace
{
const juce::Colour bg (0xff120f0c), panel (0xff1e1915), panel2 (0xff2a231d), line (0xff43382c),
                   amber (0xffd9932e), teal (0xff5fe0c7), text (0xfff2e8d8), dim (0xffa89880),
                   washCol (0xff5fe0c7), arpsCol (0xfff2c35b), padCol (0xff9b7be0);

const char* synthDescriptions[] = {
    "Hybrid: detuned oscillators, FM bells, plucked strings and a formant choir.",
    "Granular: every note a cloud of tiny detuned grains, some an octave or a twelfth up.",
    "Analog: drifting oscillators, gentle saturation and a warm resonant ladder filter.",
    "Additive: up to a hundred sine partials, each shaped by the filter and a moving phaser.",
    "FM: operators modulating each other, the classic digital keyboard and sound-card sound.",
    "Wavetable: morphing wavetables scanned by the filter envelope and LFO.",
    "Phase distortion: a cosine with a bent phase, bending from sine to saw, square and resonant tones.",
};
} // namespace

// ============================================================================ roll
void DungeonRoll::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff16120e));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (line);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    const auto& c = proc.core.clip;
    const auto& s = proc.core.s;
    const double beats = juce::jmax (1.0, c.lengthBeats);
    const float top = 20.0f, w = r.getWidth(), h = r.getHeight();
    const float ppb = (float) (w / beats);
    int lo = 127, hi = 0;
    for (auto* v : { &c.notes, &c.counter, &c.bass }) for (auto& n : *v) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
    if (lo > hi) { lo = 48; hi = 72; }
    lo -= 1; hi += 1;
    const float rowH = (h - top - 4.0f) / (float) (hi - lo + 1);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (int p = lo; p <= hi; ++p)
        if (juce::MidiMessage::isMidiNoteBlack (p)) g.fillRect (0.0f, top + (float) (hi - p) * rowH, w, rowH);
    const int bars = c.numBars();
    g.setFont (juce::FontOptions (11.0f));
    for (int b = 0; b <= bars; ++b)
    {
        const float x = (float) (b * c.beatsPerBar()) * ppb;
        g.setColour (line);
        g.fillRect (x, 0.0f, 1.0f, h);
        if (b < bars && c.beatsPerBar() * ppb > 26.0f)
        {
            g.setColour (dim);
            g.drawText (Theory::diatonicChordName (c.key, c.scale(), c.degreeAtBeat (b * c.beatsPerBar() + 1.0e-3)),
                        juce::Rectangle<float> (x + 4.0f, 2.0f, 60.0f, top - 4.0f), juce::Justification::centredLeft);
        }
    }
    auto drawNotes = [&] (const std::vector<Note>& notes, juce::Colour col, bool on)
    {
        for (auto& n : notes)
        {
            g.setColour (col.withAlpha ((0.35f + 0.6f * n.velocity) * (on ? 1.0f : 0.2f)));
            g.fillRoundedRectangle ((float) n.start * ppb + 0.5f, top + (float) (hi - n.pitch) * rowH + 0.5f,
                                    juce::jmax (2.0f, (float) n.length * ppb - 1.0f), juce::jmax (2.0f, rowH - 1.0f), 1.5f);
        }
    };
    drawNotes (c.bass, padCol, s.padOn);
    drawNotes (c.notes, washCol, s.washOn);
    drawNotes (c.counter, arpsCol, s.arpsOn);
    if (proc.isSounding())
    {
        g.setColour (juce::Colour (0xffff8a3d));
        g.fillRect ((float) proc.loopPosition() * w - 1.0f, 0.0f, 2.0f, h);
    }
    if (proc.isRendering())
    {
        g.setColour (teal.withAlpha (0.8f));
        g.drawText ("conjuring the loop...", getLocalBounds().reduced (8, 4), juce::Justification::topRight);
    }
}

// ============================================================================ drag zone
void MidiDragZone::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (panel2);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (amber.withAlpha (0.7f));
    const float dash[] = { 5.0f, 4.0f };
    juce::Path p; p.addRoundedRectangle (r, 8.0f);
    juce::Path d; juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2);
    g.fillPath (d);
    g.setColour (text);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Drag MIDI into your DAW", getLocalBounds(), juce::Justification::centred);
}

void MidiDragZone::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Magic Dungeon Drag");
    dir.deleteRecursively();
    dir.createDirectory();
    auto files = proc.core.writeMidi (dir);
    if (files.isEmpty()) return;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ files[0].getFullPathName() }, false, this);
}

// ============================================================================ editor
MagicDungeonEditor::MagicDungeonEditor (MagicDungeonProcessor& p)
    : AudioProcessorEditor (&p), proc (p), core (p.core), roll (p), dragZone (p)
{
    laf.setColourScheme ({ panel, bg, panel2, line, text, amber, juce::Colour (0xff1a1006), panel2, text });
    laf.setColour (juce::ComboBox::backgroundColourId, panel2);
    laf.setColour (juce::ComboBox::outlineColourId, line);
    laf.setColour (juce::PopupMenu::backgroundColourId, panel);
    laf.setColour (juce::PopupMenu::highlightedBackgroundColourId, amber.withAlpha (0.4f));
    laf.setColour (juce::TextButton::buttonColourId, panel2);
    laf.setColour (juce::TextButton::buttonOnColourId, amber);
    laf.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a1006));
    laf.setColour (juce::Slider::thumbColourId, amber);
    laf.setColour (juce::Slider::trackColourId, amber.withAlpha (0.6f));
    laf.setColour (juce::Slider::backgroundColourId, panel2);
    laf.setColour (juce::ToggleButton::tickColourId, amber);
    laf.setColour (juce::TextEditor::backgroundColourId, panel2);
    laf.setColour (juce::TextEditor::outlineColourId, line);
    setLookAndFeel (&laf);

    auto label = [this] (juce::Label& l, float size, juce::Colour col, juce::Justification j)
    {
        l.setFont (juce::FontOptions (size));
        l.setColour (juce::Label::textColourId, col);
        l.setJustificationType (j);
        addAndMakeVisible (l);
    };
    label (title, 13.0f, amber, juce::Justification::centred);
    title.setText ("M A G I C   D U N G E O N", juce::dontSendNotification);
    label (nameLabel, 22.0f, text, juce::Justification::centred);
    nameLabel.setEditable (false, true, false);
    nameLabel.setTooltip ("Double-click to rename");
    nameLabel.onTextChange = [this] { core.rename (nameLabel.getText()); refresh(); };
    label (info, 14.0f, dim, juce::Justification::centred);
    label (status, 13.0f, teal, juce::Justification::centred);
    label (desc, 13.0f, dim, juce::Justification::topLeft);
    label (synthDesc, 12.0f, dim, juce::Justification::topLeft);
    addAndMakeVisible (roll);
    addAndMakeVisible (dragZone);

    for (auto* b : { &playBtn, &diceBtn, &newBtn, &varyBtn, &undoBtn, &redoBtn, &importBtn, &midiBtn, &mp3Btn, &wavBtn, &bothBtn, &atmosBtn, &ideaBtn, &soundsBtn })
        addAndMakeVisible (b);
    playBtn.setClickingTogglesState (true);
    playBtn.setTooltip ("Play the loop (the host's transport plays it too)");
    playBtn.onClick = [this] { proc.setPreview (playBtn.getToggleState()); playBtn.setButtonText (playBtn.getToggleState() ? "Stop" : "Play"); };
    diceBtn.onClick = [this] { core.dice(); proc.changed(); refresh(); };
    newBtn.onClick = [this] { core.newIdea(); proc.changed(); refresh(); };
    varyBtn.onClick = [this] { core.s.seed = juce::Random::getSystemRandom().nextInt (0x7fffffff); core.reshape(); proc.changed(); refresh(); };
    undoBtn.onClick = [this] { if (core.undo()) { proc.changed(); refresh(); } };
    redoBtn.onClick = [this] { if (core.redo()) { proc.changed(); refresh(); } };

    // ---- scene
    juce::StringArray names;
    for (auto& s : scenes()) names.add (s.name);
    scene.addItemList (names, 1);
    scene.onChange = [this] { core.setScene (scene.getSelectedId() - 1); proc.changed(); refresh(); };
    for (int i = 0; i < (int) progressions().size(); ++i)
        progPick.addItem (juce::String (progressions()[(size_t) i].text) + (progressions()[(size_t) i].pause ? "  (pauses)" : ""), i + 1);
    progPick.onChange = [this]
    {
        const int i = progPick.getSelectedId() - 1;
        if (i < 0) return;
        core.s.progression = progressions()[(size_t) i].text;
        if (progressions()[(size_t) i].pause) core.s.pause = juce::jmax (0.5f, core.s.pause);
        apply (true);
    };
    prog.setTooltip ("Scale degrees, e.g. 1, 2, 3, 4, 1, 5 (or roman numerals). Press Enter.");
    prog.onReturnKey = [this] { core.s.progression = prog.getText(); apply (true); };
    prog.onFocusLost = prog.onReturnKey;
    chordBars.addItem ("1 bar each", 1);
    chordBars.addItem ("2 bars each", 2);
    chordBars.onChange = [this] { core.s.chordBars = chordBars.getSelectedId(); apply (true); };
    arpStyle.addItemList (arpStyleNames(), 1);
    arpStyle.onChange = [this] { core.s.arpStyle = arpStyle.getSelectedId() - 1; apply (true); };
    setupSlider (pause, 0, 1.5, 0.05);
    setupSlider (wash, 0, 1, 0.01);
    setupSlider (noteLength, 0, 1, 0.01);
    setupSlider (echo, 0, 1, 0.01);
    setupSlider (arps, 0, 1, 0.01);
    pause.onDragEnd = [this] { core.s.pause = (float) pause.getValue(); apply (true); };
    wash.onDragEnd = [this] { core.s.wash = (float) wash.getValue(); apply (true); };
    noteLength.onDragEnd = [this] { core.s.noteLength = (float) noteLength.getValue(); apply (true); };
    echo.onDragEnd = [this] { core.s.echo = (float) echo.getValue(); apply (true); };
    arps.onDragEnd = [this] { core.s.arps = (float) arps.getValue(); apply (true); };
    sevenths.onClick = [this] { core.s.sevenths = sevenths.getToggleState(); apply (true); };

    // ---- sounds
    synth.addItemList (synthNames(), 1);
    synth.onChange = [this] { core.s.synth = synth.getSelectedId() - 1; apply (false); };
    for (auto* cb : { &washPreset, &arpPreset, &padPreset }) fillPresets (*cb);
    washPreset.onChange = [this] { core.s.washPreset = washPreset.getText(); apply (false); };
    arpPreset.onChange = [this] { core.s.arpPreset = arpPreset.getText(); apply (false); };
    padPreset.onChange = [this] { core.s.padPreset = padPreset.getText(); apply (false); };
    space.addItemList (spaceNames(), 1);
    space.onChange = [this] { core.s.space = space.getSelectedId() - 1; apply (false); };
    washOn.onClick = [this] { core.s.washOn = washOn.getToggleState(); apply (false); };
    arpsOn.onClick = [this] { core.s.arpsOn = arpsOn.getToggleState(); apply (false); };
    padOn.onClick = [this] { core.s.padOn = padOn.getToggleState(); apply (false); };
    fxOn.onClick = [this] { core.s.fxOn = fxOn.getToggleState(); apply (false); };
    midiOut.onClick = [this] { proc.sendMidi = midiOut.getToggleState(); };
    midiOut.setTooltip ("Send the loop's notes as MIDI: wash on channel 1, arpeggios on 2, pad on 3");

    // ---- atmosphere, key, tempo, output
    atmosphere.addItemList (Atmosphere::names(), 1);
    atmosphere.onChange = [this] { core.s.atmosphere = atmosphere.getSelectedId() - 1; apply (false); };
    setupSlider (atmosLevel, 0, 1, 0.01);
    atmosLevel.onDragEnd = [this] { core.s.atmosLevel = (float) atmosLevel.getValue(); apply (false); };
    key.addItemList (Theory::keyNames(), 1);
    key.onChange = [this] { core.s.key = key.getSelectedId() - 1; apply (true); };
    for (auto& sc : Theory::scales()) scale.addItem (sc.name, scale.getNumItems() + 1);
    scale.onChange = [this] { core.s.scale = scale.getSelectedId() - 1; apply (true); };
    setupSlider (tempo, 40, 160, 1);
    tempo.setTextValueSuffix (" bpm");
    tempo.onDragEnd = [this] { core.s.bpm = tempo.getValue(); apply (true); };
    setupSlider (gain, -24, 6, 0.5);
    gain.setTextValueSuffix (" dB");
    gain.onValueChange = [this] { proc.outputGain = juce::Decibels::decibelsToGain ((float) gain.getValue()); };

    for (auto* c : std::initializer_list<juce::Component*> { &scene, &progPick, &prog, &chordBars, &arpStyle, &pause, &wash, &noteLength, &echo, &arps, &sevenths,
                                                             &synth, &washPreset, &arpPreset, &padPreset, &space, &washOn, &arpsOn, &padOn, &fxOn, &midiOut,
                                                             &atmosphere, &atmosLevel, &key, &scale, &tempo, &gain })
        addAndMakeVisible (c);
    caption ("Dungeon", scene); caption ("Chord progression", progPick); caption ("Chords (scale degrees)", prog);
    caption ("Chord length", chordBars); caption ("Arpeggio style", arpStyle);
    caption ("Pause between chords", pause); caption ("Wash notes", wash); caption ("Note length", noteLength);
    caption ("Echoes", echo); caption ("Arpeggios", arps);
    caption ("Synth", synth); caption ("Wash sound", washPreset); caption ("Arpeggio sound", arpPreset); caption ("Pad sound", padPreset);
    caption ("Space", space); caption ("Atmosphere & sound effects", atmosphere); caption ("Atmosphere level", atmosLevel);
    caption ("Key", key); caption ("Scale", scale); caption ("Tempo (loop stays near 30 s)", tempo); caption ("Output", gain);

    importBtn.setTooltip ("Import a MIDI file, a .mdungeon idea or an .arsynth sound (or drop one on the window)");
    importBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import into Magic Dungeon", exportFolder(), "*.mid;*.midi;*.mdungeon;*.arsynth");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) importFile (fc.getResult()); });
    };
    midiBtn.setTooltip ("Save the MIDI: all parts in one file (a track each), and Wash / Arps / Pad files next to it");
    midiBtn.onClick = [this] { exportMidi(); };
    mp3Btn.setTooltip ("Render and save the seamless loop as MP3");
    mp3Btn.onClick = [this] { exportAudio ("mp3", false); };
    wavBtn.setTooltip ("Render and save the seamless loop as WAV (loops perfectly)");
    wavBtn.onClick = [this] { exportAudio ("wav", false); };
    bothBtn.setTooltip ("Save an MP3 and the MIDI files together");
    bothBtn.onClick = [this] { exportAudio ("mp3", true); };
    atmosBtn.setTooltip ("Save the atmosphere and sound effects alone, as a seamless WAV loop");
    atmosBtn.onClick = [this] { exportAtmosphere(); };
    ideaBtn.setTooltip ("Save this idea as a .mdungeon file (Import opens it again; the web app opens it too)");
    ideaBtn.onClick = [this] { saveIdea(); };
    soundsBtn.setTooltip ("Save the three sounds as .arsynth presets (Arpventcha opens them too)");
    soundsBtn.onClick = [this] { exportSounds(); };

    proc.onRendered = [this] { roll.repaint(); refresh(); };
    setResizable (false, false);
    setSize (1080, 840);
    refresh();
    startTimerHz (30);
}

MagicDungeonEditor::~MagicDungeonEditor()
{
    proc.onRendered = nullptr;
    setLookAndFeel (nullptr);
}

juce::Label& MagicDungeonEditor::caption (const juce::String& t, juce::Component& forComp)
{
    auto l = std::make_unique<juce::Label> (juce::String(), t);
    l->setFont (juce::FontOptions (12.0f));
    l->setColour (juce::Label::textColourId, dim);
    addAndMakeVisible (*l);
    captionOf[&forComp] = l.get();
    captions.push_back (std::move (l));
    return *captions.back();
}

void MagicDungeonEditor::setupSlider (juce::Slider& s, double lo, double hi, double step)
{
    s.setSliderStyle (juce::Slider::LinearHorizontal);
    s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
    s.setRange (lo, hi, step);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    // a click on the track (no drag) also counts
    s.onDragStart = [] {};
}

void MagicDungeonEditor::fillPresets (juce::ComboBox& cb)
{
    cb.clear (juce::dontSendNotification);
    auto* root = cb.getRootMenu();
    int id = 1;
    std::map<juce::String, juce::PopupMenu> menus;
    juce::StringArray order;
    auto add = [&] (const juce::String& name, const juce::String& cat)
    {
        if (! order.contains (cat)) order.add (cat);
        menus[cat].addItem (id++, name);
    };
    for (auto& p : core.userPresets) add (p.name, "User");
    for (auto& p : presets()) add (p.name, p.category);
    for (auto& cat : order) root->addSubMenu (cat, menus[cat]);
}

void MagicDungeonEditor::apply (bool music)
{
    if (music) core.reshape();
    else core.rename (core.clip.name);   // records the change for undo
    proc.changed();
    refresh();
}

void MagicDungeonEditor::say (const juce::String& t)
{
    status.setText (t, juce::dontSendNotification);
}

void MagicDungeonEditor::refresh()
{
    const auto& s = core.s;
    const auto& c = core.clip;
    nameLabel.setText (c.name, juce::dontSendNotification);
    info.setText (Theory::keyNames()[s.key] + " " + Theory::scales()[(size_t) s.scale].name + "  |  " + juce::String (juce::roundToInt (c.bpm)) + " bpm  |  "
                  + juce::String (core.loopSeconds(), 1) + " s loop  |  " + scenes()[(size_t) s.scene].name, juce::dontSendNotification);
    desc.setText (scenes()[(size_t) s.scene].description, juce::dontSendNotification);
    synthDesc.setText (synthDescriptions[juce::jlimit (0, 6, s.synth)], juce::dontSendNotification);
    if (presetsShown != (int) core.userPresets.size())
    {
        presetsShown = (int) core.userPresets.size();
        for (auto* cb : { &washPreset, &arpPreset, &padPreset }) fillPresets (*cb);
    }
    scene.setSelectedId (s.scene + 1, juce::dontSendNotification);
    int pi = 0;
    for (int i = 0; i < (int) progressions().size(); ++i) if (s.progression == progressions()[(size_t) i].text) pi = i + 1;
    progPick.setSelectedId (pi, juce::dontSendNotification);
    if (! prog.hasKeyboardFocus (true)) prog.setText (s.progression, false);
    chordBars.setSelectedId (s.chordBars, juce::dontSendNotification);
    arpStyle.setSelectedId (s.arpStyle + 1, juce::dontSendNotification);
    pause.setValue (s.pause, juce::dontSendNotification);
    wash.setValue (s.wash, juce::dontSendNotification);
    noteLength.setValue (s.noteLength, juce::dontSendNotification);
    echo.setValue (s.echo, juce::dontSendNotification);
    arps.setValue (s.arps, juce::dontSendNotification);
    sevenths.setToggleState (s.sevenths, juce::dontSendNotification);
    synth.setSelectedId (s.synth + 1, juce::dontSendNotification);
    auto selectPreset = [] (juce::ComboBox& cb, const juce::String& name)
    {
        for (juce::PopupMenu::MenuItemIterator it (*cb.getRootMenu(), true); it.next();)
            if (it.getItem().text == name) { cb.setSelectedId (it.getItem().itemID, juce::dontSendNotification); return; }
    };
    selectPreset (washPreset, s.washPreset);
    selectPreset (arpPreset, s.arpPreset);
    selectPreset (padPreset, s.padPreset);
    space.setSelectedId (s.space + 1, juce::dontSendNotification);
    washOn.setToggleState (s.washOn, juce::dontSendNotification);
    arpsOn.setToggleState (s.arpsOn, juce::dontSendNotification);
    padOn.setToggleState (s.padOn, juce::dontSendNotification);
    fxOn.setToggleState (s.fxOn, juce::dontSendNotification);
    midiOut.setToggleState (proc.sendMidi, juce::dontSendNotification);
    atmosphere.setSelectedId (s.atmosphere + 1, juce::dontSendNotification);
    atmosLevel.setValue (s.atmosLevel, juce::dontSendNotification);
    key.setSelectedId (s.key + 1, juce::dontSendNotification);
    scale.setSelectedId (s.scale + 1, juce::dontSendNotification);
    tempo.setValue (s.bpm, juce::dontSendNotification);
    gain.setValue (juce::Decibels::gainToDecibels (proc.outputGain), juce::dontSendNotification);
    undoBtn.setEnabled (core.canUndo());
    redoBtn.setEnabled (core.canRedo());
    playBtn.setToggleState (proc.isPreviewing(), juce::dontSendNotification);
    playBtn.setButtonText (proc.isPreviewing() ? "Stop" : "Play");
    roll.repaint();
}

void MagicDungeonEditor::timerCallback()
{
    if (proc.isSounding() || proc.isRendering()) roll.repaint();
}

void MagicDungeonEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1f14), (float) getWidth() * 0.5f, 0.0f, bg, (float) getWidth() * 0.5f, 260.0f, true));
    g.fillRect (getLocalBounds().removeFromTop (260));
    const int top = 340;
    const int colW = (getWidth() - 40) / 3;
    const char* heads[] = { "SCENE", "SOUNDS", "ATMOSPHERE, KEY & FILES" };
    for (int i = 0; i < 3; ++i)
    {
        auto r = juce::Rectangle<int> (10 + i * (colW + 10), top, colW, getHeight() - top - 10).toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line);
        g.drawRoundedRectangle (r, 10.0f, 1.0f);
        g.setColour (amber);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (heads[i], r.reduced (12.0f, 6.0f).removeFromTop (18.0f), juce::Justification::centredLeft);
    }
    g.setFont (juce::FontOptions (12.0f));
    auto legend = juce::Rectangle<int> (getWidth() - 300, 300, 290, 16);
    for (auto [name, col] : { std::pair<const char*, juce::Colour> { "Pad", padCol }, { "Arpeggios", arpsCol }, { "Wash", washCol } })
    {
        auto cell = legend.removeFromRight (90);
        g.setColour (col);
        const int tw = juce::GlyphArrangement::getStringWidthInt (juce::Font (juce::FontOptions (12.0f)), name);
        g.fillRoundedRectangle ((float) (cell.getRight() - tw - 14), (float) cell.getCentreY() - 4.0f, 9.0f, 9.0f, 2.0f);
        g.drawText (name, cell, juce::Justification::centredRight);
    }
}

void MagicDungeonEditor::resized()
{
    auto r = getLocalBounds();
    title.setBounds (r.removeFromTop (22).withTrimmedTop (4));
    nameLabel.setBounds (r.removeFromTop (30));
    info.setBounds (r.removeFromTop (20));
    roll.setBounds (10, 76, getWidth() - 20, 220);
    // transport
    auto tr = juce::Rectangle<int> (10, 300, 560, 34);
    status.setBounds (580, 318, 200, 18);
    playBtn.setBounds (tr.removeFromLeft (120).reduced (2));
    for (auto* b : { &diceBtn, &newBtn, &varyBtn, &undoBtn, &redoBtn }) b->setBounds (tr.removeFromLeft (86).reduced (2));

    const int top = 340, colW = (getWidth() - 40) / 3;
    auto column = [&] (int i) { return juce::Rectangle<int> (10 + i * (colW + 10), top, colW, getHeight() - top - 10).reduced (12, 0).withTrimmedTop (28); };
    auto place = [this] (juce::Rectangle<int>& area, juce::Component& c, int h)
    {
        if (auto it = captionOf.find (&c); it != captionOf.end())
        {
            it->second->setBounds (area.removeFromTop (16));
        }
        c.setBounds (area.removeFromTop (h));
        area.removeFromTop (5);
    };
    auto half = [] (juce::Rectangle<int>& row, int i) { const int w = row.getWidth() / 2; return juce::Rectangle<int> (row.getX() + i * w, row.getY(), w - (i == 0 ? 4 : 0), row.getHeight()); };

    auto a = column (0);
    place (a, scene, 26);
    desc.setBounds (a.removeFromTop (32));
    place (a, progPick, 26);
    place (a, prog, 26);
    {
        auto row = a.removeFromTop (16 + 26);
        auto l = half (row, 0), rr = half (row, 1);
        captionOf[&chordBars]->setBounds (l.removeFromTop (16)); chordBars.setBounds (l);
        captionOf[&arpStyle]->setBounds (rr.removeFromTop (16)); arpStyle.setBounds (rr);
        a.removeFromTop (5);
    }
    for (auto* s : { &pause, &wash, &noteLength, &echo, &arps }) place (a, *s, 22);
    sevenths.setBounds (a.removeFromTop (24));

    auto b = column (1);
    place (b, synth, 26);
    synthDesc.setBounds (b.removeFromTop (32));
    place (b, washPreset, 26);
    place (b, arpPreset, 26);
    place (b, padPreset, 26);
    place (b, space, 26);
    {
        auto row = b.removeFromTop (24);
        const int w = row.getWidth() / 3;
        washOn.setBounds (row.removeFromLeft (w)); arpsOn.setBounds (row.removeFromLeft (w)); padOn.setBounds (row);
        auto row2 = b.removeFromTop (24);
        fxOn.setBounds (row2.removeFromLeft (row2.getWidth() * 2 / 3)); midiOut.setBounds (row2);
        b.removeFromTop (6);
    }
    place (b, gain, 22);

    auto c = column (2);
    place (c, atmosphere, 26);
    place (c, atmosLevel, 22);
    {
        auto row = c.removeFromTop (16 + 26);
        auto l = half (row, 0), rr = half (row, 1);
        captionOf[&key]->setBounds (l.removeFromTop (16)); key.setBounds (l);
        captionOf[&scale]->setBounds (rr.removeFromTop (16)); scale.setBounds (rr);
        c.removeFromTop (5);
    }
    place (c, tempo, 22);
    c.removeFromTop (4);
    importBtn.setBounds (c.removeFromTop (30).reduced (0, 2));
    c.removeFromTop (4);
    auto grid = c.removeFromTop (3 * 32);
    juce::TextButton* btns[] = { &midiBtn, &mp3Btn, &wavBtn, &bothBtn, &atmosBtn, &ideaBtn };
    for (int i = 0; i < 6; ++i)
        btns[i]->setBounds (juce::Rectangle<int> (grid.getX() + (i % 2) * grid.getWidth() / 2, grid.getY() + (i / 2) * 32, grid.getWidth() / 2, 32).reduced (2));
    soundsBtn.setBounds (c.removeFromTop (32).reduced (2));
    c.removeFromTop (4);
    dragZone.setBounds (c.removeFromTop (40));
}

// ============================================================================ files
juce::File MagicDungeonEditor::exportFolder() const
{
    auto d = MagicDungeonProcessor::userFolder().getChildFile ("Exports");
    d.createDirectory();
    return d;
}

bool MagicDungeonEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi") || f.endsWithIgnoreCase (".mdungeon") || f.endsWithIgnoreCase (".arsynth")) return true;
    return false;
}

void MagicDungeonEditor::filesDropped (const juce::StringArray& files, int, int)
{
    for (auto& f : files) importFile (juce::File (f));
}

void MagicDungeonEditor::importFile (const juce::File& f)
{
    const auto ext = f.getFileExtension().toLowerCase();
    if (ext == ".mid" || ext == ".midi")
    {
        juce::FileInputStream in (f);
        juce::MidiFile mf;
        juce::String err;
        if (! in.openedOk() || ! mf.readFrom (in, true)) { say ("Could not read " + f.getFileName()); return; }
        if (! core.importMidi (mf, f.getFileNameWithoutExtension(), err)) { say (err); return; }
        say ("Imported " + f.getFileName());
    }
    else if (ext == ".arsynth")
    {
        const auto name = core.importPreset (f.loadFileAsString());
        if (name.isEmpty()) { say (f.getFileName() + " is not a synth preset"); return; }
        f.copyFileTo (MagicDungeonProcessor::userFolder().getChildFile ("Synth Presets").getChildFile (f.getFileName()));
        say ("Added the sound \"" + name + "\" (User group)");
    }
    else if (ext == ".mdungeon")
    {
        if (! core.loadState (f.loadFileAsString())) { say (f.getFileName() + " is damaged"); return; }
        say ("Opened " + f.getFileName());
    }
    proc.changed();
    refresh();
}

void MagicDungeonEditor::exportMidi()
{
    chooser = std::make_unique<juce::FileChooser> ("Save MIDI", exportFolder().getChildFile (core.baseName() + ".mid"), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        auto files = core.writeMidiTo (f.withFileExtension ("mid"));
        say (files.isEmpty() ? juce::String ("Nothing to save") : "Saved " + juce::String (files.size()) + " MIDI files");
    });
}

void MagicDungeonEditor::exportAudio (const juce::String& ext, bool withMidi)
{
    chooser = std::make_unique<juce::FileChooser> ("Save " + ext.toUpperCase(), exportFolder().getChildFile (core.baseName() + "." + ext), "*." + ext);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, ext, withMidi] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        f = f.withFileExtension (ext);
        say ("Rendering " + f.getFileName() + "...");
        auto copy = std::make_shared<Core> (core);
        juce::Component::SafePointer<MagicDungeonEditor> safe (this);
        juce::Thread::launch ([copy, f, withMidi, safe]
        {
            const bool ok = copy->writeAudio (f);
            if (withMidi) copy->writeMidiTo (f.withFileExtension ("mid"));
            juce::MessageManager::callAsync ([safe, ok, f] { if (safe != nullptr) safe->say (ok ? "Saved " + f.getFileName() : "Could not save " + f.getFileName()); });
        });
    });
}

void MagicDungeonEditor::exportAtmosphere()
{
    if (core.s.atmosphere <= 0) { say ("Pick an atmosphere first"); return; }
    chooser = std::make_unique<juce::FileChooser> ("Save the atmosphere", exportFolder().getChildFile (core.baseName() + " Atmosphere.wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        say (core.writeAtmosphere (f.withFileExtension ("wav")) ? "Saved " + f.getFileName() : "Could not save " + f.getFileName());
    });
}

void MagicDungeonEditor::saveIdea()
{
    chooser = std::make_unique<juce::FileChooser> ("Save idea", exportFolder().getChildFile (core.baseName() + ".mdungeon"), "*.mdungeon");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        say (f.withFileExtension ("mdungeon").replaceWithText (core.saveState()) ? "Saved " + f.getFileName() : "Could not save");
    });
}

void MagicDungeonEditor::exportSounds()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a folder for the .arsynth presets", MagicDungeonProcessor::userFolder().getChildFile ("Synth Presets"));
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        auto dir = fc.getResult();
        if (! dir.isDirectory()) return;
        int n = 0;
        for (auto* name : { &core.s.washPreset, &core.s.arpPreset, &core.s.padPreset })
            if (dir.getChildFile (ClipIO::safeFileName (*name) + ".arsynth").replaceWithText (core.exportPresetXml (*name))) ++n;
        say ("Saved " + juce::String (n) + " sounds");
    });
}
