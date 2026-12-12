#pragma once
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace arp
{
/** Lays out APVTS parameters as titled groups of knobs, combos and toggles. */
class ParamGroupPanel : public juce::Component
{
public:
    struct Group { juce::String title; juce::StringArray ids; int columns; };
    ParamGroupPanel (ArpventchaProcessor&, std::vector<Group>);
    void resized() override;
    void paint (juce::Graphics&) override;
    int headerHeight = 34;

    /** Mobile layout: header controls wrap into big rows, groups wrap into rows of big knobs (the page scrolls). */
    bool mobile = false;
    int mobileHeight (int width);

protected:
    ArpventchaProcessor& proc;
    juce::Component header;   // subclasses put preset / template controls here
    /** The header controls for the mobile layout, in order (subclasses fill this). */
    virtual std::vector<FlowItem> mobileHeaderItems() { return {}; }
    int layoutMobile (bool apply);

private:
    struct Item
    {
        std::unique_ptr<LabeledKnob> knob;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::Label> comboLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAtt;
        std::unique_ptr<ParamToggle> toggle;
    };
    std::vector<Group> groups;
    std::vector<std::vector<Item>> items;
    std::vector<juce::Rectangle<int>> groupBounds;
};

class SynthPanel : public ParamGroupPanel, private juce::ChangeListener
{
public:
    explicit SynthPanel (ArpventchaProcessor&);
    ~SynthPanel() override;
    void resized() override;
protected:
    std::vector<FlowItem> mobileHeaderItems() override;
public:
    void refreshPresetList();
    std::function<void (const juce::String&)> onStatus;

private:
    juce::ComboBox presetBox, randomCategory, templateBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, randomBtn { "Random Preset" }, savePresetBtn { "Save Preset" };
    juce::Label presetLabel, templateLabel;
    std::vector<SynthPreset> presets;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void loadPresetIndex (int);
    void refreshTemplates();
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace arp
