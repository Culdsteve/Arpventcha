#include "PianoRoll.h"

namespace arp
{
PianoRoll::PianoRoll (ArpventchaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    addAndMakeVisible (hbar);
    addAndMakeVisible (vbar);
    hbar.addListener (this);
    vbar.addListener (this);
    hbar.setAutoHide (false);
    vbar.setAutoHide (false);
    work = proc.getClip();
    updateCursor();
}

PianoRoll::~PianoRoll()
{
    previewOff();
}

const Theme& PianoRoll::theme() const
{
    if (auto* lf = dynamic_cast<FantasyLookAndFeel*> (&getLookAndFeel())) return lf->theme();
    return Themes::all().front();
}

juce::Rectangle<int> PianoRoll::gridArea() const
{
    return getLocalBounds().withTrimmedLeft (keyW).withTrimmedTop (headerH).withTrimmedRight (12).withTrimmedBottom (12);
}

void PianoRoll::refreshFromProcessor()
{
    if (! gesture) work = proc.getClip();
    updateScrollbars();
    repaint();
}

void PianoRoll::zoomToFit()
{
    const auto& c = proc.getClip();
    auto ga = gridArea();
    if (ga.getWidth() <= 0) return;
    ppb = juce::jlimit (6.0, 400.0, ga.getWidth() / juce::jmax (1.0, c.lengthBeats));
    scrollBeat = 0;
    int lo = 127, hi = 0;
    for (auto& n : c.notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
    if (c.notes.empty()) { lo = c.rootMidi() - 12; hi = c.rootMidi() + 12; }
    const int span = juce::jmax (24, hi - lo + 6);
    rowH = juce::jlimit (5.0f, 22.0f, (float) ga.getHeight() / (float) span);
    const double visible = ga.getHeight() / rowH;
    topPitch = juce::jlimit (visible, 128.0, (double) (hi + lo) / 2.0 + visible / 2.0 + 1.0);
    updateScrollbars();
    repaint();
}

void PianoRoll::zoomHorizontal (float f)
{
    ppb = juce::jlimit (6.0, 600.0, ppb * f);
    updateScrollbars();
    repaint();
}

void PianoRoll::updateScrollbars()
{
    auto ga = gridArea();
    const double len = juce::jmax (1.0, proc.getClip().lengthBeats);
    const double visBeats = ga.getWidth() / ppb;
    hbar.setRangeLimits (0.0, juce::jmax (len, visBeats));
    hbar.setCurrentRange (scrollBeat, visBeats, juce::dontSendNotification);
    const double visRows = ga.getHeight() / rowH;
    vbar.setRangeLimits (0.0, 128.0);
    vbar.setCurrentRange (128.0 - topPitch, visRows, juce::dontSendNotification);
}

void PianoRoll::scrollBarMoved (juce::ScrollBar* b, double start)
{
    if (b == &hbar) scrollBeat = start;
    else topPitch = 128.0 - start;
    repaint();
}

void PianoRoll::resized()
{
    auto r = getLocalBounds();
    hbar.setBounds (r.removeFromBottom (12).withTrimmedLeft (keyW).withTrimmedRight (12));
    vbar.setBounds (r.removeFromRight (12).withTrimmedTop (headerH));
    updateScrollbars();
}

void PianoRoll::updateCursor()
{
    switch (tool)
    {
        case Tool::Draw:  setMouseCursor (juce::MouseCursor::CrosshairCursor); break;
        case Tool::Paint: setMouseCursor (juce::MouseCursor::PointingHandCursor); break;
        case Tool::Erase: setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor); break;
        default:          setMouseCursor (juce::MouseCursor::NormalCursor); break;
    }
}

void PianoRoll::tick()
{
    const double ph = proc.getPlayheadBeat();
    auto act = proc.getActiveOutNotes();
    if (std::abs (ph - lastPlayhead) > 1.0e-4 || act != activeKeys)
    {
        lastPlayhead = ph;
        activeKeys = act;
        repaint();
    }
}

void PianoRoll::paint (juce::Graphics& g)
{
    const auto& t = theme();
    const auto& c = work;
    auto ga = gridArea();
    g.fillAll (t.bg.darker (0.15f));

    // ---------------- rows
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (ga);
        const int pHi = (int) std::ceil (topPitch);
        const int pLo = juce::jmax (0, (int) std::floor (topPitch - ga.getHeight() / rowH) - 1);
        for (int p = pLo; p <= juce::jmin (127, pHi); ++p)
        {
            const float y = pitchToY (p);
            const bool inScale = Theory::isInScale (p, c.key, c.scale());
            const bool isRoot = ((p - c.key) % 12 + 12) % 12 == 0;
            if (isRoot) g.setColour (t.accent.withAlpha (0.13f));
            else if (inScale) g.setColour (t.panel.withAlpha (0.65f));
            else g.setColour (t.rowBlack);
            g.fillRect ((float) ga.getX(), y, (float) ga.getWidth(), rowH);
            if (p % 12 == 0)
            {
                g.setColour (t.gridBeat);
                g.drawHorizontalLine ((int) (y + rowH), (float) ga.getX(), (float) ga.getRight());
            }
        }

        // ---------------- vertical grid
        const double startB = std::floor (scrollBeat / snap) * snap;
        const double endB = xToBeat (ga.getRight());
        const double bpb = c.beatsPerBar();
        for (double b = startB; b <= endB; b += snap)
        {
            const float x = beatToX (b);
            const bool bar = std::fmod (b + 1.0e-6, bpb) < 2.0e-6;
            const bool beat = std::fmod (b + 1.0e-6, 1.0) < 2.0e-6;
            if (! bar && ! beat && snap * ppb < 5) continue;
            g.setColour (bar ? t.gridBar : beat ? t.gridBeat : t.gridStep);
            g.drawVerticalLine ((int) x, (float) ga.getY(), (float) ga.getBottom());
        }
        // beyond clip end
        const float endX = beatToX (c.lengthBeats);
        if (endX < ga.getRight())
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (juce::Rectangle<float> (endX, (float) ga.getY(), ga.getRight() - endX, (float) ga.getHeight()));
            g.setColour (t.accent2);
            g.drawVerticalLine ((int) endX, (float) ga.getY(), (float) ga.getBottom());
        }

