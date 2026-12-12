#pragma once
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SaveFolder.h"

namespace arp
{
/** Batch tab: generate N random files (current settings), plus export key / octave for every export. */
class BatchPanel : public juce::Component, private juce::ChangeListener
{
public:
    explicit BatchPanel (ArpventchaProcessor&);
    ~BatchPanel() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onStatus;

    /** Mobile layout: everything in big wrapping rows. */
    bool mobile = false;
    int mobileHeight (int width);

private:
    int layoutMobile (bool apply);
    class Job;
    ArpventchaProcessor& proc;
    juce::Label countLabel { {}, "Number of files" }, typeLabel { {}, "File type" }, keyLabel { {}, "Export key" },
                octLabel { {}, "Export octave" }, folderLabel, info;
    juce::ComboBox countBox, typeBox, keyBox, octBox;
    juce::TextButton diceBtn { "DICE EACH FILE" }, chooseBtn { "Choose Folder..." }, openBtn { "Open Folder" },
                     generateBtn { "Generate Batch" };
    SaveFolder::Target target;   // where the files end up (a folder, or an Android document tree)
    juce::File jobDir;           // where the running job writes (the folder itself, or a temporary folder)
    juce::Rectangle<int> batchArea, exportArea;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<Job> job;

    void start();
    void finished (int written, int requested, bool cancelled);
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void status (const juce::String& s) { if (onStatus) onStatus (s); }
};
} // namespace arp
