#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Engine/NameGenerator.h"

using namespace arp;

namespace
{
template <typename Owner>
void addDescParams (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const std::vector<ParamDesc<Owner>>& descs)
{
    for (auto& d : descs)
    {
        if (d.choices.size() > 0)
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 1 }, d.name, d.choices, (int) d.defV));
        else if (d.isBool)
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { d.id, 1 }, d.name, d.defV > 0.5f));
        else
        {
            juce::NormalisableRange<float> r (d.minV, d.maxV);
            if (d.id.contains ("Voices") || d.id.contains ("Semi")) r.interval = 1.0f;
            if (d.centre > 0) r.setSkewForCentre (d.centre);
            auto suffix = d.suffix;
            layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name, r, d.defV,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([suffix] (float v, int)
                {
                    return (std::abs (v) >= 100.0f ? juce::String ((int) std::round (v)) : juce::String (v, 2)) + suffix;
                })));
        }
    }
}

template <typename Owner>
void bindRaw (juce::AudioProcessorValueTreeState& apvts, const std::vector<ParamDesc<Owner>>& descs,
              std::vector<std::pair<std::atomic<float>*, float Owner::*>>& out)
{
    for (auto& d : descs)
        out.emplace_back (apvts.getRawParameterValue (d.id), d.member);
}

void setParamValue (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout ArpventchaProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::round (v * 100.0f)) + "%"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::density, 1 }, "Density", juce::NormalisableRange<float> (0.0f, 1.0f), 0.6f, pct));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::range, 1 }, "Range", juce::NormalisableRange<float> (0.0f, 1.0f), 0.4f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (arp::Generator::rangeOctaves (v)) + " oct"; })));
    {
        juce::NormalisableRange<float> r (0.25f, 4.0f);
        r.setSkewForCentre (1.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::speed, 1 }, "Speed", r, 1.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + "x"; })));
    }
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { IDs::length, 1 }, "Length (bars)", 1, 16, 4,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + (v == 1 ? " bar" : " bars"); })));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::sound, 1 }, "Sound", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::fx, 1 }, "FX", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::loop, 1 }, "Loop", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::chord, 1 }, "Play Arp As Chord", false));
    juce::StringArray chordNames;
    for (auto& c : Theory::chordTypes()) chordNames.add (c.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { IDs::chordType, 1 }, "Chord Type", chordNames, 1));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::hostSync, 1 }, "Follow Host", true));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { IDs::strumType, 1 }, "Strum Type", ArpPlayer::strumTypeNames(), 0));
    {
        juce::NormalisableRange<float> r (0.0f, 2000.0f);
        r.setSkewForCentre (150.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::strum, 1 }, "Strum", r, 40.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            {
                return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s" : juce::String ((int) std::round (v)) + " ms";
            })));
    }
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::strumVary, 1 }, "Strum Vary", juce::NormalisableRange<float> (0.0f, 1.0f), 0.15f, pct));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { IDs::octave, 1 }, "Octave", -3, 3, 0,
        juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + juce::String (v) + " oct"; })));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { IDs::restart, 1 }, "Restart On Release", true));
    addDescParams (layout, SynthParams::descriptors());
    addDescParams (layout, FxParams::descriptors());
    return layout;
}

ArpventchaProcessor::ArpventchaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    bindRaw (apvts, SynthParams::descriptors(), synthRaw);
    bindRaw (apvts, FxParams::descriptors(), fxRaw);
    for (auto id : { IDs::density, IDs::range, IDs::length })
        apvts.addParameterListener (id, this);

    formatManager.addDefaultFormats();
    if (auto xml = juce::XmlDocument::parse (knownPluginsFile()))
        knownPlugins.recreateFromXml (*xml);

    rng.setSeedRandomly();
    seed = rng.nextInt64() & 0x7fffffff;
    clip.key = 2;
    clip.scaleIndex = 4; // Lydian: bright and magical first impression
    clip.progression = Theory::parseProgression ("I II vi V");
    genStyle = 2;
    for (auto& p : SynthPresets::factory())
        if (p.name == currentPresetName) { applySynthPreset (p); break; }
    applyMixerPreset (Mixer::defaultPreset());
    commitClip (Generator::generate (clip, genParams()), true);
    startTimerHz (30);
}

ArpventchaProcessor::~ArpventchaProcessor()
{
    stopTimer();
    for (auto id : { IDs::density, IDs::range, IDs::length })
        apvts.removeParameterListener (id, this);
    const juce::ScopedLock sl (hostedLock);
    hosted.reset();
}

