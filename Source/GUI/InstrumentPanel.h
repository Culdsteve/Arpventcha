#pragma once
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "AuInstruments.h"
#include "PluginScan.h"

namespace arp
{
/** Save / load instrument templates: the built-in synth preset or the VST3 instrument + patch. */
class InstrumentTemplateBox : public juce::ComboBox
{
public:
    explicit InstrumentTemplateBox (ArpventchaProcessor&);
    void refresh();
    std::function<void (const juce::String&)> onStatus;
private:
    ArpventchaProcessor& proc;
    void picked();
};

/** Choose between the built-in hybrid synth and a hosted VST3 instrument. */
class InstrumentPanel : public juce::Component, private juce::ChangeListener
{
public:
    InstrumentPanel (ArpventchaProcessor&, bool compact = false);
    ~InstrumentPanel() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onStatus;

    /** Mobile layout: big buttons in wrapping rows. */
    bool mobile = false;
    int mobileHeight (int width);

private:
    ArpventchaProcessor& proc;
    const bool compact;
    int layoutMobile (bool apply);
    std::unique_ptr<InstrumentTemplateBox> templates;
    juce::Label templateLabel { {}, "Instrument template:" };
    juce::ComboBox pluginBox;
    juce::TextButton scanBtn { "Scan / Manage VST3..." }, browseBtn { "Load .vst3 File..." }, loadBtn { "Load Selected" },
                     editorBtn { "Open Plugin Editor" }, unloadBtn { "Use Built-in Synth" }, randomPresetBtn { "Random Preset" },
                     auScanBtn { "Scan for AUv3..." };
    LockButton presetLock;   // closed: the big dice keeps the VST3's preset
    juce::Label status;
    juce::Rectangle<int> area;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::DocumentWindow> pluginWindow, scanWindow;
    std::unique_ptr<PluginScan::Vst3Finder> vst3Finder;
    bool auScanning = false;
    juce::Array<juce::PluginDescription> listed;

    void refreshList();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void load (const juce::PluginDescription&);
    /** Scan for AUv3: finds the AUv3 instruments installed on this iPhone, iPad or Mac, adds them to the
        instrument list and opens a menu (grouped by maker) to load one, the same way a VST3 is loaded. */
    void scanForAuV3();
    void showAuMenu (const std::vector<AuInstrument>&);
    /** Scan for VST3: searches the VST3 folders and the iPhone / iPad file structure (see PluginScan),
        then checks each .vst3 found and adds the instruments to the list. extraPlaces: searched first. */
    void scanForVst3 (std::vector<PluginScan::Place> extraPlaces = {});
    /** A .vst3 file / bundle: add it and load it; a folder: remember it and scan it. */
    void loadOrScan (const juce::File&);
    struct Vst3Check
    {
        PluginScan::Found found;
        int index = 0, added = 0, placesSearched = 0;
        bool timedOut = false;
        juce::StringArray failed;   // "Name: reason"
    };
    void addVst3Files (std::shared_ptr<Vst3Check>);
    juce::AudioPluginFormat* vst3Format() const;
    void loadAsync (const juce::PluginDescription&);
    void openEditor();
};
} // namespace arp
