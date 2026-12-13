#include "InstrumentPanel.h"
#include "AuInstruments.h"

namespace arp
{
namespace
{
struct ClosableWindow : juce::DocumentWindow
{
    ClosableWindow (const juce::String& name, juce::Colour bg)
        : juce::DocumentWindow (name, bg, juce::DocumentWindow::closeButton) {}
    void closeButtonPressed() override { setVisible (false); }
};
}

InstrumentTemplateBox::InstrumentTemplateBox (ArpventchaProcessor& p) : proc (p)
{
    setTextWhenNothingSelected ("Instrument templates...");
    setTooltip ("Instrument templates store the built-in synth preset, or the loaded VST3 instrument\n"
                "together with its current patch / preset state. Load one to set everything up in one click.");
    onChange = [this] { picked(); };
    refresh();
}

void InstrumentTemplateBox::refresh()
{
    clear (juce::dontSendNotification);
    addItem ("Save current instruments as template...", 1);
    addItem ("Open template folder", 2);
    addSeparator();
    auto files = ArpventchaProcessor::instrumentTemplateDir().findChildFiles (juce::File::findFiles, false, "*.arinst");
    files.sort();
    for (int i = 0; i < files.size(); ++i) addItem (files[i].getFileNameWithoutExtension(), 100 + i);
}

void InstrumentTemplateBox::picked()
{
    const int id = getSelectedId();
    setSelectedId (0, juce::dontSendNotification);
    if (id == 1)
    {
        juce::String def = proc.currentPresetName;
        if (auto* h = proc.getHostedPlugin()) def = h->getName();
        auto* w = new juce::AlertWindow ("Save Instrument Template", "Template name:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", def);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<InstrumentTemplateBox> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
        {
            if (safe == nullptr || r != 1) return;
            const auto name = w->getTextEditorContents ("name").trim();
            if (name.isNotEmpty() && safe->proc.saveInstrumentTemplate (name))
            {
                safe->refresh();
                if (safe->onStatus) safe->onStatus ("Instrument template \"" + name + "\" saved (VST3 state included)");
            }
        }), true);
    }
    else if (id == 2) ArpventchaProcessor::instrumentTemplateDir().revealToUser();
    else if (id >= 100)
    {
        auto files = ArpventchaProcessor::instrumentTemplateDir().findChildFiles (juce::File::findFiles, false, "*.arinst");
        files.sort();
        if (id - 100 < files.size() && proc.loadInstrumentTemplate (files[id - 100]))
            if (onStatus) onStatus ("Loaded instrument template " + files[id - 100].getFileNameWithoutExtension());
    }
}