bool ArpventchaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ArpventchaProcessor::prepareToPlay (double sr, int block)
{
    synth.prepare (sr, block);
    fxChain.prepare (sr, block);
    player.prepare (sr);
    previewCollector.reset (sr);
    previewMidi.ensureSize (1024);
    hostedMidi.ensureSize (16384);
    keyboardState.reset();
    const juce::ScopedLock sl (hostedLock);
    if (hosted != nullptr)
    {
        hosted->setRateAndBufferSizeDetails (sr, block);
        hosted->prepareToPlay (sr, block);
        hostBuffer.setSize (juce::jmax (2, hosted->getTotalNumInputChannels(), hosted->getTotalNumOutputChannels()), block);
    }
}

void ArpventchaProcessor::releaseResources()
{
    const juce::ScopedLock sl (hostedLock);
    if (hosted != nullptr) hosted->releaseResources();
}

SynthParams ArpventchaProcessor::synthParamsSnapshot() const
{
    SynthParams p;
    for (auto& r : synthRaw) p.*(r.second) = r.first->load();
    return p;
}

FxParams ArpventchaProcessor::fxParamsSnapshot() const
{
    FxParams p;
    for (auto& r : fxRaw) p.*(r.second) = r.first->load();
    return p;
}

void ArpventchaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    auto clipPtr = player.getClip();
    double bpm = clipPtr ? clipPtr->bpm : 90.0;
    bool transport = playing.load();
    const bool follow = apvts.getRawParameterValue (IDs::hostSync)->load() > 0.5f;
    if (follow && wrapperType != juce::AudioProcessor::wrapperType_Standalone)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (pos->getIsPlaying()) transport = true;
            }

    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    if (panicRequested.exchange (false))
    {
        player.allNotesOff (midi, 0);
        synth.allNotesOff (0, false);
        keyboardState.allNotesOff (0);
        fxChain.reset();
    }

    auto st = playerSettings (transport);
    st.recording = recording.load();
    player.process (midi, n, bpm, st);

    // piano-roll key previews go straight to the instrument, never through the arp
    previewMidi.clear();
    previewCollector.removeNextBlockOfMessages (previewMidi, n);
    if (! previewMidi.isEmpty()) midi.addEvents (previewMidi, 0, n, 0);

    if (player.consumeSinglePassFinished() && ! st.chordMode)
        playing.store (false);

    const bool sound = apvts.getRawParameterValue (IDs::sound)->load() > 0.5f;
    bool usedHosted = false;
    {
        const juce::ScopedTryLock tl (hostedLock);
        if (tl.isLocked() && hosted != nullptr)
        {
            usedHosted = true;
            hostedMidi.clear();
            hostedMidi.addEvents (midi, 0, n, 0);
            if (! sound) hostedMidi.clear();
            const int ch = juce::jmax (2, hostBuffer.getNumChannels());
            if (hostBuffer.getNumSamples() < n || hostBuffer.getNumChannels() < ch)
                hostBuffer.setSize (ch, n, false, false, true);
            juce::AudioBuffer<float> view (hostBuffer.getArrayOfWritePointers(), hostBuffer.getNumChannels(), n);
            view.clear();
            hosted->processBlock (view, hostedMidi);
            if (sound)
                for (int c = 0; c < 2; ++c)
                    buffer.copyFrom (c, 0, view, juce::jmin (c, view.getNumChannels() - 1), 0, n);
        }
    }
    if (! usedHosted)
    {
        synth.setParams (synthParamsSnapshot());
        synth.renderNextBlock (buffer, midi, 0, n);
        if (! sound) buffer.clear(); // instruments muted: MIDI out only
    }

    fxChain.process (buffer, fxParamsSnapshot(), bpm, apvts.getRawParameterValue (IDs::fx)->load() > 0.5f);
    outLevel.store (juce::jmax (outLevel.load() * 0.9f, buffer.getMagnitude (0, n)));
    // `midi` now holds the generated/merged output stream -> MIDI out
}

ArpPlayer::Settings ArpventchaProcessor::playerSettings (bool transport) const
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    ArpPlayer::Settings st;
    st.transportPlaying = transport;
    st.loop = get (IDs::loop) > 0.5f;
    st.chordMode = get (IDs::chord) > 0.5f;
    st.chordType = (int) get (IDs::chordType);
    st.speed = get (IDs::speed);
    st.restartOnRelease = get (IDs::restart) > 0.5f;
    st.octave = (int) std::round (get (IDs::octave));
    st.strumType = (int) get (IDs::strumType);
    st.strumMs = get (IDs::strum);
    st.strumVary = get (IDs::strumVary);
    return st;
}

