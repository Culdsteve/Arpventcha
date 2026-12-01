#include "InstrumentPanel.h"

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

InstrumentPanel::InstrumentPanel (ArpventchaProcessor& p) : proc (p)
{
    for (auto* c : { (juce::Component*) &pluginBox, (juce::Component*) &scanBtn, (juce::Component*) &browseBtn,
                     (juce::Component*) &loadBtn, (juce::Component*) &editorBtn, (juce::Component*) &unloadBtn, (juce::Component*) &status })
        addAndMakeVisible (*c);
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
        chooser = std::make_unique<juce::FileChooser> ("Load a VST3 instrument",
            juce::File ("C:\\Program Files\\Common Files\\VST3"), "*.vst3");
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
        status.setText ("Track instrument: VST3  \"" + h->getName() + "\"\nThe generated MIDI drives this plugin; FX chain still applies.",
                        juce::dontSendNotification);
    else
        status.setText ("Track instrument: built-in Hybrid Synth (subtractive + FM + physical model + choir).\n"
                        "Load a VST3 instrument to play the arps/motifs with it instead.", juce::dontSendNotification);
    editorBtn.setEnabled (proc.getHostedPlugin() != nullptr);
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
    drawSection (g, area, "Track instrument", lf ? lf->theme() : Themes::all().front());
}

void InstrumentPanel::resized()
{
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
    status.setBounds (r);
}
} // namespace arp
