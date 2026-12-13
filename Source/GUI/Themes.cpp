#include "Themes.h"

namespace arp
{
namespace Themes
{
static Theme make (const char* n, juce::uint32 bg, juce::uint32 panel, juce::uint32 panel2, juce::uint32 outline,
                   juce::uint32 accent, juce::uint32 accent2, juce::uint32 text, juce::uint32 textDim,
                   juce::uint32 note, juce::uint32 playhead, bool light = false)
{
    Theme t;
    t.name = n;
    t.bg = juce::Colour (bg); t.panel = juce::Colour (panel); t.panel2 = juce::Colour (panel2);
    t.outline = juce::Colour (outline); t.accent = juce::Colour (accent); t.accent2 = juce::Colour (accent2);
    t.text = juce::Colour (text); t.textDim = juce::Colour (textDim);
    t.note = juce::Colour (note); t.noteSel = t.note.brighter (0.6f).withMultipliedSaturation (0.6f);
    t.playhead = juce::Colour (playhead);
    t.gridBar = light ? t.text.withAlpha (0.35f) : t.text.withAlpha (0.28f);
    t.gridBeat = t.text.withAlpha (light ? 0.18f : 0.12f);
    t.gridStep = t.text.withAlpha (light ? 0.07f : 0.05f);
    t.rowBlack = light ? juce::Colour (0x14000000) : juce::Colour (0x26000000);
    t.danger = juce::Colour (0xffe0425a);
    return t;
}

const std::vector<Theme>& all()
{
    static const std::vector<Theme> v {
        make ("Elven Dusk",      0xff17142a, 0xff221d3d, 0xff2d2650, 0xff3f3770, 0xff8f7bff, 0xff45e0c8, 0xffeeeaff, 0xff9c95c4, 0xff7d6bf0, 0xff45e0c8),
        make ("Frost Crystal",   0xff0e1a24, 0xff15283a, 0xff1c3550, 0xff2c4d6d, 0xff7fd8ff, 0xffd6f4ff, 0xffeaf8ff, 0xff86a9c2, 0xff5fc4f2, 0xffffffff),
        make ("Ember Forge",     0xff1a0f0c, 0xff2a1712, 0xff38201a, 0xff5a3226, 0xffff7a3d, 0xffffc857, 0xfffff0e6, 0xffc49a85, 0xffff6a2b, 0xffffd166),
        make ("Verdant Grove",   0xff0f1a12, 0xff17281b, 0xff203724, 0xff345a3b, 0xff7ed957, 0xffe8c766, 0xffeefbe9, 0xff95b79a, 0xff5fbf45, 0xffe8c766),
        make ("Arcane Midnight", 0xff0a0b1f, 0xff12143a, 0xff1b1e52, 0xff2c3080, 0xffd45cff, 0xff4cc9ff, 0xfff3eaff, 0xff8e8cc8, 0xffb44cf0, 0xff4cc9ff),
        make ("Abyssal Tide",    0xff061419, 0xff0b2129, 0xff112e39, 0xff1c4a5a, 0xff2ee6c9, 0xff5aa9ff, 0xffe6fffb, 0xff7fb0ab, 0xff1fc9ae, 0xff5aa9ff),
        make ("Shadowfell",      0xff121212, 0xff1d1d1f, 0xff27272b, 0xff3d3d44, 0xffd23c4b, 0xffb0b0c0, 0xfff0f0f0, 0xff9a9aa6, 0xffc0303e, 0xffffffff),
        make ("Parchment",       0xfff1e6cf, 0xffe6d6b5, 0xffd9c59c, 0xffb39b6b, 0xff8a4b1f, 0xff2f6b5a, 0xff2b1d0e, 0xff6d5a3f, 0xff9c5a2a, 0xff2f6b5a, true),
    };
    return v;
}

const Theme& byName (const juce::String& n)
{
    for (auto& t : all()) if (t.name == n) return t;
    return all().front();
}
} // namespace Themes

FantasyLookAndFeel::FantasyLookAndFeel() { setTheme (Themes::all().front()); }

juce::Font FantasyLookAndFeel::titleFont (float h)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), h, juce::Font::bold | juce::Font::italic));
}

void FantasyLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    using namespace juce;
    auto scheme = LookAndFeel_V4::ColourScheme (t.bg, t.panel, t.panel2, t.outline, t.text, t.accent, t.bg, t.accent2, t.text);
    setColourScheme (scheme);
    setColour (ResizableWindow::backgroundColourId, t.bg);
    setColour (TextButton::buttonColourId, t.panel2);
    setColour (TextButton::buttonOnColourId, t.accent);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.bg.getPerceivedBrightness() > 0.5f ? t.bg : Colours::white);
    setColour (ComboBox::backgroundColourId, t.panel2);
    setColour (ComboBox::outlineColourId, t.outline);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::arrowColourId, t.accent);
    setColour (PopupMenu::backgroundColourId, t.panel);
    setColour (PopupMenu::textColourId, t.text);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Label::textColourId, t.text);
    setColour (Slider::rotarySliderFillColourId, t.accent);
    setColour (Slider::rotarySliderOutlineColourId, t.panel2);
    setColour (Slider::thumbColourId, t.accent2);
    setColour (Slider::trackColourId, t.accent);
    setColour (Slider::backgroundColourId, t.panel2);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, t.panel2.withAlpha (0.6f));
    setColour (TextEditor::backgroundColourId, t.panel2);
    setColour (TextEditor::textColourId, t.text);
    setColour (TextEditor::outlineColourId, t.outline);
    setColour (TextEditor::focusedOutlineColourId, t.accent);
    setColour (ListBox::backgroundColourId, t.panel);
    setColour (ListBox::textColourId, t.text);
    setColour (TabbedComponent::backgroundColourId, t.panel);
    setColour (TabbedComponent::outlineColourId, t.outline);
    setColour (TabbedButtonBar::tabOutlineColourId, t.outline);
    setColour (TabbedButtonBar::frontOutlineColourId, t.accent);
    setColour (ScrollBar::thumbColourId, t.accent.withAlpha (0.6f));
    setColour (ToggleButton::textColourId, t.text);
    setColour (ToggleButton::tickColourId, t.accent);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent);
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent2.withAlpha (0.4f));
    setColour (AlertWindow::backgroundColourId, t.panel);
    setColour (AlertWindow::textColourId, t.text);
    setColour (DocumentWindow::backgroundColourId, t.bg);
}

void FantasyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    using namespace juce;
    auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (4);
    const float r = jmin (b.getWidth(), b.getHeight()) / 2.0f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);
    const float lw = jmax (2.5f, r * 0.16f);

    // body
    ColourGradient grad (t.panel2.brighter (0.25f), c.x, c.y - r, t.panel2.darker (0.4f), c.x, c.y + r, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);
    g.setColour (t.outline);
    g.drawEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 1.0f);

    Path track;
    track.addCentredArc (c.x, c.y, r - lw * 0.5f, r - lw * 0.5f, 0, start, end, true);
    g.setColour (t.panel2.darker (0.3f));
    g.strokePath (track, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    val.addCentredArc (c.x, c.y, r - lw * 0.5f, r - lw * 0.5f, 0, start, ang, true);
    const auto col = s.isEnabled() ? t.accent : t.textDim;
    g.setColour (col.withAlpha (0.25f));
    g.strokePath (val, PathStrokeType (lw * 2.2f, PathStrokeType::curved, PathStrokeType::rounded)); // glow
    g.setColour (col);
    g.strokePath (val, PathStrokeType (lw, PathStrokeType::curved, PathStrokeType::rounded));

    Path ptr;
    ptr.addRoundedRectangle (-lw * 0.35f, -r * 0.68f, lw * 0.7f, r * 0.42f, lw * 0.3f);
    g.setColour (t.accent2);
    g.fillPath (ptr, AffineTransform::rotation (ang).translated (c.x, c.y));
}

void FantasyLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minP, float maxP,
                                           juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minP, maxP, style, s);
        return;
    }
    using namespace juce;
    const bool horiz = style == Slider::LinearHorizontal;
    auto b = Rectangle<int> (x, y, w, h).toFloat();
    auto track = horiz ? b.withSizeKeepingCentre (b.getWidth(), 4.0f) : b.withSizeKeepingCentre (4.0f, b.getHeight());
    g.setColour (t.panel2.darker (0.3f));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (t.accent);
    if (horiz) g.fillRoundedRectangle (track.withRight (pos), 2.0f);
    else g.fillRoundedRectangle (track.withTop (pos), 2.0f);
    g.setColour (t.accent2);
    const auto th = horiz ? Point<float> (pos, b.getCentreY()) : Point<float> (b.getCentreX(), pos);
    g.fillEllipse (th.x - 6, th.y - 6, 12, 12);
}

void FantasyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgc, bool over, bool down)
{
    using namespace juce;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    Colour base = on ? t.accent : bgc;
    if (b.getProperties().contains ("danger")) base = on ? t.danger : t.danger.withAlpha (0.55f);
    if (! b.isEnabled()) base = base.withAlpha (0.4f);
    if (over) base = base.brighter (0.15f);
    if (down) base = base.darker (0.2f);
    g.setGradientFill (ColourGradient (base.brighter (0.08f), r.getX(), r.getY(), base.darker (0.12f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? t.accent2.withAlpha (0.9f) : t.outline);
    g.drawRoundedRectangle (r, 5.0f, on ? 1.5f : 1.0f);
}

void FantasyLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    const bool on = b.getToggleState();
    g.setColour ((on ? b.findColour (juce::TextButton::textColourOnId) : b.findColour (juce::TextButton::textColourOffId))
                     .withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 2), juce::Justification::centred, 2, 0.8f);
}

juce::Font FantasyLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (juce::jmin (15.0f * boost, (float) h * 0.5f), juce::Font::bold));
}

juce::Font FantasyLookAndFeel::getComboBoxFont (juce::ComboBox& c) { return juce::Font (juce::FontOptions (juce::jmin (15.0f * boost, (float) c.getHeight() * 0.55f))); }
juce::Font FantasyLookAndFeel::getLabelFont (juce::Label& l)
{
    // mobile layout: every label grows with the boost (combo box text and slider value boxes are labels too)
    return boost > 1.0f ? l.getFont().withHeight (l.getFont().getHeight() * boost) : l.getFont();
}
juce::Font FantasyLookAndFeel::getPopupMenuFont() { return juce::Font (juce::FontOptions (16.0f * boost)); }

void FantasyLookAndFeel::layoutFileBrowserComponent (juce::FileBrowserComponent& browser, juce::DirectoryContentsDisplayComponent* list,
                                                     juce::FilePreviewComponent* preview, juce::ComboBox* pathBox,
                                                     juce::TextEditor* nameBox, juce::Button* upButton)
{
    if (boost <= 1.0f)
    {
        LookAndFeel_V4::layoutFileBrowserComponent (browser, list, preview, pathBox, nameBox, upButton);
        return;
    }
    const int ch = juce::roundToInt (30.0f * boost), gap = 8;
    auto b = browser.getLocalBounds().reduced (6, 4);
    auto top = b.removeFromTop (ch);
    upButton->setBounds (top.removeFromRight (ch * 2));
    top.removeFromRight (gap);
    pathBox->setBounds (top);
    b.removeFromTop (gap);
    auto bottom = b.removeFromBottom (ch);
    const int labelW = juce::roundToInt (70.0f * boost);
    bottom.removeFromLeft (labelW);   // the "Name:" label attached on the left
    nameBox->setBounds (bottom);
    nameBox->setFont (juce::Font (juce::FontOptions ((float) ch * 0.6f)));
    nameBox->applyFontToAllText (juce::Font (juce::FontOptions ((float) ch * 0.6f)));
    nameBox->setIndents (8, juce::roundToInt ((float) ch * 0.18f));
    b.removeFromBottom (gap);
    if (preview != nullptr) preview->setBounds (b.removeFromRight (b.getWidth() / 3));
    if (auto* lb = dynamic_cast<juce::ListBox*> (list))
        lb->setRowHeight (juce::roundToInt (34.0f * boost));
    if (auto* comp = dynamic_cast<juce::Component*> (list))
        comp->setBounds (b);
}

void FantasyLookAndFeel::getIdealPopupMenuItemSize (const juce::String& text, bool separator, int standardHeight, int& w, int& h)
{
    LookAndFeel_V4::getIdealPopupMenuItemSize (text, separator, standardHeight, w, h);
    if (boost > 1.0f && ! separator) h = juce::jmax (h, juce::roundToInt (getPopupMenuFont().getHeight() * 2.0f));   // finger-sized rows
}

void FantasyLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.panel2);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.hasKeyboardFocus (false) ? t.accent : t.outline);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path p;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    p.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.accent);
    g.fillPath (p);
}

void FantasyLookAndFeel::drawTabButton (juce::TabBarButton& b, juce::Graphics& g, bool over, bool)
{
    auto r = b.getActiveArea().toFloat().reduced (2, 2);
    const bool front = b.isFrontTab();
    g.setColour (front ? t.accent : (over ? t.panel2.brighter (0.1f) : t.panel2));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (front ? juce::Colours::white : t.text);
    g.setFont (juce::Font (juce::FontOptions (15.0f * boost, juce::Font::bold)));
    g.drawFittedText (b.getButtonText(), r.toNearestInt(), juce::Justification::centred, 1, 0.7f);
}
} // namespace arp