void ArpventchaProcessor::previewNote (int pitch, bool on)
{
    if (pitch < 0 || pitch > 127) return;
    auto m = on ? juce::MidiMessage::noteOn (1, pitch, 0.8f) : juce::MidiMessage::noteOff (1, pitch);
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    previewCollector.addMessageToQueue (m);
}

// ============================================================================ clip & history
void ArpventchaProcessor::pushClipToAudio()
{
    auto sp = std::make_shared<const Clip> (clip);
    retired.push_back (player.getClip());
    if (retired.size() > 32) retired.erase (retired.begin());
    player.setClip (sp);
    sendChangeMessage();
}

void ArpventchaProcessor::commitClip (Clip c, bool pushUndo)
{
    c.clampToLength();
    clip = std::move (c);
    if (pushUndo)
    {
        if (historyIndex >= 0 && historyIndex < (int) history.size() && history[(size_t) historyIndex].sameContent (clip))
        {
            history[(size_t) historyIndex] = clip; // only selection changed
        }
        else
        {
            history.resize ((size_t) (historyIndex + 1));
            history.push_back (clip);
            if (history.size() > 200) history.erase (history.begin());
            historyIndex = (int) history.size() - 1;
        }
    }
    pushClipToAudio();
}

void ArpventchaProcessor::updateClipNoUndo (Clip c)
{
    clip = std::move (c);
    pushClipToAudio();
}

void ArpventchaProcessor::beginEditGesture()
{
    if (historyIndex >= 0 && historyIndex < (int) history.size())
        history[(size_t) historyIndex] = clip;
}

void ArpventchaProcessor::undo()
{
    if (! canUndo()) return;
    clip = history[(size_t) --historyIndex];
    pushClipToAudio();
}

void ArpventchaProcessor::redo()
{
    if (! canRedo()) return;
    clip = history[(size_t) ++historyIndex];
    pushClipToAudio();
}

// ============================================================================ generator
GenParams ArpventchaProcessor::genParams() const
{
    GenParams g;
    g.mode = genMode;
    g.style = genStyle;
    g.density = apvts.getRawParameterValue (IDs::density)->load();
    g.range = apvts.getRawParameterValue (IDs::range)->load();
    g.lengthBars = (int) apvts.getRawParameterValue (IDs::length)->load();
    g.seed = seed;
    return g;
}

void ArpventchaProcessor::generateNew (bool newSeed)
{
    if (newSeed) seed = rng.nextInt64() & 0x7fffffff;
    commitClip (Generator::generate (clip, genParams()));
}

void ArpventchaProcessor::regenerateFromKnobs()
{
    // Same seed => density/range/length changes reshape the current idea instead of replacing it.
    auto c = Generator::generate (clip, genParams());
    c.name = clip.name;
    commitClip (c);
}

void ArpventchaProcessor::makeVariation()
{
    commitClip (Generator::variation (clip, rng));
}

void ArpventchaProcessor::rollDice()
{
    auto r = [this] (float lo, float hi) { return lo + rng.nextFloat() * (hi - lo); };
    Clip c = clip;
    if (! isLocked ("mode"))   genMode = rng.nextFloat() < 0.55f ? GenMode::Arp : GenMode::Motif;
    if (! isLocked ("style"))  genStyle = rng.nextInt (Generator::stylesFor (genMode).size());
    else                       genStyle = juce::jlimit (0, Generator::stylesFor (genMode).size() - 1, genStyle);
    if (! isLocked ("key"))    c.key = rng.nextInt (12);
    if (! isLocked ("scale"))  c.scaleIndex = rng.nextInt ((int) Theory::scales().size());
    if (! isLocked ("sig"))
    {
        static const int weights[] = { 1, 3, 6, 1, 3, 1, 1, 1, 1, 1 }; // favour 4/4, 3/4, 6/8
        int total = 0; for (auto w : weights) total += w;
        int pick = rng.nextInt (total), i = 0;
        while (pick >= weights[i]) pick -= weights[i++];
        c.sig = Theory::timeSigs()[(size_t) i];
    }
    if (! isLocked ("bpm"))    c.bpm = std::round (r (60.0f, 128.0f));
    if (! isLocked ("progression"))
    {
        auto presets = Theory::progressionPresets();
        c.progression = Theory::parseProgression (presets[rng.nextInt (presets.size())]);
    }
    if (! isLocked ("density")) setParamValue (apvts, IDs::density, r (0.25f, 0.9f));
    if (! isLocked ("range"))   setParamValue (apvts, IDs::range, r (0.1f, 0.8f));
    if (! isLocked ("speed"))
    {
        static const float speeds[] = { 0.5f, 1.0f, 1.0f, 1.0f, 1.5f, 2.0f };
        setParamValue (apvts, IDs::speed, speeds[rng.nextInt (6)]);
    }
    if (! isLocked ("length"))
    {
        static const int bars[] = { 2, 4, 4, 4, 8 };
        setParamValue (apvts, IDs::length, (float) bars[rng.nextInt (5)]);
    }
    if (! isLocked ("chordType")) setParamValue (apvts, IDs::chordType, (float) rng.nextInt ((int) Theory::chordTypes().size()));
    if (! isLocked ("instrument") && hosted == nullptr) randomSynthPreset();

    regenPending.store (false); // we regenerate right now
    clip = c;
    generateNew (true);
}