        // ---------------- notes
        for (auto& n : c.notes)
        {
            juce::Rectangle<float> r (beatToX (n.start), pitchToY (n.pitch), (float) (n.length * ppb), rowH);
            if (! r.intersects (ga.toFloat())) continue;
            auto base = n.selected ? t.noteSel : t.note;
            base = base.withMultipliedBrightness (0.65f + 0.45f * n.velocity);
            g.setColour (base);
            g.fillRoundedRectangle (r.reduced (0.5f, 0.5f), 2.5f);
            g.setColour (n.selected ? juce::Colours::white : base.darker (0.6f));
            g.drawRoundedRectangle (r.reduced (0.5f, 0.5f), 2.5f, n.selected ? 1.4f : 0.8f);
            // velocity bar
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.fillRect (r.getX() + 2, r.getBottom() - 2.5f, juce::jmax (0.0f, (r.getWidth() - 4) * n.velocity), 1.5f);
            if (rowH >= 11 && r.getWidth() > 26)
            {
                g.setColour (t.bg.withAlpha (0.85f));
                g.setFont (juce::Font (juce::FontOptions (juce::jmin (11.0f, rowH - 2))));
                g.drawText (Theory::noteName (n.pitch), r.reduced (3, 0), juce::Justification::centredLeft, false);
            }
        }

        // ---------------- playhead
        const double ph = proc.getPlayheadBeat();
        if (ph > 0.0 || proc.playing.load())
        {
            const float x = beatToX (ph);
            g.setColour (t.playhead.withAlpha (0.25f));
            g.fillRect (x - 3, (float) ga.getY(), 6.0f, (float) ga.getHeight());
            g.setColour (t.playhead);
            g.drawVerticalLine ((int) x, (float) ga.getY(), (float) ga.getBottom());
        }