InstrumentPanel::InstrumentPanel (ArpventchaProcessor& p, bool c) : proc (p), compact (c)
{
    if (! compact)
    {
        templates = std::make_unique<InstrumentTemplateBox> (proc);
        templates->onStatus = [this] (const juce::String& s) { if (onStatus) onStatus (s); };
        addAndMakeVisible (*templates);
        addAndMakeVisible (templateLabel);
    }
    else
    {
        scanBtn.setButtonText ("Scan VST3...");
        browseBtn.setButtonText ("Load .vst3...");
        editorBtn.setButtonText ("Plugin Editor");
        unloadBtn.setButtonText ("Built-in Synth");
        randomPresetBtn.setButtonText ("Rnd Preset");
        status.setFont (juce::Font (juce::FontOptions (13.0f)));
    }
    for (auto* c : { (juce::Component*) &pluginBox, (juce::Component*) &scanBtn, (juce::Component*) &browseBtn,
                     (juce::Component*) &loadBtn, (juce::Component*) &editorBtn, (juce::Component*) &unloadBtn, (juce::Component*) &status,
                     (juce::Component*) &randomPresetBtn, (juce::Component*) &presetLock,
                     (juce::Component*) &auv3Btn, (juce::Component*) &aumBtn })
        addAndMakeVisible (*c);
    auv3Btn.setTooltip ("Load an Audio Unit instrument (AUv3 and AU) installed on this Mac - it plays the generated MIDI\n"
                        "just like a loaded VST3 instrument.");
    aumBtn.setTooltip ("Load one of the AUv3 instruments that AUM uses (AUv3 app extensions, including iPhone / iPad\n"
                       "instrument apps installed on an Apple silicon Mac).");
    auv3Btn.onClick = [this] { showAuMenu (false, auv3Btn); };
    aumBtn.onClick  = [this] { showAuMenu (true, aumBtn); };
    if (compact) { auv3Btn.setButtonText ("AUv3..."); aumBtn.setButtonText ("AUv3 (AUM)..."); }
    status.setFont (juce::Font (juce::FontOptions (15.0f)));
    status.setJustificationType (juce::Justification::topLeft);
    pluginBox.setTextWhenNothingSelected ("Choose a scanned VST3 instrument...");
    pluginBox.setTextWhenNoChoicesAvailable ("No plugins scanned yet - click Scan");

    scanBtn.onClick = [this]
    {
        auto* list = new juce::PluginListComponent (proc.formatManager, proc.knownPlugins,
                                                    proc.knownPluginsFile().getSiblingFile ("ScanDeadMansPedal.txt"), nullptr, true);
        list->setSize (720, 480);
        scanWindow = std::make_unique<ClosableWindow> ("Arpventcha - VST3 Plugins", findColour (juce::ResizableWindow::backgroundColourId));
        scanWindow->setContentOwned (list, true);
        scanWindow->setResizable (true, false);
        scanWindow->setUsingNativeTitleBar (true);
        scanWindow->centreWithSize (720, 480);
        scanWindow->setVisible (true);
        scanWindow->toFront (true);
    };

    browseBtn.onClick = [this]
    {
       #if JUCE_MAC
        const juce::File vst3Dir ("/Library/Audio/Plug-Ins/VST3");
       #elif JUCE_WINDOWS
        const juce::File vst3Dir ("C:\\Program Files\\Common Files\\VST3");
       #else
        const juce::File vst3Dir ("~/.vst3");
       #endif
        chooser = std::make_unique<juce::FileChooser> ("Load a VST3 instrument", vst3Dir, "*.vst3");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::canSelectDirectories,
            [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == juce::File()) return;
                juce::OwnedArray<juce::PluginDescription> found;
                for (auto* fmt : proc.formatManager.getFormats())
                    if (fmt->fileMightContainThisPluginType (f.getFullPathName()))
                        proc.knownPlugins.scanAndAddFile (f.getFullPathName(), true, found, *fmt);
                if (found.isEmpty()) { status.setText ("No plugin found in " + f.getFileName(), juce::dontSendNotification); return; }
                proc.saveKnownPlugins();
                load (*found.getFirst());
            });
    };

    loadBtn.onClick = [this]
    {
        const int i = pluginBox.getSelectedId() - 1;
        if (i >= 0 && i < listed.size()) load (listed.getReference (i));
    };
    editorBtn.onClick = [this] { openEditor(); };
    randomPresetBtn.setTooltip ("Pick a random preset of the loaded VST3 instrument: one of its own programs, or a .vstpreset\n"
                                "from the standard VST3 preset folders. The lock next to it decides whether the big dice does this too.");
    randomPresetBtn.onClick = [this]
    {
        const auto name = proc.randomHostedPreset();
        if (onStatus) onStatus (name.isNotEmpty() ? "VST3 preset: " + name
                                                  : juce::String ("This VST3 has no programs or .vstpreset files to pick from"));
    };
    presetLock.setTooltip ("Lock the VST3 preset. Unlocked: every roll of the big dice also picks a random preset\n"
                           "of the loaded VST3 instrument. Locked: the dice leaves it alone.");
    presetLock.setToggleState (proc.isLocked ("vstPreset"), juce::dontSendNotification);
    presetLock.onClick = [this] { proc.setLocked ("vstPreset", presetLock.getToggleState()); };
    unloadBtn.onClick = [this]
    {
        pluginWindow.reset();
        proc.unloadHostedPlugin();
        if (onStatus) onStatus ("Using the built-in hybrid synth");
    };

    proc.knownPlugins.addChangeListener (this);
    proc.addChangeListener (this);
    refreshList();
    changeListenerCallback (nullptr);
}