void ArpventchaProcessor::parameterChanged (const juce::String&, float)
{
    regenPending.store (true);
    lastKnobChange.store (juce::Time::getMillisecondCounter());
}

void ArpventchaProcessor::timerCallback()
{
    if (regenPending.load() && juce::Time::getMillisecondCounter() - lastKnobChange.load() > 120)
    {
        regenPending.store (false);
        regenerateFromKnobs();
    }

    if (recording.load())
    {
        bool any = false;
        player.recordFifo.drain ([this, &any] (const RecEvent& e) { recEvents.push_back (e); any = true; });
        if (any || ! recPreview.empty())
        {
            recPreview.clear();
            for (auto& t : takeNotes (player.getRecordBeat())) recPreview.push_back (t.note);
            ++recPreviewVersion;
        }
    }

    if (wasRecordingUi && ! recording.load()) finishRecording();
    wasRecordingUi = recording.load();
}

// ============================================================================ transport / recording
void ArpventchaProcessor::setPlaying (bool p)
{
    playing.store (p);
    if (! p && recording.load()) setRecording (false);
}

void ArpventchaProcessor::stopPressed()
{
    if (playing.load() || recording.load()) setPlaying (false);   // first press: pause where we are
    else seek (0.0);                                              // second press: back to the start
}

void ArpventchaProcessor::seek (double beat)
{
    player.seek (juce::jlimit (0.0, juce::jmax (0.0, clip.lengthBeats), beat));
}

void ArpventchaProcessor::setRecording (bool r)
{
    if (r)
    {
        recEvents.clear();
        recPreview.clear();
        ++recPreviewVersion;
        player.recordFifo.drain ([] (const RecEvent&) {});
        recStartPos = player.getPlayheadBeat();
        if (recStartPos >= clip.lengthBeats - 1.0e-6) recStartPos = 0;
        if (recLoop) setParamValue (apvts, IDs::loop, 1.0f);   // loop recording needs a looping clip
        recording.store (true);
        wasRecordingUi = true;
        const bool chordMode = apvts.getRawParameterValue (IDs::chord)->load() > 0.5f;
        if (! chordMode && ! playing.load()) setPlaying (true);
    }
    else
    {
        recording.store (false);
    }
    sendChangeMessage();
}

std::vector<ArpventchaProcessor::TakeNote> ArpventchaProcessor::takeNotes (double nowBeat) const
{
    const double speed = juce::jmax (0.0625, (double) apvts.getRawParameterValue (IDs::speed)->load());
    const double len = juce::jmax (0.25, clip.lengthBeats);
    // Where a note lands in the clip timeline, and how real beats map onto clip beats.
    const bool clipTime = recLoop || recOverdub;
    const double factor = clipTime ? speed : 1.0;
    auto place = [&] (const RecEvent& e)
    {
        if (recLoop)
        {
            if (e.clipPos >= 0) return e.clipPos;
            return std::fmod (recStartPos + e.beat * speed, len);
        }
        return recOverdub ? recStartPos + e.beat * speed : e.beat;
    };

    std::vector<TakeNote> out;
    std::array<int, 128> open; open.fill (-1);
    for (auto& e : recEvents)
    {
        if (e.pitch < 0 || e.pitch > 127) continue;
        auto& o = open[(size_t) e.pitch];
        if (o >= 0)
        {
            auto& t = out[(size_t) o];
            t.note.length = juce::jmax (1.0 / 32.0, (e.beat - t.onBeat) * factor);
            o = -1;
        }
        if (e.velocity > 0)
        {
            Note n;
            n.pitch = e.pitch;
            n.start = place (e);
            n.velocity = e.velocity;
            n.length = 1.0 / 32.0;
            o = (int) out.size();
            out.push_back ({ n, e.beat });
        }
    }
    for (int p = 0; p < 128; ++p)
        if (open[(size_t) p] >= 0)
        {
            auto& t = out[(size_t) open[(size_t) p]];
            t.note.length = juce::jmax (1.0 / 32.0, (nowBeat - t.onBeat) * factor);
        }
    return out;
}