        if (drag == Drag::Marquee)
        {
            g.setColour (t.accent2.withAlpha (0.15f));
            g.fillRect (marquee);
            g.setColour (t.accent2);
            g.drawRect (marquee, 1);
        }
    }

    // ---------------- ruler + chord lane
    auto ruler = juce::Rectangle<int> (keyW, 0, getWidth() - keyW - 12, rulerH);
    auto lane = juce::Rectangle<int> (keyW, rulerH, getWidth() - keyW - 12, chordH);
    g.setColour (t.panel);
    g.fillRect (ruler);
    g.setColour (t.panel2);
    g.fillRect (lane);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (ruler.getUnion (lane));
        const double bpb = c.beatsPerBar();
        const int firstBar = (int) std::floor (scrollBeat / bpb);
        const int lastBar = (int) std::ceil (xToBeat (ga.getRight()) / bpb);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        for (int bar = juce::jmax (0, firstBar); bar <= lastBar; ++bar)
        {
            const float x0 = beatToX (bar * bpb), x1 = beatToX ((bar + 1) * bpb);
            g.setColour (t.textDim);
            g.drawText (juce::String (bar + 1), juce::Rectangle<float> (x0 + 3, 0, 40, (float) rulerH), juce::Justification::centredLeft);
            g.setColour (t.outline);
            g.drawVerticalLine ((int) x0, 0, (float) headerH);
            if (bar * bpb < c.lengthBeats)
            {
                const int deg = c.degreeAtBeat (bar * bpb + 0.001);
                auto cell = juce::Rectangle<float> (x0 + 2, (float) rulerH + 2, x1 - x0 - 4, (float) chordH - 4);
                g.setColour (t.accent.withAlpha (0.28f));
                g.fillRoundedRectangle (cell, 4.0f);
                g.setColour (t.text);
                g.drawText (Theory::diatonicChordName (c.key, c.scale(), deg), cell, juce::Justification::centred);
            }
        }
        // playhead in ruler
        const float x = beatToX (proc.getPlayheadBeat());
        g.setColour (t.playhead);
        juce::Path tri;
        tri.addTriangle (x - 5, 0, x + 5, 0, x, 8);
        g.fillPath (tri);
    }

    // ---------------- keyboard
    auto kb = juce::Rectangle<int> (0, headerH, keyW, ga.getHeight());
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (kb);
        const int pHi = (int) std::ceil (topPitch);
        const int pLo = juce::jmax (0, (int) std::floor (topPitch - ga.getHeight() / rowH) - 1);
        for (int p = pLo; p <= juce::jmin (127, pHi); ++p)
        {
            const float y = pitchToY (p);
            const int pc = p % 12;
            const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            auto keyR = juce::Rectangle<float> (0, y, (float) keyW, rowH);
            g.setColour (activeKeys[(size_t) p] ? t.accent : (black ? juce::Colour (0xff1b1b22) : juce::Colour (0xffe9e6f0)));
            g.fillRect (black ? keyR.withWidth (keyW * 0.62f) : keyR);
            if (black)
            {
                g.setColour (juce::Colour (0xffe9e6f0));
                g.fillRect (keyR.withTrimmedLeft (keyW * 0.62f));
            }
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.drawHorizontalLine ((int) (y + rowH), 0, (float) keyW);
            if (pc == 0 && rowH >= 7)
            {
                g.setColour (juce::Colours::black);
                g.setFont (juce::Font (juce::FontOptions (juce::jmin (11.0f, rowH))));
                g.drawText (Theory::noteName (p), keyR.withTrimmedRight (3), juce::Justification::centredRight);
            }
        }
    }
    g.setColour (t.panel);
    g.fillRect (0, 0, keyW, headerH);
    g.setColour (t.textDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText ("BAR", juce::Rectangle<int> (0, 0, keyW, rulerH), juce::Justification::centred);
    g.drawText ("CHORD", juce::Rectangle<int> (0, rulerH, keyW, chordH), juce::Justification::centred);
    g.setColour (t.outline);
    g.drawRect (getLocalBounds(), 1);
}

// ============================================================================ interaction
int PianoRoll::noteAt (juce::Point<int> pt, bool& edge) const
{
    edge = false;
    for (int i = (int) work.notes.size() - 1; i >= 0; --i)
    {
        const auto& n = work.notes[(size_t) i];
        juce::Rectangle<float> r (beatToX (n.start), pitchToY (n.pitch), (float) (n.length * ppb), rowH);
        if (r.contains (pt.toFloat()))
        {
            edge = pt.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.35f);
            return i;
        }
    }
    return -1;
}

