#pragma once
#include "../PluginProcessor.h"
#include "Themes.h"

namespace arp
{
class PianoRoll : public juce::Component, private juce::ScrollBar::Listener
{
public:
    enum class Tool { Select, Draw, Paint, Erase };

    explicit PianoRoll (ArpventchaProcessor&);
    ~PianoRoll() override;

    void setTool (Tool t) { tool = t; updateCursor(); }
    Tool getTool() const { return tool; }
    void setSnap (double beats) { snap = beats; repaint(); }
    double getSnap() const { return snap; }
    void zoomToFit();
    void zoomHorizontal (float factor);
    void refreshFromProcessor();      // call when the processor clip changes
    void tick();                      // playhead animation

    std::function<void (const juce::String&)> onHover;                 // info strip text
    std::function<void (int bar, int degree)> onChordLaneEdit;         // chord lane popup result

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    static constexpr int keyW = 58, rulerH = 18, chordH = 22, headerH = rulerH + chordH;

private:
    ArpventchaProcessor& proc;
    Tool tool = Tool::Select;
    double snap = 0.25;
    double ppb = 60.0;          // pixels per beat
    float rowH = 12.0f;
    double scrollBeat = 0.0;
    double topPitch = 84.0;
    juce::ScrollBar hbar { false }, vbar { true };

    Clip work;                  // working copy during gestures
    bool gesture = false;
    enum class Drag { None, Move, Resize, Marquee, Create, Paint, Erase, KeyPreview } drag = Drag::None;
    juce::Point<int> downPos;
    double downBeat = 0;
    int downPitch = 0;
    std::vector<Note> dragOrigin;
    juce::Rectangle<int> marquee;
    int previewNote = -1;
    double lastLength = 0.5;
    double lastPlayhead = -1;
    std::array<bool, 128> activeKeys {};

    juce::Rectangle<int> gridArea() const;
    double xToBeat (int x) const { return scrollBeat + (x - keyW) / ppb; }
    float beatToX (double b) const { return (float) (keyW + (b - scrollBeat) * ppb); }
    int yToPitch (int y) const { return (int) std::floor (topPitch - (y - headerH) / rowH) ; }
    float pitchToY (int p) const { return headerH + (float) ((topPitch - p - 1) * rowH); }
    double snapBeat (double b) const { return snap > 0 ? std::floor (b / snap + 1.0e-6) * snap : b; }
    int noteAt (juce::Point<int>, bool& onRightEdge) const;
    void beginGesture();
    void endGesture();
    void pushWork();
    void updateScrollbars();
    void scrollBarMoved (juce::ScrollBar*, double) override;
    void updateCursor();
    void eraseAt (juce::Point<int>);
    void paintAt (juce::Point<int>);
    void previewOn (int pitch);
    void previewOff();
    const Theme& theme() const;
};
} // namespace arp