void ArpventchaProcessor::finishRecording()
{
    player.recordFifo.drain ([this] (const RecEvent& e) { recEvents.push_back (e); });
    wasRecordingUi = false;
    double last = 0;
    for (auto& e : recEvents) last = juce::jmax (last, e.beat);
    auto take = takeNotes (last);
    recEvents.clear();
    recPreview.clear();
    ++recPreviewVersion;
    if (take.empty()) { sendChangeMessage(); return; }

    const double speed = juce::jmax (0.0625, (double) apvts.getRawParameterValue (IDs::speed)->load());
    Clip c = clip;
    Clip t = clip;   // the take, in its own clip so it can be quantized on its own
    t.notes.clear();

    if (recLoop && ! recOverdub)
    {
        // Replace: keep the most recent loop's worth of notes.
        const double window = c.lengthBeats / speed;
        for (auto& n : take) if (n.onBeat >= last - window - 1.0e-6) t.notes.push_back (n.note);
    }
    else
        for (auto& n : take) t.notes.push_back (n.note);

    if (! recLoop && ! recOverdub)
    {
        // Linear take becomes a new clip, trimmed to the bar so it starts musically.
        double first = 1e9;
        for (auto& n : t.notes) first = juce::jmin (first, n.start);
        const double bpb = t.beatsPerBar();
        const double shift = std::floor (first / bpb) * bpb;
        double maxEnd = 0;
        for (auto& n : t.notes) { n.start -= shift; maxEnd = juce::jmax (maxEnd, n.end()); }
        t.lengthBeats = juce::jmax (bpb, std::ceil (maxEnd / bpb - 0.02) * bpb);
        if (snapRecording) Transforms::quantize (t, t.grid);
        t.name = NameGenerator::generate (t, rng) + " (Take)";
        commitClip (t);
        library.push_back (clip);
        sendChangeMessage();
        return;
    }

    if (! recLoop)
    {
        // Linear overdub: the clip grows if the take runs past its end.
        double maxEnd = 0;
        for (auto& n : t.notes) maxEnd = juce::jmax (maxEnd, n.end());
        const double bpb = c.beatsPerBar();
        c.lengthBeats = juce::jmax (c.lengthBeats, std::ceil (maxEnd / bpb - 0.02) * bpb);
    }
    t.lengthBeats = c.lengthBeats;
    if (snapRecording) Transforms::quantize (t, c.grid);
    t.clampToLength();

    if (! recOverdub) c.notes.clear();
    for (auto& n : c.notes) n.selected = false;
    for (auto n : t.notes)
    {
        bool dup = false;
        for (auto& e : c.notes)
            if (e.pitch == n.pitch && std::abs (e.start - n.start) < 0.05) { dup = true; break; }
        if (dup) continue;
        n.selected = false;
        c.notes.push_back (n);
    }
    commitClip (c);
    sendChangeMessage();
}

// ============================================================================ synth presets / templates
void ArpventchaProcessor::applySynthPreset (const SynthPreset& p)
{
    for (auto& kv : p.values) setParamValue (apvts, kv.first, kv.second);
    currentPresetName = p.name;
    currentPresetCategory = p.category;
    applyEqPreset (FxChain::eqPresetForCategory (p.category));
    sendChangeMessage();
}

SynthPreset ArpventchaProcessor::currentSynthAsPreset (const juce::String& name) const
{
    SynthPreset p;
    p.name = name;
    p.category = currentPresetCategory;
    p.values = collectValues (synthParamsSnapshot(), SynthParams::descriptors());
    p.factory = false;
    return p;
}

void ArpventchaProcessor::applyEqPreset (int index)
{
    const auto& e = FxChain::eqPresets();
    const auto& q = e[(size_t) juce::jlimit (0, (int) e.size() - 1, index)];
    setParamValue (apvts, "fx_eqLowCut", q.lowCut);
    setParamValue (apvts, "fx_eqLowGain", q.lowGain);
    setParamValue (apvts, "fx_eqMidFreq", q.midFreq);
    setParamValue (apvts, "fx_eqMidGain", q.midGain);
    setParamValue (apvts, "fx_eqMidQ", q.midQ);
    setParamValue (apvts, "fx_eqHighGain", q.highGain);
    setParamValue (apvts, "fx_eqHighCut", q.highCut);
}

void ArpventchaProcessor::randomSynthPreset (const juce::String& category)
{
    applySynthPreset (SynthPresets::randomIntelligent (rng, category));
}

