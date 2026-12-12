#pragma once
#include "SynthPanel.h"

namespace arp
{
class FxPanel : public ParamGroupPanel
{
public:
    explicit FxPanel (ArpventchaProcessor&);
    void resized() override;
    std::function<void (const juce::String&)> onStatus;
protected:
    std::vector<FlowItem> mobileHeaderItems() override;
private:
    juce::Label eqLabel, tplLabel;
    juce::ComboBox eqPreset, templateBox;
    void refreshTemplates();
};

/** Mixer tab: ear-safety mastering chain with presets and a gain-reduction readout. */
class MixerPanel : public ParamGroupPanel, private juce::Timer, private juce::ChangeListener
{
public:
    explicit MixerPanel (ArpventchaProcessor&);
    ~MixerPanel() override;
    void resized() override;
    std::function<void (const juce::String&)> onStatus;
protected:
    std::vector<FlowItem> mobileHeaderItems() override;
private:
    juce::Label presetLabel, descLabel, grLabel;
    juce::ComboBox presetBox;
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
};
} // namespace arp
