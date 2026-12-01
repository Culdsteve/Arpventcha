#include "FxPanel.h"

namespace arp
{
static std::vector<ParamGroupPanel::Group> fxGroups()
{
    return {
        { "EQ", { "fx_eqOn", "fx_eqLowCut", "fx_eqLowGain", "fx_eqMidFreq", "fx_eqMidGain", "fx_eqMidQ", "fx_eqHighGain", "fx_eqHighCut" }, 4 },
        { "Unison", { "fx_uniOn", "fx_uniVoices", "fx_uniDetune", "fx_uniWidth", "fx_uniMix" }, 2 },
        { "Chorus", { "fx_chOn", "fx_chRate", "fx_chDepth", "fx_chMix" }, 2 },
        { "Delay", { "fx_dlOn", "fx_dlSync", "fx_dlPingPong", "fx_dlTime", "fx_dlMs", "fx_dlFeedback", "fx_dlTone", "fx_dlMix" }, 4 },
        { "Reverb", { "fx_rvOn", "fx_rvSize", "fx_rvDamp", "fx_rvWidth", "fx_rvPre", "fx_rvMix" }, 3 },
        { "Output", { "fx_master" }, 1 },
    };
}

FxPanel::FxPanel (ArpventchaProcessor& p) : ParamGroupPanel (p, fxGroups())
{
    eqLabel.setText ("EQ PRESET", juce::dontSendNotification);
    tplLabel.setText ("FX TEMPLATE", juce::dontSendNotification);
    for (auto* l : { &eqLabel, &tplLabel })
    {
        l->setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        header.addAndMakeVisible (*l);
    }
    header.addAndMakeVisible (eqPreset);
    header.addAndMakeVisible (templateBox);

    int id = 1;
    for (auto& e : FxChain::eqPresets()) eqPreset.addItem (e.name, id++);
    eqPreset.setTextWhenNothingSelected ("Choose EQ preset (matched to instrument types)");
    eqPreset.onChange = [this]
    {
        if (eqPreset.getSelectedId() > 0)
        {
            proc.applyEqPreset (eqPreset.getSelectedId() - 1);
            if (onStatus) onStatus ("EQ preset: " + eqPreset.getText());
        }
    };

    templateBox.setTextWhenNothingSelected ("FX templates...");
    templateBox.onChange = [this]
    {
        const int sel = templateBox.getSelectedId();
        templateBox.setSelectedId (0, juce::dontSendNotification);
        if (sel == 1)
        {
            auto* w = new juce::AlertWindow ("Save FX Template", "Template name:", juce::MessageBoxIconType::NoIcon);
            w->addTextEditor ("name", "My Ambient FX");
            w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
            w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
            {
                if (r == 1 && proc.saveFxTemplate (w->getTextEditorContents ("name")))
                {
                    refreshTemplates();
                    if (onStatus) onStatus ("FX template saved");
                }
            }), true);
        }
        else if (sel == 2) ArpventchaProcessor::fxTemplateDir().revealToUser();
        else if (sel >= 100)
        {
            auto files = ArpventchaProcessor::fxTemplateDir().findChildFiles (juce::File::findFiles, false, "*.arfx");
            files.sort();
            if (sel - 100 < files.size() && proc.loadFxTemplate (files[sel - 100]))
                if (onStatus) onStatus ("Loaded FX template " + files[sel - 100].getFileNameWithoutExtension());
        }
    };
    refreshTemplates();
}

void FxPanel::refreshTemplates()
{
    templateBox.clear (juce::dontSendNotification);
    templateBox.addItem ("Save current as template...", 1);
    templateBox.addItem ("Open template folder", 2);
    templateBox.addSeparator();
    auto files = ArpventchaProcessor::fxTemplateDir().findChildFiles (juce::File::findFiles, false, "*.arfx");
    files.sort();
    for (int i = 0; i < files.size(); ++i) templateBox.addItem (files[i].getFileNameWithoutExtension(), 100 + i);
}

void FxPanel::resized()
{
    ParamGroupPanel::resized();
    auto h = header.getLocalBounds();
    eqLabel.setBounds (h.removeFromLeft (84));
    eqPreset.setBounds (h.removeFromLeft (300).reduced (2, 3));
    h.removeFromLeft (20);
    tplLabel.setBounds (h.removeFromLeft (96));
    templateBox.setBounds (h.removeFromLeft (260).reduced (2, 3));
}
} // namespace arp