static juce::ValueTree paramsSubset (const juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, const juce::String& type)
{
    juce::ValueTree v (type);
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID().startsWith (prefix))
                v.setProperty (rp->getParameterID(), rp->convertFrom0to1 (rp->getValue()), nullptr);
    return v;
}

static void applySubset (juce::AudioProcessorValueTreeState& apvts, const juce::ValueTree& v)
{
    for (int i = 0; i < v.getNumProperties(); ++i)
    {
        auto id = v.getPropertyName (i).toString();
        if (apvts.getParameter (id) != nullptr) setParamValue (apvts, id, (float) (double) v.getProperty (id));
    }
}

bool ArpventchaProcessor::saveInstrumentTemplate (const juce::String& name)
{
    auto v = paramsSubset (apvts, "s_", "INSTRUMENT_TEMPLATE");
    v.setProperty ("templateName", name, nullptr);
    v.setProperty ("category", currentPresetCategory, nullptr);
    if (auto xml = v.createXml())
        return xml->writeTo (instrumentTemplateDir().getChildFile (ClipIO::safeFileName (name) + ".arinst"));
    return false;
}

bool ArpventchaProcessor::loadInstrumentTemplate (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    auto v = juce::ValueTree::fromXml (*xml);
    applySubset (apvts, v);
    currentPresetName = v.getProperty ("templateName", f.getFileNameWithoutExtension()).toString();
    currentPresetCategory = v.getProperty ("category", "User").toString();
    sendChangeMessage();
    return true;
}

bool ArpventchaProcessor::saveFxTemplate (const juce::String& name)
{
    auto v = paramsSubset (apvts, "fx_", "FX_TEMPLATE");
    v.setProperty ("templateName", name, nullptr);
    if (auto xml = v.createXml())
        return xml->writeTo (fxTemplateDir().getChildFile (ClipIO::safeFileName (name) + ".arfx"));
    return false;
}

bool ArpventchaProcessor::loadFxTemplate (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    applySubset (apvts, juce::ValueTree::fromXml (*xml));
    return true;
}

// ============================================================================ state
juce::ValueTree ArpventchaProcessor::extraState() const
{
    juce::ValueTree v ("EXTRA");
    v.setProperty ("genMode", (int) genMode, nullptr);
    v.setProperty ("genStyle", genStyle, nullptr);
    v.setProperty ("seed", (juce::int64) seed, nullptr);
    v.setProperty ("theme", themeName, nullptr);
    v.setProperty ("uiScale", uiScale, nullptr);
    v.setProperty ("presetName", currentPresetName, nullptr);
    v.setProperty ("presetCategory", currentPresetCategory, nullptr);
    v.setProperty ("snapRec", snapRecording, nullptr);
    v.setProperty ("recLoop", recLoop, nullptr);
    v.setProperty ("recOverdub", recOverdub, nullptr);
    v.setProperty ("mixerPreset", currentMixerPreset, nullptr);
    juce::StringArray lk;
    for (auto& kv : locks) if (kv.second) lk.add (kv.first);
    v.setProperty ("locks", lk.joinIntoString (","), nullptr);

    auto cur = clip.toValueTree();
    cur.setProperty ("role", "current", nullptr);
    v.appendChild (cur, nullptr);

    juce::ValueTree lib ("LIBRARY");
    for (auto& c : library) lib.appendChild (c.toValueTree(), nullptr);
    v.appendChild (lib, nullptr);

    juce::ValueTree ch ("CHAIN");
    for (auto& e : chain)
    {
        juce::ValueTree ce ("E");
        ce.setProperty ("i", e.clipIndex, nullptr);
        ce.setProperty ("r", e.repeats, nullptr);
        ch.appendChild (ce, nullptr);
    }
    v.appendChild (ch, nullptr);

    if (hosted != nullptr)
    {
        juce::ValueTree h ("HOSTED");
        if (auto xml = hosted->getPluginDescription().createXml())
            h.setProperty ("desc", xml->toString(), nullptr);
        juce::MemoryBlock mb;
        hosted->getStateInformation (mb);
        h.setProperty ("state", mb.toBase64Encoding(), nullptr);
        v.appendChild (h, nullptr);
    }
    return v;
}