InstrumentPanel::~InstrumentPanel()
{
    proc.knownPlugins.removeChangeListener (this);
    proc.removeChangeListener (this);
    pluginWindow.reset();
}

void InstrumentPanel::refreshList()
{
    listed.clear();
    pluginBox.clear (juce::dontSendNotification);
    int id = 1;
    for (auto& d : proc.knownPlugins.getTypes())
    {
        listed.add (d);
        pluginBox.addItem (d.name + "  -  " + d.manufacturerName + (d.isInstrument ? "" : "  (effect)"), id++);
    }
}

void InstrumentPanel::changeListenerCallback (juce::ChangeBroadcaster* src)
{
    if (src == &proc.knownPlugins) { proc.saveKnownPlugins(); refreshList(); }
    if (auto* h = proc.getHostedPlugin())
        status.setText ("Instrument: " + (h->getPluginDescription().pluginFormatName == "AudioUnit" ? juce::String ("AUv3") : juce::String ("VST3"))
                        + "  \"" + h->getName() + "\""
                        + (compact ? juce::String() : "\nThe generated MIDI drives this plugin; FX chain and Mixer still apply."),
                        juce::dontSendNotification);
    else
        status.setText ("Instrument: built-in Hybrid Synth"
                        + (compact ? juce::String (" (preset \"" + proc.currentPresetName + "\")")
                                   : juce::String (" (subtractive + FM + physical model + choir).\n"
                                                   "Load a VST3 instrument to play with it instead.")),
                        juce::dontSendNotification);
    if (templates != nullptr && src == nullptr) templates->refresh();
   #if ! JUCE_PLUGINHOST_VST3
    // phones and tablets cannot run VST3 plugins: the page keeps the instrument templates and says why
    status.setText ("VST3 instruments only run in the Windows, macOS and Linux versions of Arpventcha.\n"
                    "On this device Arpventcha plays its built-in Hybrid Synth (preset \"" + proc.currentPresetName + "\").\n"
                    "Choose sounds in the Synth tab; instrument templates below still work.",
                    juce::dontSendNotification);
    for (auto* b : { (juce::Component*) &pluginBox, (juce::Component*) &scanBtn, (juce::Component*) &browseBtn, (juce::Component*) &loadBtn })
        b->setEnabled (false);
   #endif
   #if ! (JUCE_MAC && JUCE_PLUGINHOST_AU)
    auv3Btn.setEnabled (false);
    aumBtn.setEnabled (false);
    auv3Btn.setTooltip ("AUv3 instruments load in the macOS version of Arpventcha");
    aumBtn.setTooltip ("AUv3 instruments load in the macOS version of Arpventcha");
   #endif
    editorBtn.setEnabled (proc.getHostedPlugin() != nullptr);
    randomPresetBtn.setEnabled (proc.getHostedPlugin() != nullptr);
    presetLock.setToggleState (proc.isLocked ("vstPreset"), juce::dontSendNotification);
    unloadBtn.setEnabled (proc.getHostedPlugin() != nullptr);
}

void InstrumentPanel::load (const juce::PluginDescription& d)
{
    pluginWindow.reset();
    juce::String err;
    if (proc.loadHostedPlugin (d, err))
    {
        if (onStatus) onStatus ("Loaded VST3 instrument \"" + d.name + "\"");
        openEditor();
    }
    else status.setText ("Could not load " + d.name + ": " + err, juce::dontSendNotification);
}