void PianoRoll::beginGesture()
{
    gesture = true;
    work = proc.getClip();
    proc.beginEditGesture();
}

void PianoRoll::pushWork()
{
    proc.updateClipNoUndo (work);
}

void PianoRoll::endGesture()
{
    if (! gesture) return;
    gesture = false;
    work.clampToLength();
    proc.commitClip (work, true);
    work = proc.getClip();
}

void PianoRoll::previewOn (int pitch)
{
    if (pitch == previewNote) return;
    previewOff();
    if (pitch < 0 || pitch > 127) return;
    previewNote = pitch;
    proc.keyboardState.noteOn (1, pitch, 0.8f);
}

void PianoRoll::previewOff()
{
    if (previewNote >= 0) proc.keyboardState.noteOff (1, previewNote, 0.0f);
    previewNote = -1;
}

void PianoRoll::eraseAt (juce::Point<int> pt)
{
    bool edge;
    const int i = noteAt (pt, edge);
    if (i >= 0)
    {
        work.notes.erase (work.notes.begin() + i);
        pushWork();
        repaint();
    }
}

void PianoRoll::paintAt (juce::Point<int> pt)
{
    const double b = snapBeat (xToBeat (pt.x));
    const int p = yToPitch (pt.y);
    if (b < 0 || b >= work.lengthBeats || p < 0 || p > 127) return;
    for (auto& n : work.notes)
        if (n.pitch == p && b >= n.start - 1.0e-6 && b < n.end() - 1.0e-6) return;
    Note n;
    n.pitch = p;
    n.start = b;
    n.length = snap > 0 ? snap : 0.25;
    n.velocity = 0.8f;
    work.notes.push_back (n);
    pushWork();
    repaint();
}

void PianoRoll::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    downPos = e.getPosition();
    downBeat = xToBeat (downPos.x);
    downPitch = yToPitch (downPos.y);

    // chord lane
    if (downPos.y >= rulerH && downPos.y < headerH && downPos.x > keyW)
    {
        const auto& c = proc.getClip();
        const int bar = (int) std::floor (downBeat / c.beatsPerBar());
        if (bar < 0 || bar >= c.numBars()) return;
        juce::PopupMenu m;
        m.addSectionHeader ("Chord for bar " + juce::String (bar + 1));
        const int degs = (int) c.scale().steps.size();
        for (int d = 0; d < juce::jmin (7, degs); ++d)
            m.addItem (d + 1, Theory::progressionToText ({ d }, c.scale()) + "   " + Theory::diatonicChordName (c.key, c.scale(), d),
                       true, c.degreeAtBeat (bar * c.beatsPerBar() + 0.001) == d);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [this, bar] (int r)
        {
            if (r > 0 && onChordLaneEdit) onChordLaneEdit (bar, r - 1);
        });
        return;
    }
    if (downPos.y < headerH) return;

    // keyboard preview
    if (downPos.x < keyW)
    {
        drag = Drag::KeyPreview;
        previewOn (downPitch);
        return;
    }

    beginGesture();
    bool edge = false;
    const int hit = noteAt (downPos, edge);

    if (e.mods.isPopupMenu() || tool == Tool::Erase)
    {
        drag = Drag::Erase;
        eraseAt (downPos);
        return;
    }

    if (tool == Tool::Paint)
    {
        drag = Drag::Paint;
        paintAt (downPos);
        previewOn (downPitch);
        return;
    }

    if (hit >= 0)
    {
        auto& n = work.notes[(size_t) hit];
        if (! n.selected && ! e.mods.isShiftDown() && ! e.mods.isCommandDown())
            for (auto& o : work.notes) o.selected = false;
        if (e.mods.isCommandDown()) n.selected = ! n.selected;
        else n.selected = true;
        drag = edge ? Drag::Resize : Drag::Move;
        dragOrigin = work.notes;
        lastLength = n.length;
        previewOn (n.pitch);
        if (onHover) onHover (Theory::noteName (n.pitch) + "  vel " + juce::String ((int) std::round (n.velocity * 127)));
        pushWork();
        repaint();
        return;
    }

    if (tool == Tool::Draw)
    {
        for (auto& o : work.notes) o.selected = false;
        Note n;
        n.pitch = downPitch;
        n.start = snapBeat (downBeat);
        n.length = snap > 0 ? juce::jmax (snap, lastLength) : lastLength;
        n.velocity = 0.8f;
        n.selected = true;
        if (n.start >= 0 && n.start < work.lengthBeats && n.pitch >= 0 && n.pitch < 128)
        {
            work.notes.push_back (n);
            dragOrigin = work.notes;
            drag = Drag::Create;
            previewOn (n.pitch);
            pushWork();
            repaint();
        }
        return;
    }

    // select tool on empty space -> marquee
    if (! e.mods.isShiftDown())
        for (auto& o : work.notes) o.selected = false;
    dragOrigin = work.notes;
    drag = Drag::Marquee;
    marquee = { downPos, downPos };
    pushWork();
    repaint();
}

