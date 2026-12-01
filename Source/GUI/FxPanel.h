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
private:
    juce::Label eqLabel, tplLabel;
    juce::ComboBox eqPreset, templateBox;
    void refreshTemplates();
};
} // namespace arp
