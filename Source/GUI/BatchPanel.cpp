#include "BatchPanel.h"

namespace arp
{
namespace
{
const int counts[] = { 1, 2, 3, 5, 10, 20, 50, 100 };
struct FileType { const char* name; bool midi, mp3, wav; };
const FileType types[] = {
    { "MIDI (.mid)", true, false, false },
    { "MP3", false, true, false },
    { "WAV", false, false, true },
    { "MIDI + MP3", true, true, false },
    { "MIDI + WAV", true, false, true },
    { "MIDI + MP3 + WAV", true, true, true },
};
}

/** Background job: each file is a fresh random generation, baked and rendered. */
class BatchPanel::Job : public juce::ThreadWithProgressWindow
{
public:
    Job (BatchPanel& o, int n, FileType t, bool d, juce::File f)
        : juce::ThreadWithProgressWindow ("Arpventcha batch", true, true), owner (o), count (n), type (t), dice (d), folder (std::move (f)),
          context (o.proc.getClip())
    {
        setStatusMessage ("Preparing...");
    }

    void run() override
    {
        juce::Random rng;
        rng.setSeedRandomly();
        for (int i = 0; i < count && ! threadShouldExit(); ++i)
        {
            setProgress ((double) i / (double) count);
            setStatusMessage ("File " + juce::String (i + 1) + " of " + juce::String (count) + (last.isNotEmpty() ? "   (last: " + last + ")" : juce::String()));
            auto item = owner.proc.makeRandomClip (context, rng, dice);
            const auto name = owner.proc.exportItem (item, folder, type.midi, type.mp3, type.wav);
            if (name.isNotEmpty()) { ++written; last = name; }
        }
        setProgress (1.0);
    }

    void threadComplete (bool cancelled) override
    {
        juce::Component::SafePointer<BatchPanel> safe (&owner);
        const int w = written, n = count;
        juce::MessageManager::callAsync ([safe, w, n, cancelled]
        {
            if (safe != nullptr) safe->finished (w, n, cancelled);
        });
    }

private:
    BatchPanel& owner;
    int count;
    FileType type;
    bool dice;
    juce::File folder;
    Clip context;
    int written = 0;
    juce::String last;
};

BatchPanel::BatchPanel (ArpventchaProcessor& p) : proc (p)
{
    target = SaveFolder::last();
   #if ! (JUCE_ANDROID || JUCE_IOS)
    if (! target.isValid() || target.localDir() == ClipIO::userSubDir ("Exports")) target = { juce::URL (ClipIO::userSubDir ("Batch")) };
   #endif
    for (int i = 0; i < (int) std::size (counts); ++i) countBox.addItem (juce::String (counts[i]), i + 1);
    countBox.setSelectedId (5, juce::dontSendNotification);
    countBox.setTooltip ("How many files to generate");
    for (int i = 0; i < (int) std::size (types); ++i) typeBox.addItem (types[i].name, i + 1);
    typeBox.setSelectedId (4, juce::dontSendNotification);
    typeBox.setTooltip ("File type(s) written for every generated piece.");
    diceBtn.setClickingTogglesState (true);
    diceBtn.setToggleState (true, juce::dontSendNotification);
    diceBtn.setTooltip ("ON: every file also rolls the dice (key, scale, tempo, style, density... unless locked).\n"
                        "OFF: every file keeps the current key / scale / tempo / style and only gets new notes.");

    keyBox.addItem ("Original key", 1);
    auto names = Theory::keyNames();
    for (int k = 0; k < 12; ++k) keyBox.addItem (names[k], k + 2);
    keyBox.setTooltip ("Key every export is written in (MIDI, MP3, WAV, drag and batch): transposed to the nearest instance of the key");
    keyBox.onChange = [this] { proc.exportKey = keyBox.getSelectedId() - 2; status ("Export key: " + keyBox.getText()); };
    for (int o = -2; o <= 2; ++o) octBox.addItem ((o > 0 ? "+" : "") + juce::String (o) + (o == 0 ? " (as played)" : " oct"), o + 3);
    octBox.setTooltip ("Octave shift for every export");
    octBox.onChange = [this] { proc.exportOctave = octBox.getSelectedId() - 3; status ("Export octave: " + octBox.getText()); };

    chooseBtn.onClick = [this]
    {
        SaveFolder::chooseFolder (chooser, this, mobile, "Batch output folder", [this] (const SaveFolder::Target& t)
        {
            target = t;
            folderLabel.setText (target.displayName(), juce::dontSendNotification);
        });
    };
    openBtn.onClick = [this] { if (target.isLocal()) { target.localDir().createDirectory(); target.localDir().revealToUser(); } };
    openBtn.setVisible (! SaveFolder::cannotReveal());
    generateBtn.setTooltip ("Generate the files in the background (cancel any time)");
    generateBtn.onClick = [this] { start(); };

    folderLabel.setText (target.displayName(), juce::dontSendNotification);
    folderLabel.setFont (juce::Font (juce::FontOptions (13.0f)));
    folderLabel.setColour (juce::Label::outlineColourId, juce::Colours::white.withAlpha (0.15f));
    info.setFont (juce::Font (juce::FontOptions (13.0f)));
    info.setJustificationType (juce::Justification::topLeft);
    info.setText ("Each file is a brand-new random piece made with the current settings (section, mode, style, density, range, rest,\n"
                  "loop end, chord mode, strum, octave), rendered with the instrument, the FX and the Mixer.\n"
                  "File names start with key, scale and tempo:  \"D Lydian 90bpm - Moonlit Elderglade Lullaby\".",
                  juce::dontSendNotification);
    for (auto* l : { &countLabel, &typeLabel, &keyLabel, &octLabel })
        l->setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));

    for (auto* c : std::initializer_list<juce::Component*> { &countLabel, &typeLabel, &keyLabel, &octLabel, &folderLabel, &info,
                                                             &countBox, &typeBox, &keyBox, &octBox, &diceBtn, &chooseBtn, &generateBtn })
        addAndMakeVisible (c);
    addChildComponent (openBtn);
    openBtn.setVisible (! SaveFolder::cannotReveal());
    proc.addChangeListener (this);
    changeListenerCallback (nullptr);
}

