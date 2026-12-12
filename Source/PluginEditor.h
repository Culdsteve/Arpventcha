#pragma once
#include "PluginProcessor.h"
#include "GUI/Themes.h"

class MainView;

/** Scalable editor: the whole UI is laid out at a fixed base size and scaled with an affine transform. */
class ArpventchaEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr int baseW = 1600, baseH = 1000;

    explicit ArpventchaEditor (ArpventchaProcessor&);
    ~ArpventchaEditor() override;
    void resized() override;
    void paint (juce::Graphics&) override;

    void setScale (float s);
    void toggleMaximize();
    void applyTheme (const juce::String& name);
    /** Desktop layout (fixed 1600 x 1000 design, scaled) or mobile layout (pages, big touch controls, any aspect ratio). */
    void setMobileLayout (bool);
    bool isMobileLayout() const;
    /** Mobile layout design width: the view is laid out this wide and scaled to the screen, so everything is large. */
    static constexpr int mobileLandscapeW = 960, mobilePortraitW = 540;
    arp::FantasyLookAndFeel& getLnf() { return lnf; }

private:
    ArpventchaProcessor& proc;
    arp::FantasyLookAndFeel lnf;
    std::unique_ptr<MainView> view;
    juce::Rectangle<int> restoreBounds;
    float restoreScale = 1.0f;
    bool maximized = false;
    void applySizeLimits();
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpventchaEditor)
};
