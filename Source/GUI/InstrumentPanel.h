#pragma once
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace arp
{
/** Choose between the built-in hybrid synth and a hosted VST3 instrument. */
class InstrumentPanel : public juce::Component, private juce::ChangeListener
{
public:
    explicit InstrumentPanel (ArpventchaProcessor&);
    ~InstrumentPanel() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onStatus;

private:
    ArpventchaProcessor& proc;
    juce::ComboBox pluginBox;
    juce::TextButton scanBtn { "Scan / Manage VST3..." }, browseBtn { "Load .vst3 File..." }, loadBtn { "Load Selected" },
                     editorBtn { "Open Plugin Editor" }, unloadBtn { "Use Built-in Synth" };
    juce::Label status;
    juce::Rectangle<int> area;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::DocumentWindow> pluginWindow, scanWindow;
    juce::Array<juce::PluginDescription> listed;

    void refreshList();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void load (const juce::PluginDescription&);
    void openEditor();
};
} // namespace arp
