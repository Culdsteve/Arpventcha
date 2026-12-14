#include "InstrumentPanel.h"
#include "AuInstruments.h"
#include "SaveFolder.h"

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
                     (juce::Component*) &randomPresetBtn, (juce::Component*) &presetLock, (juce::Component*) &auScanBtn })
        addAndMakeVisible (*c);
    auScanBtn.setTooltip ("Scan this iPhone, iPad or Mac for AUv3 instruments (the instrument apps that AUM, GarageBand and\n"
                          "other hosts load). The ones found are added to the instrument list; pick one to play the generated\n"
                          "MIDI through it, just like a VST3 instrument.");
    auScanBtn.onClick = [this] { scanForAuV3(); };
    if (compact) auScanBtn.setButtonText ("Scan AUv3...");
    status.setFont (juce::Font (juce::FontOptions (15.0f)));
    status.setJustificationType (juce::Justification::topLeft);
    pluginBox.setTextWhenNothingSelected ("Choose a scanned VST3 / AUv3 instrument...");
    pluginBox.setTextWhenNoChoicesAvailable ("No instruments scanned yet - tap Scan for VST3 / Scan for AUv3");

    scanBtn.onClick = [this]
    {
        // Mobile layout, or running on iPhone / iPad: scan inside the page, including the iPhone / iPad folders
        // (remote-screen apps only show the plugin window, not a separate scan window).
        if (mobile || compact || PluginScan::runningOnIPhoneOrIPad()) { scanForVst3(); return; }
        // Desktop layout: the usual scan / manage window, unchanged.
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

    browseBtn.setTooltip ("Pick a .vst3 instrument to load - or pick a folder to scan it (and every folder inside) for VST3 instruments.\n"
                          "Chosen folders are remembered and searched by every Scan for VST3.");
    browseBtn.onClick = [this]
    {
       #if JUCE_MAC
        juce::File vst3Dir ("/Library/Audio/Plug-Ins/VST3");
        if (PluginScan::runningOnIPhoneOrIPad()) vst3Dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
       #elif JUCE_WINDOWS
        const juce::File vst3Dir ("C:\\Program Files\\Common Files\\VST3");
       #else
        const juce::File vst3Dir ("~/.vst3");
       #endif
        juce::Component::SafePointer<InstrumentPanel> safe (this);
       #if ! JUCE_IOS
        // mobile layout / iPhone / iPad hosts: remote-screen apps such as StudioPort show only the plugin window,
        // so browse inside it (start next to Arpventcha, where the host keeps its imported plug-ins)
        if (mobile || compact || PluginScan::runningOnIPhoneOrIPad())
        {
            const auto own = PluginScan::ownBundle();
            const auto start = own != juce::File() ? own.getParentDirectory() : vst3Dir;
            if (SaveFolder::browseInWindow (this, "Choose a .vst3 instrument, or a folder to scan", start,
                                            [safe] (const juce::File& f) { if (safe != nullptr) safe->loadOrScan (f); }))
                return;
        }
       #endif
        chooser = std::make_unique<juce::FileChooser> ("Load a VST3 instrument, or choose a folder to scan", vst3Dir, "*.vst3");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::canSelectDirectories,
            [safe] (const juce::FileChooser& fc)
            {
                if (safe != nullptr) safe->loadOrScan (fc.getResult());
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
    vst3Finder.reset();
    proc.knownPlugins.removeChangeListener (this);
    proc.removeChangeListener (this);
    pluginWindow.reset();
}

void InstrumentPanel::loadOrScan (const juce::File& f)
{
    if (f == juce::File()) return;
    if (f.isDirectory() && ! f.hasFileExtension ("vst3"))
    {
        // a folder: remember it and scan it (and everything inside) first
        PluginScan::addExtraFolder (f);
        scanForVst3 ({ { "Your folder", f, 8 } });
        return;
    }
    juce::OwnedArray<juce::PluginDescription> found;
    proc.knownPlugins.removeFromBlacklist (f.getFullPathName());
    for (auto* fmt : proc.formatManager.getFormats())
        if (fmt->fileMightContainThisPluginType (f.getFullPathName()))
            proc.knownPlugins.scanAndAddFile (f.getFullPathName(), false, found, *fmt);
    if (found.isEmpty())
    {
        auto why = f.hasFileExtension ("vst3") ? PluginScan::vst3Problem (f) : juce::String ("not a .vst3 instrument");
        status.setText ("Could not load " + f.getFileName() + (why.isNotEmpty() ? ": " + why : juce::String()), juce::dontSendNotification);
        return;
    }
    proc.saveKnownPlugins();
    load (*found.getFirst());
}

void InstrumentPanel::refreshList()
{
    listed.clear();
    pluginBox.clear (juce::dontSendNotification);
    int id = 1;
    for (auto& d : proc.knownPlugins.getTypes())
    {
        if (d.name.startsWithIgnoreCase ("Arpventcha")) continue;   // never load Arpventcha into itself
        listed.add (d);
        pluginBox.addItem (d.name + "  -  " + d.manufacturerName + (d.pluginFormatName == "AUv3" ? "  (AUv3)" : "")
                               + (d.isInstrument ? "" : "  (effect)"), id++);
    }
}

void InstrumentPanel::changeListenerCallback (juce::ChangeBroadcaster* src)
{
    if (src == &proc.knownPlugins) { proc.saveKnownPlugins(); refreshList(); }
    if (auto* h = proc.getHostedPlugin())
        status.setText ("Instrument: " + (h->getPluginDescription().pluginFormatName == "AUv3" ? juce::String ("AUv3") : juce::String ("VST3"))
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
   #if JUCE_IOS
    // iPhone / iPad app: VST3 plugins cannot run on iOS; AUv3 instruments are scanned and hosted like AUM does
    if (proc.getHostedPlugin() == nullptr)
        status.setText ("Instrument: built-in Hybrid Synth (preset \"" + proc.currentPresetName + "\").\n"
                        "Tap Scan for AUv3 to play your AUv3 synths (the ones AUM and Cubasis show).\n"
                        "VST3 plugins cannot run on iPhone / iPad.",
                        juce::dontSendNotification);
    for (auto* b : { (juce::Component*) &scanBtn, (juce::Component*) &browseBtn })
        b->setEnabled (false);
   #elif ! JUCE_PLUGINHOST_VST3
    // phones and tablets cannot run VST3 plugins: the page keeps the instrument templates and says why
    status.setText ("VST3 instruments only run in the Windows, macOS and Linux versions of Arpventcha.\n"
                    "On this device Arpventcha plays its built-in Hybrid Synth (preset \"" + proc.currentPresetName + "\").\n"
                    "Choose sounds in the Synth tab; instrument templates below still work.",
                    juce::dontSendNotification);
    for (auto* b : { (juce::Component*) &pluginBox, (juce::Component*) &scanBtn, (juce::Component*) &browseBtn, (juce::Component*) &loadBtn })
        b->setEnabled (false);
   #endif
    if (! canScanAuInstruments())
    {
        auScanBtn.setEnabled (false);
        auScanBtn.setTooltip ("AUv3 instruments load on iPhone, iPad and Mac (Arpventcha / Arpventcha Mobile for macOS)");
    }
    if (vst3Finder != nullptr) scanBtn.setEnabled (false);
    editorBtn.setEnabled (proc.getHostedPlugin() != nullptr);
    randomPresetBtn.setEnabled (proc.getHostedPlugin() != nullptr);
    presetLock.setToggleState (proc.isLocked ("vstPreset"), juce::dontSendNotification);
    unloadBtn.setEnabled (proc.getHostedPlugin() != nullptr);
}

void InstrumentPanel::load (const juce::PluginDescription& d)
{
    if (d.pluginFormatName == "AUv3") { loadAsync (d); return; }   // AUv3 instruments are created asynchronously
    pluginWindow.reset();
    juce::String err;
    if (proc.loadHostedPlugin (d, err))
    {
        if (onStatus) onStatus ("Loaded VST3 instrument \"" + d.name + "\"");
        openEditor();
    }
    else status.setText ("Could not load " + d.name + ": " + err, juce::dontSendNotification);
}

void InstrumentPanel::scanForAuV3()
{
    if (auScanning) return;
    auScanning = true;
    auScanBtn.setEnabled (false);
    const juce::String where = PluginScan::runningOnIPhoneOrIPad() ? "this iPhone / iPad" : "this device";
    status.setText ("Scanning " + where + " for AUv3 instruments...", juce::dontSendNotification);
    if (onStatus) onStatus ("Scanning " + where + " for AUv3 instruments...");
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    scanAuInstruments ([safe, where] (std::vector<AuInstrument> found)
    {
        if (safe == nullptr) return;
        safe->auScanning = false;
        safe->auScanBtn.setEnabled (true);
        // Arpventcha itself is not an instrument to load into Arpventcha
        const auto before = found.size();
        found.erase (std::remove_if (found.begin(), found.end(), [] (const AuInstrument& a)
                     { return juce::String (juce::CharPointer_UTF8 (a.name.c_str())).containsIgnoreCase ("Arpventcha"); }),
                     found.end());
        const bool onlySelf = found.empty() && before > 0;

        // keep the instrument list in step with what is installed: replace the AUv3 entries
        auto& known = safe->proc.knownPlugins;
        for (auto& t : known.getTypes())
            if (t.pluginFormatName == "AUv3") known.removeType (t);
        for (auto& a : found)
        {
            juce::PluginDescription d;
            d.pluginFormatName = "AUv3";
            d.fileOrIdentifier = juce::String (juce::CharPointer_UTF8 (a.identifier.c_str()));
            d.name = d.descriptiveName = juce::String (juce::CharPointer_UTF8 (a.name.c_str()));
            d.manufacturerName = juce::String (juce::CharPointer_UTF8 (a.manufacturer.c_str()));
            d.category = a.isV3 ? "AUv3" : "AU";
            d.isInstrument = true;
            d.numOutputChannels = 2;
            known.addType (d);
        }
        safe->proc.saveKnownPlugins();
        safe->refreshList();

        int v3 = 0;
        for (auto& a : found) v3 += a.isV3 ? 1 : 0;
       #if JUCE_IOS
        const bool macPluginOnMobile = false;
       #else
        const bool macPluginOnMobile = PluginScan::runningOnIPhoneOrIPad();
       #endif
        const juce::String msg = found.empty()
            ? (macPluginOnMobile || onlySelf
                   ? juce::String ("Only Arpventcha itself is visible here: this host (e.g. StudioPort) shows a Mac plugin only the plugins it "
                                   "imported, not the iPhone / iPad AUv3 apps. For AUv3 instruments use the Arpventcha iOS app (it hosts "
                                   "them like AUM / Cubasis); for Spire and other imported Mac plugins tap Scan for VST3.")
                   : "No AUv3 instruments found on " + where + ". Install an AUv3 instrument app (the kind AUM or GarageBand loads), "
                     "open it once, then tap Scan for AUv3 again.")
            : "Found " + juce::String ((int) found.size()) + " Audio Unit instrument" + (found.size() == 1 ? "" : "s")
              + " (" + juce::String (v3) + " AUv3) on " + where + ". Pick one from the menu or from the instrument list.";
        safe->status.setText (msg, juce::dontSendNotification);
        if (safe->onStatus) safe->onStatus (msg);
        if (! found.empty()) safe->showAuMenu (found);
    });
}

void InstrumentPanel::showAuMenu (const std::vector<AuInstrument>& shown)
{
    juce::PopupMenu m;
    m.addSectionHeader ("Audio Unit instruments found (" + juce::String ((int) shown.size()) + ")");
    juce::String lastMaker;
    juce::PopupMenu sub;
    bool started = false;
    auto flush = [&]
    {
        if (started) m.addSubMenu (lastMaker.isNotEmpty() ? lastMaker : juce::String ("Other"), sub);
        sub = {};
    };
    for (size_t i = 0; i < shown.size(); ++i)
    {
        const juce::String maker (juce::CharPointer_UTF8 (shown[i].manufacturer.c_str()));
        if (! started || maker != lastMaker) { flush(); lastMaker = maker; started = true; }
        sub.addItem ((int) i + 1, juce::String (juce::CharPointer_UTF8 (shown[i].name.c_str())) + (shown[i].isV3 ? "  (AUv3)" : "  (AU)"));
    }
    flush();
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&auScanBtn), [safe, shown] (int r)
    {
        if (safe == nullptr || r <= 0 || r > (int) shown.size()) return;
        const auto& a = shown[(size_t) r - 1];
        juce::PluginDescription d;
        d.pluginFormatName = "AUv3";
        d.fileOrIdentifier = juce::String (juce::CharPointer_UTF8 (a.identifier.c_str()));
        d.name = d.descriptiveName = juce::String (juce::CharPointer_UTF8 (a.name.c_str()));
        d.manufacturerName = juce::String (juce::CharPointer_UTF8 (a.manufacturer.c_str()));
        d.category = a.isV3 ? "AUv3" : "AU";
        d.isInstrument = true;
        safe->loadAsync (d);
    });
}

juce::AudioPluginFormat* InstrumentPanel::vst3Format() const
{
    for (auto* f : proc.formatManager.getFormats())
        if (f->getName() == "VST3") return f;
    return nullptr;
}

void InstrumentPanel::scanForVst3 (std::vector<PluginScan::Place> extraPlaces)
{
    auto* fmt = vst3Format();
    if (fmt == nullptr || vst3Finder != nullptr) return;
    auto places = PluginScan::vst3Places (fmt->getDefaultLocationsToSearch());
    places.insert (places.begin(), extraPlaces.begin(), extraPlaces.end());
    scanBtn.setEnabled (false);
    const juce::String where = PluginScan::runningOnIPhoneOrIPad() ? "this iPhone / iPad" : "this computer";
    if (onStatus) onStatus ("Scanning " + where + " for VST3 instruments...");
    juce::Component::SafePointer<InstrumentPanel> safe (this);
    vst3Finder = std::make_unique<PluginScan::Vst3Finder> (std::move (places),
        [safe] (const juce::String& place)
        {
            if (safe != nullptr) safe->status.setText ("Scanning for VST3 instruments...\n" + place, juce::dontSendNotification);
        },
        [safe] (PluginScan::Found found, int searched, bool timedOut)
        {
            if (safe == nullptr) return;
            auto job = std::make_shared<Vst3Check>();
            job->found = std::move (found);
            job->placesSearched = searched;
            job->timedOut = timedOut;
            safe->addVst3Files (job);
        });
}

void InstrumentPanel::addVst3Files (std::shared_ptr<Vst3Check> job)
{
    auto* fmt = vst3Format();
    const auto& files = job->found.vst3;
    if (fmt != nullptr && job->index < files.size())
    {
        // one file per message-loop turn, so the page stays responsive while the plugins are checked
        const auto path = files[job->index];
        const juce::File file (path);
        status.setText ("Checking VST3 " + juce::String (job->index + 1) + " of " + juce::String (files.size()) + ":\n"
                            + file.getFileName(), juce::dontSendNotification);
        if (! proc.knownPlugins.isListingUpToDate (path, *fmt))
        {
            // a file that failed before is tried again (it may have been fixed or replaced)
            proc.knownPlugins.removeFromBlacklist (path);
            juce::OwnedArray<juce::PluginDescription> found;
            proc.knownPlugins.scanAndAddFile (path, false, found, *fmt);
            job->added += found.size();
            if (found.isEmpty() && file.getFileNameWithoutExtension() != "Arpventcha")
            {
                auto why = PluginScan::vst3Problem (file);
                if (why.isEmpty()) why = "it did not load in this host (it may need its own installer or licence, "
                                         "or an Apple-silicon / iOS-compatible build)";
                job->failed.add (file.getFileNameWithoutExtension() + ": " + why);
            }
        }
        ++job->index;
        juce::Component::SafePointer<InstrumentPanel> safe (this);
        juce::MessageManager::callAsync ([safe, job] { if (safe != nullptr) safe->addVst3Files (job); });
        return;
    }
    vst3Finder.reset();
    scanBtn.setEnabled (true);
    proc.saveKnownPlugins();
    refreshList();
    int vst3Count = 0;
    for (auto& t : proc.knownPlugins.getTypes()) vst3Count += t.pluginFormatName == "VST3" ? 1 : 0;
    juce::String msg = files.isEmpty()
        ? "No .vst3 files found (" + juce::String (job->placesSearched) + " places searched"
              + (job->timedOut ? ", stopped at the time limit" : "") + "). Put .vst3 instruments in a folder (e.g. Files > On My "
              "iPhone / iPad), then tap Load .vst3... and choose that folder."
        : "VST3 scan: " + juce::String (files.size()) + " .vst3 file" + (files.size() == 1 ? "" : "s") + " in "
              + juce::String (job->placesSearched) + " places" + (job->added > 0 ? ", " + juce::String (job->added) + " new" : juce::String())
              + (job->timedOut ? " (stopped at the time limit)" : "") + ". " + juce::String (vst3Count)
              + " VST3 plugins in the list - choose one and tap Load Selected.";
    // found, but not usable: say so, so "not found" and "found but would not load" can be told apart
    if (! job->failed.isEmpty())
        msg << "\nFound but could not load: " << job->failed.joinIntoString ("; ");
    auto names = [] (const juce::StringArray& paths)
    {
        juce::StringArray n;
        for (auto& p : paths)
            if (juce::File (p).getFileNameWithoutExtension() != "Arpventcha") n.addIfNotAlreadyThere (juce::File (p).getFileNameWithoutExtension());
        return n;
    };
    const auto comps = names (job->found.components), vst2 = names (job->found.vst2);
    if (! comps.isEmpty())
        msg << "\nAU (.component) found: " << comps.joinIntoString (", ")
            << " - Audio Units are loaded by the host app itself; use its .vst3 version here, or Scan for AUv3.";
    if (! vst2.isEmpty())
        msg << "\nVST2 (.vst) found: " << vst2.joinIntoString (", ") << " - VST2 is not supported; use the plugin's VST3 version.";
    status.setText (msg, juce::dontSendNotification);
    if (onStatus) onStatus (msg.upToFirstOccurrenceOf ("\n", false, false));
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
        safe->changeListenerCallback (nullptr);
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
        { &auScanBtn, 22 * b, nullptr, 1, true },
        { &editorBtn, 20 * b, nullptr, 1, true }, { &unloadBtn, 20 * b },
        { &randomPresetBtn, 22 * b, &presetLock, 1, true },
        { &templateLabel, 1000, nullptr, 0.6f, true }, { templates.get(), 30 * b, nullptr, 1, true },
        { &status, 40 * b, nullptr, 3.0f, true } };
    return layoutFlow (r.withTrimmedTop (juce::roundToInt (26 * bf)), items, rowH, gap, apply) + juce::roundToInt (26 * bf) + 12;
}

void InstrumentPanel::resized()
{
    if (! compact) scanBtn.setButtonText (mobile ? "Scan for VST3..." : "Scan / Manage VST3...");
    if (mobile && ! compact) { layoutMobile (true); return; }
    if (compact)
    {
        auto r = getLocalBounds();
        auto row1 = r.removeFromTop (30);
        pluginBox.setBounds (row1.removeFromLeft (row1.getWidth() - 120).reduced (2));
        loadBtn.setBounds (row1.reduced (2));
        auto row2 = r.removeFromTop (30);
        presetLock.setBounds (row2.removeFromRight (26).reduced (2, 3));
        const int w = row2.getWidth() / 6;
        scanBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        browseBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        editorBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        unloadBtn.setBounds (row2.removeFromLeft (w).reduced (2));
        auScanBtn.setBounds (row2.removeFromLeft (w).reduced (2));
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
    auScanBtn.setBounds (row2.removeFromLeft (180).reduced (2));
    r.removeFromTop (8);
    status.setBounds (r);
}
} // namespace arp