void PianoRoll::mouseDrag (const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();
    switch (drag)
    {
        case Drag::KeyPreview: previewOn (yToPitch (pos.y)); break;
        case Drag::Erase: eraseAt (pos); break;
        case Drag::Paint: paintAt (pos); previewOn (yToPitch (pos.y)); break;
        case Drag::Marquee:
        {
            marquee = juce::Rectangle<int> (downPos, pos);
            const double b0 = xToBeat (marquee.getX()), b1 = xToBeat (marquee.getRight());
            const int p0 = yToPitch (marquee.getBottom()), p1 = yToPitch (marquee.getY());
            for (size_t i = 0; i < work.notes.size(); ++i)
            {
                auto& n = work.notes[i];
                const bool inside = n.end() > b0 && n.start < b1 && n.pitch >= p0 && n.pitch <= p1;
                n.selected = dragOrigin[i].selected || inside;
            }
            pushWork();
            repaint();
            break;
        }
        case Drag::Move:
        {
            double db = xToBeat (pos.x) - downBeat;
            if (! e.mods.isAltDown() && snap > 0) db = std::round (db / snap) * snap;
            const int dp = yToPitch (pos.y) - downPitch;
            for (size_t i = 0; i < work.notes.size(); ++i)
                if (dragOrigin[i].selected)
                {
                    work.notes[i].start = juce::jlimit (0.0, work.lengthBeats - 1.0e-3, dragOrigin[i].start + db);
                    work.notes[i].pitch = juce::jlimit (0, 127, dragOrigin[i].pitch + dp);
                }
            if (dp != 0) previewOn (juce::jlimit (0, 127, downPitch + dp));
            pushWork();
            repaint();
            break;
        }
        case Drag::Resize:
        case Drag::Create:
        {
            double db = xToBeat (pos.x) - downBeat;
            if (! e.mods.isAltDown() && snap > 0) db = std::round (db / snap) * snap;
            for (size_t i = 0; i < work.notes.size(); ++i)
                if (dragOrigin[i].selected)
                {
                    const double minLen = snap > 0 ? snap * 0.5 : 1.0 / 32.0;
                    work.notes[i].length = juce::jmax (minLen, dragOrigin[i].length + db);
                    lastLength = work.notes[i].length;
                }
            pushWork();
            repaint();
            break;
        }
        default: break;
    }
}

void PianoRoll::mouseUp (const juce::MouseEvent&)
{
    previewOff();
    if (drag != Drag::KeyPreview) endGesture();
    drag = Drag::None;
    marquee = {};
    repaint();
}

void PianoRoll::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (tool != Tool::Select || e.y < headerH || e.x < keyW) return;
    bool edge;
    beginGesture();
    const int hit = noteAt (e.getPosition(), edge);
    if (hit >= 0) work.notes.erase (work.notes.begin() + hit);
    else
    {
        Note n;
        n.pitch = yToPitch (e.y);
        n.start = snapBeat (xToBeat (e.x));
        n.length = juce::jmax (snap, lastLength);
        if (n.start < work.lengthBeats) work.notes.push_back (n);
    }
    endGesture();
}