BatchPanel::~BatchPanel()
{
    proc.removeChangeListener (this);
    if (job != nullptr) job->stopThread (60000);
}

void BatchPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    keyBox.setSelectedId (proc.exportKey + 2, juce::dontSendNotification);
    octBox.setSelectedId (proc.exportOctave + 3, juce::dontSendNotification);
}

void BatchPanel::start()
{
    if (job != nullptr && job->isThreadRunning()) return;
    if (! target.isValid())
    {
        // no folder yet (first run on a phone): ask for one, then start
        SaveFolder::chooseFolder (chooser, this, mobile, "Batch output folder", [this] (const SaveFolder::Target& t)
        {
            target = t;
            folderLabel.setText (target.displayName(), juce::dontSendNotification);
            start();
        });
        return;
    }
    jobDir = target.isLocal() ? target.localDir() : SaveFolder::freshTempDir();
    if (! jobDir.createDirectory()) { status ("Cannot create " + jobDir.getFullPathName()); return; }
    const int n = counts[juce::jlimit (0, (int) std::size (counts) - 1, countBox.getSelectedId() - 1)];
    const auto t = types[juce::jlimit (0, (int) std::size (types) - 1, typeBox.getSelectedId() - 1)];
    job = std::make_unique<Job> (*this, n, t, diceBtn.getToggleState(), jobDir);
    generateBtn.setEnabled (false);
    status ("Generating " + juce::String (n) + " file(s)...");
    job->launchThread();
}

void BatchPanel::finished (int written, int requested, bool cancelled)
{
    generateBtn.setEnabled (true);
    juce::String extra;
    if (! target.isLocal())
    {
        // the job wrote into a temporary folder: copy everything into the chosen document folder
        juce::String err;
        const auto files = jobDir.findChildFiles (juce::File::findFiles, false);
        SaveFolder::copyInto (target, files, err);
        jobDir.deleteRecursively();
        if (err.isNotEmpty()) extra = "  (" + err + ")";
    }
    status ((cancelled ? "Batch cancelled: " : "Batch done: ") + juce::String (written) + " of " + juce::String (requested)
            + " piece(s) written to " + target.displayName() + extra);
}