void ArpventchaProcessor::restoreExtraState (const juce::ValueTree& v)
{
    genMode = (GenMode) (int) v.getProperty ("genMode", 0);
    genStyle = v.getProperty ("genStyle", 0);
    seed = (juce::int64) v.getProperty ("seed", 1);
    themeName = v.getProperty ("theme", themeName).toString();
    uiScale = (float) (double) v.getProperty ("uiScale", 1.0);
    currentPresetName = v.getProperty ("presetName", currentPresetName).toString();
    currentPresetCategory = v.getProperty ("presetCategory", currentPresetCategory).toString();
    snapRecording = v.getProperty ("snapRec", true);
    recLoop = v.getProperty ("recLoop", false);
    recOverdub = v.getProperty ("recOverdub", false);
    currentMixerPreset = v.getProperty ("mixerPreset", Mixer::defaultPreset());
    locks.clear();
    for (auto& k : juce::StringArray::fromTokens (v.getProperty ("locks", "").toString(), ",", ""))
        if (k.isNotEmpty()) locks[k] = true;

    for (auto c : v)
        if (c.hasType ("CLIP")) commitClip (Clip::fromValueTree (c));

    library.clear();
    for (auto c : v.getChildWithName ("LIBRARY")) library.push_back (Clip::fromValueTree (c));
    chain.clear();
    for (auto e : v.getChildWithName ("CHAIN"))
        chain.push_back ({ (int) e.getProperty ("i", 0), (int) e.getProperty ("r", 1) });

    auto h = v.getChildWithName ("HOSTED");
    if (h.isValid())
    {
        if (auto xml = juce::XmlDocument::parse (h.getProperty ("desc").toString()))
        {
            juce::PluginDescription d;
            if (d.loadFromXml (*xml))
            {
                juce::String err;
                if (loadHostedPlugin (d, err))
                {
                    juce::MemoryBlock mb;
                    mb.fromBase64Encoding (h.getProperty ("state").toString());
                    const juce::ScopedLock sl (hostedLock);
                    if (hosted != nullptr && mb.getSize() > 0) hosted->setStateInformation (mb.getData(), (int) mb.getSize());
                }
            }
        }
    }
    sendChangeMessage();
}

void ArpventchaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("ARPVENTCHA");
    root.setProperty ("version", 1, nullptr);
    root.appendChild (apvts.copyState(), nullptr);
    root.appendChild (extraState(), nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void ArpventchaProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("ARPVENTCHA")) return;
    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid()) apvts.replaceState (params);
    regenPending.store (false);
    restoreExtraState (root.getChildWithName ("EXTRA"));
    regenPending.store (false);
}

bool ArpventchaProcessor::savePreset (const juce::File& f)
{
    juce::MemoryBlock mb;
    getStateInformation (mb);
    auto xml = getXmlFromBinary (mb.getData(), (int) mb.getSize());
    return xml != nullptr && xml->writeTo (f);
}

bool ArpventchaProcessor::loadPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    juce::MemoryBlock mb;
    copyXmlToBinary (*xml, mb);
    setStateInformation (mb.getData(), (int) mb.getSize());
    return true;
}

// ============================================================================ export
bool ArpventchaProcessor::exportMidi (const juce::File& f) { return ClipIO::writeMidi (clip, f); }

// ============================================================================ editing / import / mixer
void ArpventchaProcessor::clearAll()
{
    auto c = clip;
    c.notes.clear();
    commitClip (c);
}

bool ArpventchaProcessor::importMidi (const juce::File& f, juce::String& error)
{
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in, true)) { error = "Could not read " + f.getFileName(); return false; }
    auto imported = Clip::fromMidiFile (mf, f.getFileNameWithoutExtension());
    if (imported.notes.empty()) { error = f.getFileName() + " has no notes"; return false; }

    Clip c = clip;   // keep key, scale, progression, grid
    c.name = imported.name;
    c.notes = imported.notes;
    c.sig = imported.sig;
    c.bpm = juce::jlimit (30.0, 240.0, imported.bpm);
    c.lengthBeats = juce::jlimit (c.beatsPerBar(), c.beatsPerBar() * 64.0, imported.lengthBeats);
    commitClip (c);
    return true;
}

void ArpventchaProcessor::applyMixerPreset (int index)
{
    const auto& ps = Mixer::presets();
    if (index < 0 || index >= (int) ps.size()) return;
    for (auto& kv : FxChain::mixerPresetValues (ps[(size_t) index])) setParamValue (apvts, kv.first, kv.second);
    currentMixerPreset = index;
    sendChangeMessage();
}

