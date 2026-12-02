#include "Widgets.h"

namespace arp
{
static const Theme& themeOf (juce::Component& c)
{
    if (auto* lf = dynamic_cast<FantasyLookAndFeel*> (&c.getLookAndFeel())) return lf->theme();
    return Themes::all().front();
}

void LockButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto& t = themeOf (*this);
    auto b = getLocalBounds().toFloat().reduced (2.0f);
    const float s = juce::jmin (b.getWidth(), b.getHeight());
    auto r = juce::Rectangle<float> (s, s).withCentre (b.getCentre());
    const bool locked = getToggleState();
    auto col = locked ? t.accent2 : t.textDim.withAlpha (over ? 0.9f : 0.55f);

    auto body = r.withTrimmedTop (r.getHeight() * 0.45f);
    juce::Path shackle;
    const float sw = body.getWidth() * 0.6f;
    const float sx = body.getCentreX() - sw / 2;
    const float top = r.getY() + r.getHeight() * 0.08f;
    shackle.startNewSubPath (sx, body.getY());
    shackle.lineTo (sx, top + sw / 2);
    shackle.addArc (sx, top, sw, sw, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
    if (locked) shackle.lineTo (sx + sw, body.getY());
    else shackle.lineTo (sx + sw, top + sw * 0.55f);
    g.setColour (col);
    g.strokePath (shackle, juce::PathStrokeType (juce::jmax (1.2f, s * 0.1f)));
    g.fillRoundedRectangle (body, s * 0.1f);
    g.setColour (t.bg);
    g.fillEllipse (body.getCentreX() - s * 0.07f, body.getCentreY() - s * 0.08f, s * 0.14f, s * 0.14f);
}

void ArrowButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (down ? t.accent : (over ? t.panel2.brighter (0.2f) : t.panel2));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (t.outline);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    // Draw an arrow pointing right, then rotate.
    const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.62f;
    juce::Path p;
    p.startNewSubPath (-s * 0.45f, 0);
    p.lineTo (s * 0.2f, 0);
    juce::Path head;
    head.addTriangle (s * 0.05f, -s * 0.36f, s * 0.5f, 0, s * 0.05f, s * 0.36f);
    float ang = 0;
    if (dir == Up) ang = -juce::MathConstants<float>::halfPi;
    if (dir == Down) ang = juce::MathConstants<float>::halfPi;
    if (dir == Left) ang = juce::MathConstants<float>::pi;
    auto tr = juce::AffineTransform::rotation (ang).translated (r.getCentreX(), r.getCentreY());
    g.setColour (down ? juce::Colours::white : t.accent2);
    juce::Path stroke;
    juce::PathStrokeType (s * 0.18f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (stroke, p);
    stroke.applyTransform (tr);
    head.applyTransform (tr);
    g.fillPath (stroke);
    g.fillPath (head);
}

void UndoRedoButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = isEnabled();
    g.setColour (down ? t.accent : (over && on ? t.panel2.brighter (0.2f) : t.panel2));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (t.outline);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    // Undo: an arc sweeping over the top from right to left, ending in an arrowhead
    // that points down-left. Redo is the same picture mirrored.
    const float s = juce::jmin (r.getWidth(), r.getHeight());
    const float cx = r.getCentreX(), cy = r.getCentreY() + s * 0.1f, rad = s * 0.27f;
    juce::Path arc;
    arc.addCentredArc (cx, cy, rad, rad, 0.0f, juce::MathConstants<float>::pi * 0.62f, -juce::MathConstants<float>::halfPi, true);
    juce::Path stroke;
    juce::PathStrokeType (s * 0.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (stroke, arc);
    const float hx = cx - rad, hy = cy, h = s * 0.17f;
    juce::Path head;
    head.addTriangle (hx - h, hy - h * 0.15f, hx + h, hy - h * 0.15f, hx, hy + h * 1.05f);
    if (redo)
    {
        auto flip = juce::AffineTransform::scale (-1.0f, 1.0f, cx, cy);
        stroke.applyTransform (flip);
        head.applyTransform (flip);
    }
    g.setColour ((down ? juce::Colours::white : t.accent2).withAlpha (on ? 1.0f : 0.3f));
    g.fillPath (stroke);
    g.fillPath (head);
}

void DiceButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto& t = themeOf (*this);
    auto b = getLocalBounds().toFloat().reduced (4.0f);
    const float s = juce::jmin (b.getWidth(), b.getHeight());
    auto r = juce::Rectangle<float> (s, s).withCentre (b.getCentre());
    if (down) r = r.reduced (2.0f);

    // glow
    g.setColour (t.accent.withAlpha (over ? 0.35f : 0.18f));
    g.fillRoundedRectangle (r.expanded (3.0f), s * 0.22f);
    juce::ColourGradient grad (t.accent.brighter (0.3f), r.getX(), r.getY(), t.accent.darker (0.5f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, s * 0.2f);
    g.setColour (t.accent2);
    g.drawRoundedRectangle (r, s * 0.2f, 2.0f);

    const float pip = s * 0.13f;
    auto at = [&] (float fx, float fy)
    {
        g.fillEllipse (r.getX() + r.getWidth() * fx - pip / 2, r.getY() + r.getHeight() * fy - pip / 2, pip, pip);
    };
    g.setColour (juce::Colours::white);
    const float a = 0.27f, m = 0.5f, z = 0.73f;
    switch (face)
    {
        case 1: at (m, m); break;
        case 2: at (a, a); at (z, z); break;
        case 3: at (a, a); at (m, m); at (z, z); break;
        case 4: at (a, a); at (z, a); at (a, z); at (z, z); break;
        case 5: at (a, a); at (z, a); at (m, m); at (a, z); at (z, z); break;
        default: at (a, a); at (z, a); at (a, m); at (z, m); at (a, z); at (z, z); break;
    }
}

LabeledKnob::LabeledKnob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& cap, bool withLock)
    : hasLock (withLock), caption (cap)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    if (hasLock) addAndMakeVisible (lock);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id)) slider.setTooltip (p->getName (64));
}

void LabeledKnob::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (18);
    if (hasLock) lock.setBounds (top.removeFromRight (18));
    slider.setBounds (r);
}

void LabeledKnob::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    g.setColour (t.textDim);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromTop (18).withTrimmedRight (hasLock ? 18 : 0), juce::Justification::centred);
}

ParamToggle::ParamToggle (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& text)
{
    setButtonText (text);
    setClickingTogglesState (true);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *this);
}

void MidiDragZone::paint (juce::Graphics& g)
{
    const auto& t = themeOf (*this);
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (t.panel2);
    g.fillRoundedRectangle (r, 5.0f);
    const float dash[] = { 4.0f, 3.0f };
    juce::Path p;
    p.addRoundedRectangle (r, 5.0f);
    juce::Path d;
    juce::PathStrokeType (1.2f).createDashedStroke (d, p, dash, 2);
    g.setColour (t.accent2);
    g.fillPath (d);
    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
    g.setColour (t.text);
    g.drawFittedText ("DRAG MIDI", getLocalBounds().reduced (3), juce::Justification::centred, 2);
}

void MidiDragZone::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile) return;
    dragging = true;
    auto f = makeFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
}

void drawSection (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, const Theme& t)
{
    g.setColour (t.panel);
    g.fillRoundedRectangle (r.toFloat(), 8.0f);
    g.setColour (t.outline.withAlpha (0.8f));
    g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.0f);
    if (title.isNotEmpty())
    {
        g.setColour (t.accent2.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (title.toUpperCase(), r.reduced (10, 3).removeFromTop (14), juce::Justification::topLeft);
    }
}
} // namespace arp