void BatchPanel::paint (juce::Graphics& g)
{
    const auto* lf = dynamic_cast<FantasyLookAndFeel*> (&getLookAndFeel());
    const auto& t = lf ? lf->theme() : Themes::all().front();
    const float b = mobile ? boostOf (*this) : 1.0f;
    drawSection (g, batchArea, "Batch generate", t, b);
    drawSection (g, exportArea, "Export key & octave (all exports)", t, b);
}

int BatchPanel::mobileHeight (int width)
{
    const auto old = getBounds();
    setBounds (old.withWidth (width));
    const int h = layoutMobile (false);
    setBounds (old);
    return h;
}

int BatchPanel::layoutMobile (bool apply)
{
    const float bf = boostOf (*this);
    const int b = juce::roundToInt (bf * 10), rowH = juce::roundToInt (40 * bf), gap = 8, title = juce::roundToInt (26 * bf);
    auto r = getLocalBounds().reduced (6);
    std::vector<FlowItem> batch {
        { &countLabel, 13 * b, nullptr, 0.6f, true }, { &typeLabel, 18 * b, nullptr, 0.6f },
        { &countBox, 13 * b, nullptr, 1, true }, { &typeBox, 18 * b },
        { &diceBtn, 18 * b, nullptr, 1, true }, { &generateBtn, 20 * b },
        { &folderLabel, 30 * b, nullptr, 1, true }, { &chooseBtn, 16 * b } };
    if (openBtn.isVisible()) batch.push_back ({ &openBtn, 12 * b });
    batch.push_back ({ &info, 40 * b, nullptr, 2.6f, true });
    const std::vector<FlowItem> exp {
        { &keyLabel, 14 * b, nullptr, 0.6f }, { &octLabel, 14 * b, nullptr, 0.6f },
        { &keyBox, 14 * b, nullptr, 1, true }, { &octBox, 14 * b } };
    int y = r.getY();
    const int h1 = layoutFlow (juce::Rectangle<int> (r.getX() + 10, y + title, r.getWidth() - 20, 10000), batch, rowH, gap, apply);
    if (apply) batchArea = { r.getX(), y, r.getWidth(), h1 + title + 12 };
    y += h1 + title + 12 + gap * 2;
    const int h2 = layoutFlow (juce::Rectangle<int> (r.getX() + 10, y + title, r.getWidth() - 20, 10000), exp, rowH, gap, apply);
    if (apply) exportArea = { r.getX(), y, r.getWidth(), h2 + title + 12 };
    return y + h2 + title + 12 + 6;
}

void BatchPanel::resized()
{
    if (mobile) { layoutMobile (true); return; }
    auto r = getLocalBounds().reduced (6);
    exportArea = r.removeFromRight (360);
    r.removeFromRight (6);
    batchArea = r;
    {
        auto a = batchArea.reduced (12, 6).withTrimmedTop (18);
        auto labels = a.removeFromTop (18);
        auto row = a.removeFromTop (32);
        countLabel.setBounds (labels.removeFromLeft (130));
        countBox.setBounds (row.removeFromLeft (130).reduced (2));
        labels.removeFromLeft (10); row.removeFromLeft (10);
        typeLabel.setBounds (labels.removeFromLeft (200));
        typeBox.setBounds (row.removeFromLeft (200).reduced (2));
        labels.removeFromLeft (10); row.removeFromLeft (10);
        diceBtn.setBounds (row.removeFromLeft (150).reduced (2));
        row.removeFromLeft (16);
        generateBtn.setBounds (row.removeFromLeft (200).reduced (2, 0));
        a.removeFromTop (10);
        auto frow = a.removeFromTop (30);
        openBtn.setBounds (frow.removeFromRight (120).reduced (2));
        chooseBtn.setBounds (frow.removeFromRight (140).reduced (2));
        folderLabel.setBounds (frow.reduced (2));
        a.removeFromTop (8);
        info.setBounds (a);
    }
    {
        auto a = exportArea.reduced (12, 6).withTrimmedTop (18);
        auto labels = a.removeFromTop (18);
        auto row = a.removeFromTop (32);
        keyLabel.setBounds (labels.removeFromLeft (160));
        keyBox.setBounds (row.removeFromLeft (160).reduced (2));
        labels.removeFromLeft (10); row.removeFromLeft (10);
        octLabel.setBounds (labels.removeFromLeft (150));
        octBox.setBounds (row.removeFromLeft (150).reduced (2));
    }
}
} // namespace arp