bool ArpventchaProcessor::renderHosted (juce::AudioBuffer<float>& out, int passes, double tail)
{
    const juce::ScopedLock sl (hostedLock); // audio thread outputs silence meanwhile
    if (hosted == nullptr) return false;
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const int block = getBlockSize() > 0 ? getBlockSize() : 512;
    const double speed = apvts.getRawParameterValue (IDs::speed)->load();
    const double clipSecs = clip.lengthBeats * 60.0 / clip.bpm / speed;
    const int playSamples = (int) (clipSecs * passes * sr);
    const int total = playSamples + (int) (tail * sr);

    ArpPlayer p;
    p.prepare (sr);
    p.setClip (std::make_shared<Clip> (clip));
    auto st = playerSettings (true);
    st.loop = passes > 1;
    st.chordMode = false;
    FxChain fx;
    fx.prepare (sr, block);
    const auto fxp = fxParamsSnapshot();
    const bool fxOn = apvts.getRawParameterValue (IDs::fx)->load() > 0.5f;

    hosted->reset();
    out.setSize (2, total);
    out.clear();
    juce::AudioBuffer<float> tmp (juce::jmax (2, hosted->getTotalNumInputChannels(), hosted->getTotalNumOutputChannels()), block);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        midi.clear();
        if (pos >= playSamples) st.transportPlaying = false;
        p.process (midi, n, clip.bpm, st);
        juce::AudioBuffer<float> view (tmp.getArrayOfWritePointers(), tmp.getNumChannels(), n);
        view.clear();
        hosted->processBlock (view, midi);
        juce::AudioBuffer<float> stereo (2, n);
        for (int c = 0; c < 2; ++c) stereo.copyFrom (c, 0, view, juce::jmin (c, view.getNumChannels() - 1), 0, n);
        fx.process (stereo, fxp, clip.bpm, fxOn);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, stereo, c, 0, n);
    }
    hosted->reset();
    return true;
}

bool ArpventchaProcessor::exportAudio (const juce::File& f, int passes, double tail)
{
    juce::AudioBuffer<float> audio;
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    if (hosted != nullptr)
    {
        if (! renderHosted (audio, passes, tail)) return false;
    }
    else
    {
        RenderOptions o;
        o.sampleRate = sr;
        o.passes = passes;
        o.tailSeconds = tail;
        o.speed = apvts.getRawParameterValue (IDs::speed)->load();
        o.fxEnabled = apvts.getRawParameterValue (IDs::fx)->load() > 0.5f;
        const auto st = playerSettings (true);
        o.octave = st.octave;
        o.strumType = st.strumType;
        o.strumMs = st.strumMs;
        o.strumVary = st.strumVary;
        audio = OfflineRenderer::render (clip, synthParamsSnapshot(), fxParamsSnapshot(), o);
    }
    // With the mixer on, its limiter already sets the final level; otherwise normalise.
    if (apvts.getRawParameterValue ("fx_mxOn")->load() < 0.5f) OfflineRenderer::normalise (audio, -1.0f);
    return OfflineRenderer::writeAudioFile (audio, sr, f);
}

// ============================================================================ pattern section
void ArpventchaProcessor::saveClipToLibrary()
{
    auto c = clip;
    Transforms::selectAll (c, false);
    library.push_back (c);
    sendChangeMessage();
}

void ArpventchaProcessor::buildChainIntoSequencer()
{
    std::vector<Clip> clips;
    std::vector<int> reps;
    for (auto& e : chain)
        if (e.clipIndex >= 0 && e.clipIndex < (int) library.size())
        {
            clips.push_back (library[(size_t) e.clipIndex]);
            reps.push_back (e.repeats);
        }
    if (clips.empty()) return;
    commitClip (Transforms::chain (clips, reps));
}

// ============================================================================ hosting
void ArpventchaProcessor::saveKnownPlugins()
{
    if (auto xml = knownPlugins.createXml()) xml->writeTo (knownPluginsFile());
}

bool ArpventchaProcessor::loadHostedPlugin (const juce::PluginDescription& d, juce::String& error)
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const int block = getBlockSize() > 0 ? getBlockSize() : 512;
    auto inst = formatManager.createPluginInstance (d, sr, block, error);
    if (inst == nullptr) return false;
    inst->enableAllBuses();
    inst->setRateAndBufferSizeDetails (sr, block);
    inst->prepareToPlay (sr, block);
    {
        const juce::ScopedLock sl (hostedLock);
        hostBuffer.setSize (juce::jmax (2, inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels()), block);
        std::swap (hosted, inst);
    }
    if (inst != nullptr) inst->releaseResources();
    sendChangeMessage();
    return true;
}

void ArpventchaProcessor::unloadHostedPlugin()
{
    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::ScopedLock sl (hostedLock);
        std::swap (old, hosted);
    }
    if (old != nullptr) old->releaseResources();
    sendChangeMessage();
}

juce::AudioProcessorEditor* ArpventchaProcessor::createEditor() { return new ArpventchaEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ArpventchaProcessor(); }