void InstrumentPanel::showAuMenu (bool onlyV3, juce::Component& anchor)
{
    const auto all = listAuInstruments();
    std::vector<AuInstrument> shown;
    for (auto& a : all)
        if (! onlyV3 || a.isV3) shown.push_back (a);
    if (shown.empty())
    {
        const juce::String msg = onlyV3 ? "No AUv3 instruments found. Install an AUv3 instrument app (the kind AUM loads) and try again."
                                        : "No Audio Unit instruments found on this Mac.";
        status.setText (msg, juce::dontSendNotification);
        if (onStatus) onStatus (msg);
        return;
    }
    juce::PopupMenu m;
    m.addSectionHeader (onlyV3 ? "AUv3 instruments (as in AUM)" : "Audio Unit instruments (AUv3 + AU)");
    juce::String lastMaker;
    juce::PopupMenu sub;
    auto flush = [&]
    {
        if (lastMaker.isNotEmpty() || sub.getNumItems() > 0) m.addSubMenu (lastMaker.isNotEmpty() ? lastMaker : juce::String ("Other"), sub);
        sub = {};
    };
    for (size_t i = 0; i < shown.size(); ++i)
    {
        const juce::String maker (juce::CharPointer_UTF8 (shown[i].manufacturer.c_str()));
        if (maker != lastMaker) { flush(); lastMaker = maker; }
        sub.addItem ((int) i + 1, juce::String (juce::CharPointer_UTF8 (shown[i].name.c_str())) + (shown[i].isV3 && ! onlyV3 ? "  (AUv3)" : ""));
    }
    flush();
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&anchor), [safe, shown] (int r)
    {
        if (safe == nullptr || r <= 0 || r > (int) shown.size()) return;
        const auto& a = shown[(size_t) r - 1];
        juce::PluginDescription d;
        d.pluginFormatName = "AudioUnit";
        d.fileOrIdentifier = a.identifier;
        d.name = d.descriptiveName = juce::String (juce::CharPointer_UTF8 (a.name.c_str()));
        d.manufacturerName = juce::String (juce::CharPointer_UTF8 (a.manufacturer.c_str()));
        d.category = "Synths";
        d.isInstrument = true;
        safe->loadAsync (d);
    });
}

void InstrumentPanel::loadAsync (const juce::PluginDescription& d)
{
    pluginWindow.reset();
    status.setText ("Loading " + d.name + "...", juce::dontSendNotification);
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    proc.loadHostedPluginAsync (d, [safe, name = d.name] (bool ok, const juce::String& err)
    {
        if (safe == nullptr) return;
        if (! ok) { safe->status.setText ("Could not load " + name + ": " + err, juce::dontSendNotification); return; }
        if (safe->onStatus) safe->onStatus ("Loaded AUv3 instrument \"" + name + "\"");
        safe->openEditor();
    });
}

void InstrumentPanel::openEditor()
{
    auto* h = proc.getHostedPlugin();
    if (h == nullptr) return;
    if (pluginWindow != nullptr) { pluginWindow->setVisible (true); pluginWindow->toFront (true); return; }
    juce::AudioProcessorEditor* content = h->hasEditor() ? h->createEditorIfNeeded() : nullptr;
    if (content == nullptr) content = new juce::GenericAudioProcessorEditor (*h);
    pluginWindow = std::make_unique<ClosableWindow> (h->getName(), juce::Colours::black);
    pluginWindow->setUsingNativeTitleBar (true);
    pluginWindow->setContentOwned (content, true);
    pluginWindow->setResizable (content->isResizable(), false);
    pluginWindow->centreWithSize (juce::jmax (300, content->getWidth()), juce::jmax (200, content->getHeight()));
    pluginWindow->setVisible (true);
}