void PianoRoll::mouseMove (const juce::MouseEvent& e)
{
    if (e.y < headerH)
    {
        if (onHover && e.y >= rulerH) onHover ("Click a chord to change it");
        return;
    }
    bool edge;
    const int hit = noteAt (e.getPosition(), edge);
    if (tool == Tool::Select)
        setMouseCursor (hit >= 0 ? (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor) : juce::MouseCursor::NormalCursor);
    if (onHover)
    {
        const int p = yToPitch (e.y);
        juce::String s = Theory::noteName (p);
        if (hit >= 0)
        {
            const auto& n = work.notes[(size_t) hit];
            s = Theory::noteName (n.pitch) + "  vel " + juce::String ((int) std::round (n.velocity * 127))
                + "  len " + juce::String (n.length, 2) + " beats";
        }
        else if (! Theory::isInScale (p, work.key, work.scale())) s << "  (outside scale)";
        onHover (s);
    }
}

void PianoRoll::mouseExit (const juce::MouseEvent&) { if (onHover) onHover ({}); }

void PianoRoll::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    bool edge;
    const int hit = noteAt (e.getPosition(), edge);
    if (e.mods.isAltDown() && hit >= 0)
    {
        // velocity edit with the wheel
        beginGesture();
        auto& n = work.notes[(size_t) hit];
        const bool sel = n.selected;
        for (auto& o : work.notes)
            if (&o == &n || (sel && o.selected))
                o.velocity = juce::jlimit (0.05f, 1.0f, o.velocity + w.deltaY * 0.25f);
        endGesture();
        return;
    }
    if (e.mods.isCommandDown())
    {
        const double anchor = xToBeat (e.x);
        zoomHorizontal (w.deltaY > 0 ? 1.15f : 1.0f / 1.15f);
        scrollBeat = juce::jmax (0.0, anchor - (e.x - keyW) / ppb);
        updateScrollbars();
        return;
    }
    if (e.mods.isShiftDown())
    {
        scrollBeat = juce::jmax (0.0, scrollBeat - (w.deltaY + w.deltaX) * 40.0 / ppb * 4.0);
    }
    else
    {
        if (std::abs (w.deltaX) > 0.0f) scrollBeat = juce::jmax (0.0, scrollBeat - w.deltaX * 160.0 / ppb);
        const double visible = gridArea().getHeight() / rowH;
        topPitch = juce::jlimit (visible, 128.0, topPitch + w.deltaY * 18.0);
    }
    updateScrollbars();
    repaint();
}

bool PianoRoll::keyPressed (const juce::KeyPress& k)
{
    auto edit = [this] (auto&& fn) { beginGesture(); fn (work); endGesture(); };
    if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { edit ([] (Clip& c) { Transforms::deleteSelected (c); }); return true; }
    if (k == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0)) { edit ([] (Clip& c) { Transforms::selectAll (c, true); }); return true; }
    if (k == juce::KeyPress ('d', juce::ModifierKeys::commandModifier, 0)) { edit ([] (Clip& c) { Transforms::duplicateSelected (c); }); return true; }
    if (k == juce::KeyPress (juce::KeyPress::escapeKey)) { edit ([] (Clip& c) { Transforms::selectAll (c, false); }); return true; }
    if (k == juce::KeyPress (juce::KeyPress::upKey))    { edit ([] (Clip& c) { Transforms::moveScale (c, 1); }); return true; }
    if (k == juce::KeyPress (juce::KeyPress::downKey))  { edit ([] (Clip& c) { Transforms::moveScale (c, -1); }); return true; }
    if (k == juce::KeyPress (juce::KeyPress::leftKey))  { edit ([] (Clip& c) { Transforms::moveTime (c, -1); }); return true; }
    if (k == juce::KeyPress (juce::KeyPress::rightKey)) { edit ([] (Clip& c) { Transforms::moveTime (c, 1); }); return true; }
    if (k == juce::KeyPress ('1')) { setTool (Tool::Select); return true; }
    if (k == juce::KeyPress ('2')) { setTool (Tool::Draw); return true; }
    if (k == juce::KeyPress ('3')) { setTool (Tool::Paint); return true; }
    if (k == juce::KeyPress ('4')) { setTool (Tool::Erase); return true; }
    return false;
}
} // namespace arp
