#pragma once
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SaveFolder.h"

namespace arp
{
/** Clip library + chain builder. The chain is conformed to the first clip's key, scale and BPM. */
class PatternPanel : public juce::Component, private juce::ChangeListener
{
public:
    explicit PatternPanel (ArpventchaProcessor&);
    ~PatternPanel() override;
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void (const juce::String&)> onStatus;
    void refresh();

    /** Mobile layout: library, chain and context stacked, with big buttons and list rows. */
    bool mobile = false;
    int mobileHeight (int width);

private:
    int layoutMobile (bool apply);
    struct LibModel : juce::ListBoxModel
    {
        PatternPanel& o;
        explicit LibModel (PatternPanel& p) : o (p) {}
        int getNumRows() override { return (int) o.proc.library.size(); }
        void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
        juce::var getDragSourceDescription (const juce::SparseSet<int>&) override { return "clips"; }
    };
    struct ChainModel : juce::ListBoxModel
    {
        PatternPanel& o;
        explicit ChainModel (PatternPanel& p) : o (p) {}
        int getNumRows() override { return (int) o.proc.chain.size(); }
        void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    };

    ArpventchaProcessor& proc;
    LibModel libModel { *this };
    ChainModel chainModel { *this };
    juce::ListBox libList { "Library", &libModel }, chainList { "Chain", &chainModel };

    juce::TextButton saveClip { "Save Current Clip" }, loadClip { "Load To Sequencer" }, deleteClip { "Delete" },
                     selectBtn { "Select" }, selectAll { "Select All" }, addToChain { "Add Selected  >>" },
                     up { "Up" }, down { "Down" }, remove { "Remove" }, repPlus { "Repeat +" }, repMinus { "Repeat -" },
                     clearChain { "Clear" }, build { "Build Chain" }, addSeq { "+ Add Sequencer to Chain" },
                     exportMidi { "MIDI" }, exportMp3 { "MP3" }, exportWav { "WAV" };
    IconButton chainPlay { IconButton::Play, "Play the chain (the sequencer clip is left untouched)" },
               chainStop { IconButton::Stop, "Stop the chain and return to the sequencer clip" };
    juce::Label exportLabel { {}, "Export chain:" };
    std::unique_ptr<juce::FileChooser> chooser;
    void exportChain (const juce::String& ext);
    juce::ComboBox keyBox, scaleBox, progBox;
    juce::Slider bpm;
    juce::Label chainInfo;
    juce::Rectangle<int> libArea, chainArea, ctxArea;

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void status (const juce::String& s) { if (onStatus) onStatus (s); }
    void applyChainContext();
};
} // namespace arp