void InstrumentPanel::paint (juce::Graphics& g)
{
    const auto* lf = dynamic_cast<FantasyLookAndFeel*> (&getLookAndFeel());
    if (! compact) drawSection (g, area, "Instrument", lf ? lf->theme() : Themes::all().front(), mobile ? boostOf (*this) : 1.0f);
}

int InstrumentPanel::mobileHeight (int width)
{
    const auto old = getBounds();
    setBounds (old.withWidth (width));
    const int h = layoutMobile (false);
    setBounds (old);
    return h;
}

int InstrumentPanel::layoutMobile (bool apply)
{
    const float bf = boostOf (*this);
    const int b = juce::roundToInt (bf * 10), rowH = juce::roundToInt (40 * bf), gap = 8;
    auto r = getLocalBounds().reduced (6);
    if (apply) area = getLocalBounds();
    const std::vector<FlowItem> items {
        { &pluginBox, 40 * b, nullptr, 1, true }, { &loadBtn, 16 * b },
        { &scanBtn, 22 * b, nullptr, 1, true }, { &browseBtn, 20 * b },
        { &auv3Btn, 20 * b, nullptr, 1, true }, { &aumBtn, 24 * b },
        { &editorBtn, 20 * b, nullptr, 1, true }, { &unloadBtn, 20 * b },
        { &randomPresetBtn, 22 * b, &presetLock, 1, true },
        { &templateLabel, 1000, nullptr, 0.6f, true }, { templates.get(), 30 * b, nullptr, 1, true },
        { &status, 40 * b, nullptr, 3.0f, true } };
    return layoutFlow (r.withTrimmedTop (juce::roundToInt (26 * bf)), items, rowH, gap, apply) + juce::roundToInt (26 * bf) + 12;
}

void InstrumentPanel::resized()
{
    if (mobile && ! compact) { layoutMobile (true); return; }
    if (compact)
    {
        auto r = getLocalBounds();
        auto row1 = r.removeFromTop (30);
        pluginBox.setBounds (row1.removeFromLeft (row1.getWidth() - 120).reduced (2));
        loadBtn.setBounds (row1.reduced (2));
        auto row2 = r.removeFromTop (30);
        presetLock.setBounds (row2.removeFromRight (26).reduced (2, 3));
        const int w = row2.getWidth() / 7;
        scanBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        browseBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        editorBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        unloadBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        auv3Btn.setBounds (row2.removeFromLeft (w).reduced (2));
        aumBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        randomPresetBtn.setBounds (row2.reduced (2));
        status.setBounds (r.reduced (2, 2));
        return;
    }
    area = getLocalBounds().reduced (6);
    auto r = area.reduced (12).withTrimmedTop (18);
    auto row1 = r.removeFromTop (32);
    pluginBox.setBounds (row1.removeFromLeft (460).reduced (2));
    loadBtn.setBounds (row1.removeFromLeft (130).reduced (2));
    scanBtn.setBounds (row1.removeFromLeft (190).reduced (2));
    browseBtn.setBounds (row1.removeFromLeft (160).reduced (2));
    editorBtn.setBounds (row1.removeFromLeft (170).reduced (2));
    unloadBtn.setBounds (row1.removeFromLeft (170).reduced (2));
    r.removeFromTop (10);
    auto row2 = r.removeFromTop (30);
    templateLabel.setBounds (row2.removeFromLeft (150));
    templates->setBounds (row2.removeFromLeft (340).reduced (2));
    row2.removeFromLeft (24);
    randomPresetBtn.setBounds (row2.removeFromLeft (150).reduced (2));
    presetLock.setBounds (row2.removeFromLeft (28).reduced (2, 1));
    row2.removeFromLeft (24);
    auv3Btn.setBounds (row2.removeFromLeft (140).reduced (2));
    aumBtn.setBounds (row2.removeFromLeft (200).reduced (2));
    r.removeFromTop (8);
    status.setBounds (r);
}
} // namespace arp
