#include "PluginProcessor.h"
#if JUCE_MAC || JUCE_IOS
 #include "Engine/AuV3Format.h"
#endif
#include "PluginEditor.h"
#include "Engine/NameGenerator.h"
#include "Engine/ExtraModes.h"
#include "Engine/HostedPresets.h"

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

    // 1.2: rests, loop end
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::rest, 1 }, "Rest", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { IDs::loopEnd, 1 }, "Loop End", juce::NormalisableRange<float> (0.0f, 1.0f, 0.0625f), 0.25f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            const int sixteenths = (int) std::round (v * 16.0f);
            if (sixteenths == 0) return juce::String ("Off");
            if (sixteenths == 16) return juce::String ("1 bar");
            int num = sixteenths, den = 16;
            while (num % 2 == 0 && den > 1) { num /= 2; den /= 2; }
            return juce::String (num) + "/" + juce::String (den) + " bar";
        })));
    addDescParams (layout, SynthParams::descriptors());
    addDescParams (layout, FxParams::descriptors());
    return layout;
}

namespace
{
const juce::StringArray& regenIds() { static const juce::StringArray a { IDs::density, IDs::range, IDs::length, IDs::rest, IDs::loopEnd }; return a; }

const SynthPreset* findFactoryPreset (const juce::String& name)
{
    for (auto& p : SynthPresets::factory())
        if (p.name == name) return &p;
    return nullptr;
}
} // namespace

ArpventchaProcessor::ArpventchaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    bindRaw (apvts, SynthParams::descriptors(), synthRaw);
    bindRaw (apvts, FxParams::descriptors(), fxRaw);
    for (auto& id : regenIds()) apvts.addParameterListener (id, this);

    formatManager.addDefaultFormats();
   #if JUCE_MAC || JUCE_IOS
    if (arp::AuV3Format::isAvailable()) formatManager.addFormat (new arp::AuV3Format());   // AU / AUv3 instruments
   #endif
    if (auto xml = juce::XmlDocument::parse (knownPluginsFile()))
        knownPlugins.recreateFromXml (*xml);

    rng.setSeedRandomly();
    seed = rng.nextInt64() & 0x7fffffff;
    clip.key = 2;
    clip.scaleIndex = 4; // Lydian: bright and magical first impression
    clip.progression = Theory::parseProgression ("I II vi V");
    genStyle = 2;
    if (auto* p = findFactoryPreset (currentPresetName)) applySynthPreset (*p);
    setPartPreset (bassPart, bassPresetName);
    setPartPreset (counterPart, counterPresetName);
    applyMixerPreset (Mixer::defaultPreset());
    regenPending.store (false);
    generateNew (false);
    startTimerHz (30);
}

ArpventchaProcessor::~ArpventchaProcessor()
{
    stopTimer();
    for (auto& id : regenIds()) apvts.removeParameterListener (id, this);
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
    bassSynth.prepare (sr, block);
    counterSynth.prepare (sr, block);
    mainMidi.ensureSize (16384);
    bassMidi.ensureSize (4096);
    counterMidi.ensureSize (4096);
    partBuffer.setSize (2, juce::jmax (1, block));
    player.prepare (sr);
    fxChain.prepare (sr, block);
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
    bool drivenByHost = false;
    const bool follow = apvts.getRawParameterValue (IDs::hostSync)->load() > 0.5f;
    if (follow && wrapperType != juce::AudioProcessor::wrapperType_Standalone)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                const bool hostPlay = pos->getIsPlaying();
                if (hostPlay && ! lastHostPlaying) hostStopLatch.store (false);   // the host was started: follow it again
                lastHostPlaying = hostPlay;
                if (hostPlay && ! hostStopLatch.load()) { drivenByHost = ! transport; transport = true; }
            }

    hostDriving.store (drivenByHost);
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    auto st = playerSettings (transport);
    st.recording = recording.load();
    player.process (midi, n, bpm, st);
    if (player.consumeSinglePassFinished()) playing.store (false);

    if (panicRequested.exchange (false))
    {
        player.allNotesOff (midi, 0);
        synth.allNotesOff (0, false);
        bassSynth.allNotesOff (0, false);
        counterSynth.allNotesOff (0, false);
        keyboardState.allNotesOff (0);
        fxChain.reset();
    }

    // piano-roll key previews go straight to the instrument, never through the arp
    previewMidi.clear();
    previewCollector.removeNextBlockOfMessages (previewMidi, n);
    if (! previewMidi.isEmpty()) midi.addEvents (previewMidi, 0, n, 0);

    const bool sound = apvts.getRawParameterValue (IDs::sound)->load() > 0.5f;

    // The bass (channel 2) and the counter melody (channel 3) go to their own instruments; everything else
    // goes to the melody instrument. `midi` itself stays complete for the MIDI output.
    mainMidi.clear();
    bassMidi.clear();
    counterMidi.clear();
    {
        const auto ps = playerSettings (false);
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const int ch = m.getChannel();
            if (ch > 0 && ch == ps.bassChannel && ch != ps.outChannel)         bassMidi.addEvent (m, meta.samplePosition);
            else if (ch > 0 && ch == ps.counterChannel && ch != ps.outChannel) counterMidi.addEvent (m, meta.samplePosition);
            else                                                               mainMidi.addEvent (m, meta.samplePosition);
        }
    }

    bool usedHosted = false;
    {
        const juce::ScopedTryLock tl (hostedLock);
        if (tl.isLocked() && hosted != nullptr)
        {
            usedHosted = true;
            hostedMidi.clear();
            if (sound) hostedMidi.addEvents (mainMidi, 0, n, 0);
            if (sound && bassFollowsMelody.load())
            {
                // the bass plays on the loaded instrument too (on channel 1: many synths listen to one channel)
                for (const auto meta : bassMidi)
                {
                    auto m = meta.getMessage();
                    if (m.getChannel() > 0) m.setChannel (1);
                    hostedMidi.addEvent (m, meta.samplePosition);
                }
                bassMidi.clear();
            }
            const int ch = juce::jmax (2, hostBuffer.getNumChannels());
            if (hostBuffer.getNumSamples() < n || hostBuffer.getNumChannels() < ch)
                hostBuffer.setSize (ch, n, false, false, true);
            juce::AudioBuffer<float> view (hostBuffer.getArrayOfWritePointers(), hostBuffer.getNumChannels(), n);
            view.clear();
            hosted->processBlock (view, hostedMidi);
            for (int c = 0; c < 2; ++c)
                buffer.copyFrom (c, 0, view, juce::jmin (c, view.getNumChannels() - 1), 0, n);
        }
    }
    if (! usedHosted)
    {
        synth.setParams (synthParamsSnapshot());
        synth.renderNextBlock (buffer, mainMidi, 0, n);
    }
    // bass and counter instruments, mixed in under the melody
    {
        auto renderPart = [&] (arp::HybridSynth& ps, const SynthParams* params, juce::MidiBuffer& pm, float gainDb)
        {
            if (params == nullptr) return;
            ps.setParams (*params);
            partBuffer.setSize (2, n, false, false, true);
            partBuffer.clear();
            ps.renderNextBlock (partBuffer, pm, 0, n);
            const float g = juce::Decibels::decibelsToGain (gainDb);
            for (int c = 0; c < juce::jmin (2, buffer.getNumChannels()); ++c) buffer.addFrom (c, 0, partBuffer, c, 0, n, g);
        };
        const auto bp = std::atomic_load (&bassParams), cp = std::atomic_load (&counterParams);
        if (bassFollowsMelody.load()) { const auto mp = synthParamsSnapshot(); renderPart (bassSynth, &mp, bassMidi, bassGainDb); }
        else                          renderPart (bassSynth, bp.get(), bassMidi, bassGainDb);
        renderPart (counterSynth, cp.get(), counterMidi, counterGainDb);
    }
    if (! sound) buffer.clear();

    fxChain.process (buffer, fxParamsSnapshot(), bpm, apvts.getRawParameterValue (IDs::fx)->load() > 0.5f);
    outLevel.store (juce::jmax (outLevel.load() * 0.9f, buffer.getMagnitude (0, n)));
}

ArpPlayer::Settings ArpventchaProcessor::playerSettings (bool transport) const
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    ArpPlayer::Settings st;
    st.transportPlaying = transport;
    st.loop = get (IDs::loop) > 0.5f;
    st.speed = get (IDs::speed);
    st.restartOnRelease = get (IDs::restart) > 0.5f;
    st.strumType = (int) get (IDs::strumType);
    st.strumMs = get (IDs::strum);
    st.strumVary = get (IDs::strumVary);
    st.chordMode = get (IDs::chord) > 0.5f;
    st.chordType = (int) get (IDs::chordType);
    st.octave = (int) std::round (get (IDs::octave));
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
    chainPlaying = false;   // any edit returns playback to the sequencer clip
    auto sp = std::make_shared<const Clip> (clip);
    retired.push_back (player.getClip());
    if (retired.size() > 32) retired.erase (retired.begin());
    player.setClip (sp);
    sendChangeMessage();
}

void ArpventchaProcessor::replaceCurrent (Clip c)
{
    clip = std::move (c);
    if (historyIndex >= 0 && historyIndex < (int) history.size()) history[(size_t) historyIndex] = clip;
    else { history = { clip }; historyIndex = 0; }
    pushClipToAudio();
}

void ArpventchaProcessor::commitClip (Clip c, bool pushUndo)
{
    c.clampToLength();
    clip = std::move (c);
    if (selectedBar >= clip.numBars()) selectedBar = -1;   // the selected bar no longer exists
    if (pushUndo)
    {
        if (historyIndex >= 0 && historyIndex < (int) history.size() && history[(size_t) historyIndex].sameContent (clip)
            && history[(size_t) historyIndex].lengthBeats == clip.lengthBeats)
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
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    GenParams g;
    g.mode = genMode;
    g.style = genStyle;
    g.section = genSection;
    g.density = get (IDs::density);
    g.range = get (IDs::range);
    g.lengthBars = (int) get (IDs::length);
    g.seed = seed;
    g.partsOn = partMelody | (bassOn ? partBass : 0) | (counterOn ? partCounter : 0);
    return g;
}

Clip ArpventchaProcessor::postProcess (Clip c, juce::int64 s, int noteLen) const
{
    Generator::applyRests (c, apvts.getRawParameterValue (IDs::rest)->load(), s);
    Generator::applyLoopEnd (c, apvts.getRawParameterValue (IDs::loopEnd)->load() * c.beatsPerBar());
    Transforms::setNoteLength (c, noteLen < 0 ? noteLength : noteLen, false);
    refreshParts (c);
    if (noteLen >= 0)
        for (auto* part : { &c.bass, &c.counter })
        {
            if (part->empty()) continue;
            Clip b = c; b.notes = *part; b.bass.clear(); b.counter.clear();
            Transforms::setNoteLength (b, noteLen, false);
            *part = b.notes;
        }
    return c;
}

void ArpventchaProcessor::refreshBass (Clip& c) const
{
    c.bass.clear();
    if (! bassOn) return;
    Clip b = ClipIO::melodyClip (c);
    b.notes = Generator::makeBass (c);
    Transforms::setNoteLength (b, noteLength, false);   // the note-length setting covers the bass too
    c.bass = b.notes;
    c.applyArrangement (partBass);
}

void ArpventchaProcessor::refreshCounter (Clip& c) const
{
    c.counter.clear();
    if (! counterOn) return;
    Clip b = ClipIO::melodyClip (c);
    b.notes = Generator::makeCounter (c, seed);
    Transforms::setNoteLength (b, noteLength, false);
    c.counter = b.notes;
    c.applyArrangement (partCounter);
}

void ArpventchaProcessor::setBassOn (bool on)
{
    bassOn = on;
    // a song's arrangement depends on which parts are on: write it again (same seed)
    if (clip.mode == GenMode::Song && genMode == GenMode::Song && ! clip.arrangement.empty()) { generateNew (false); return; }
    Clip c = clip;
    refreshBass (c);
    commitClip (c);
}

void ArpventchaProcessor::setCounterOn (bool on)
{
    counterOn = on;
    if (clip.mode == GenMode::Song && genMode == GenMode::Song && ! clip.arrangement.empty()) { generateNew (false); return; }
    Clip c = clip;
    refreshCounter (c);
    commitClip (c);
}

void ArpventchaProcessor::setGenMode (GenMode m)
{
    if (m != genMode && (m == GenMode::Theme || m == GenMode::Song))
    {
        bassOn = true;      // themes and songs bring bass and counter melody with them
        counterOn = true;
    }
    genMode = m;
}

juce::StringArray ArpventchaProcessor::partPresetNames (int part)
{
    juce::StringArray first, rest;
    const juce::StringArray counterCats { "Strings", "Flute & Lead", "Woodwind & Brass", "Choir", "Dreamy Piano" };
    for (auto& p : SynthPresets::all())
    {
        const bool fits = part == bassPart ? (p.category == "Bass" || p.category == "Drone & Bass")
                                           : counterCats.contains (p.category);
        (fits ? first : rest).add (p.name);
    }
    first.addArray (rest);
    if (part == bassPart) first.insert (0, sameAsMelody());
    return first;
}

void ArpventchaProcessor::setPartPreset (int part, const juce::String& name)
{
    if (part == bassPart && name == sameAsMelody())
    {
        bassPresetName = name;
        bassFollowsMelody = true;
        std::atomic_store (&bassParams, std::shared_ptr<const SynthParams>());
        sendChangeMessage();
        return;
    }
    SynthParams sp = defaultsOf (SynthParams::descriptors());
    bool found = false;
    for (auto& p : SynthPresets::all())
        if (p.name == name) { applyValues (sp, SynthParams::descriptors(), p.values); found = true; break; }
    if (! found) return;
    auto ptr = std::make_shared<const SynthParams> (sp);
    if (part == bassPart) { bassPresetName = name; std::atomic_store (&bassParams, ptr); bassFollowsMelody = false; }
    else                  { counterPresetName = name; std::atomic_store (&counterParams, ptr); }
    sendChangeMessage();
}

void ArpventchaProcessor::setNoteLength (int index)
{
    noteLength = juce::jlimit (0, Transforms::noteLengthNames().size() - 1, index);
    if (noteLength == 0) { sendChangeMessage(); return; }   // Free: leave the current notes alone
    const int len = noteLength;
    applyTransform ([len] (Clip& c) { Transforms::setNoteLength (c, len, true); });
}

Clip ArpventchaProcessor::confine (Clip c) const
{
    return selectedBar >= 0 ? Transforms::mergeBar (clip, c, selectedBar) : c;
}

void ArpventchaProcessor::setSelectedBar (int bar)
{
    selectedBar = bar >= 0 && bar < clip.numBars() ? bar : -1;
    sendChangeMessage();
}

void ArpventchaProcessor::applyTransform (const std::function<void (Clip&)>& fn)
{
    Clip c = clip;
    Transforms::applyInBar (c, selectedBar, fn);
    commitClip (c);
}

void ArpventchaProcessor::generateNew (bool newSeed)
{
    if (newSeed) seed = rng.nextInt64() & 0x7fffffff;
    commitClip (confine (postProcess (Generator::generate (clip, genParams()), seed)));
}

void ArpventchaProcessor::applyMoodContext (Clip& c, int mood, juce::Random& r) const
{
    const auto m = ExtraModes::moodContext (mood, r);
    if (! isLocked ("scale"))       c.scaleIndex = m.scaleIndex;
    if (! isLocked ("bpm"))         c.bpm = m.bpm;
    if (! isLocked ("progression") && m.progression.isNotEmpty()) c.progression = Theory::parseProgression (m.progression);
}

void ArpventchaProcessor::pickMood (int mood)
{
    setGenMode (genMode == GenMode::Song ? GenMode::Song : GenMode::Theme);   // songs use the same moods
    genStyle = juce::jlimit (0, (int) ExtraModes::moods().size() - 1, mood);
    Clip ctx = clip;
    applyMoodContext (ctx, genStyle, rng);
    seed = rng.nextInt64() & 0x7fffffff;
    commitClip (confine (postProcess (Generator::generate (ctx, genParams()), seed)));
}

void ArpventchaProcessor::regenerateFromKnobs()
{
    // Same seed => density/range/length/rest changes reshape the current idea instead of replacing it.
    auto c = postProcess (Generator::generate (clip, genParams()), seed);
    c.name = clip.name;
    commitClip (confine (c));
}

std::vector<int> ArpventchaProcessor::makeInversions()
{
    Clip c = clip;
    auto inv = Transforms::inversions (c, rng, selectedBar);
    bool any = false;
    for (auto k : inv) any |= k >= 0;
    if (! any) return {};
    refreshParts (c);
    commitClip (confine (c));
    return inv;
}

void ArpventchaProcessor::makeVariation()
{
    auto c = Generator::variation (clip, rng);
    refreshParts (c);
    commitClip (confine (c));
}

void ArpventchaProcessor::diceContext (Clip& c, juce::Random& r) const
{
    if (! isLocked ("key"))    c.key = r.nextInt (12);
    if (! isLocked ("scale"))  c.scaleIndex = r.nextInt ((int) Theory::scales().size());
    if (! isLocked ("sig"))
    {
        static const int weights[] = { 1, 3, 6, 1, 3, 1, 1, 1, 1, 1 }; // favour 4/4, 3/4, 6/8
        int total = 0; for (auto w : weights) total += w;
        int pick = r.nextInt (total), i = 0;
        while (pick >= weights[i]) pick -= weights[i++];
        c.sig = Theory::timeSigs()[(size_t) i];
    }
    if (! isLocked ("bpm"))    c.bpm = std::round (60.0 + r.nextFloat() * 68.0);
    if (! isLocked ("progression"))
    {
        auto presets = Theory::progressionPresets();
        c.progression = Theory::parseProgression (presets[r.nextInt (presets.size())]);
    }
}

void ArpventchaProcessor::rollDice()
{
    auto r = [this] (float lo, float hi) { return lo + rng.nextFloat() * (hi - lo); };
    Clip c = clip;
    if (! isLocked ("section")) genSection = rng.nextInt (Generator::sectionNames().size());
    if (! isLocked ("mode"))    genMode = Generator::randomMode (rng);
    if (! isLocked ("style"))   genStyle = rng.nextInt (Generator::stylesFor (genMode).size());
    else                        genStyle = juce::jlimit (0, Generator::stylesFor (genMode).size() - 1, genStyle);
    const bool inBar = selectedBar >= 0;   // a selected bar: only its notes change, the clip's context stays
    if (! inBar) diceContext (c, rng);
    if (! inBar && (genMode == GenMode::Theme || genMode == GenMode::Song)) applyMoodContext (c, genStyle, rng);
    if (! isLocked ("density")) setParamValue (apvts, IDs::density, r (0.25f, 0.9f));
    if (! isLocked ("range"))   setParamValue (apvts, IDs::range, r (0.1f, 0.8f));
    if (! isLocked ("rest"))    setParamValue (apvts, IDs::rest, rng.nextFloat() < 0.5f ? 0.0f : r (0.05f, 0.4f));
    if (! isLocked ("speed") && ! inBar)
    {
        static const float speeds[] = { 0.5f, 1.0f, 1.0f, 1.0f, 1.5f, 2.0f };
        setParamValue (apvts, IDs::speed, speeds[rng.nextInt (6)]);
    }
    if (! isLocked ("length") && ! inBar)
    {
        static const int bars[] = { 2, 4, 4, 4, 8 };
        setParamValue (apvts, IDs::length, (float) bars[rng.nextInt (5)]);
    }
    if (! isLocked ("noteLength")) noteLength = rng.nextFloat() < 0.5f ? 0 : 1 + rng.nextInt (Transforms::noteLengthNames().size() - 1);
    if (! isLocked ("chordType") && ! inBar) setParamValue (apvts, IDs::chordType, (float) rng.nextInt ((int) Theory::chordTypes().size()));
    if (! isLocked ("instrument") && hosted == nullptr && ! inBar) randomSynthPreset();
    diceHostedPreset = {};
    if (! isLocked ("vstPreset") && hosted != nullptr && ! inBar) diceHostedPreset = randomHostedPreset();

    regenPending.store (false); // we regenerate right now
    if (inBar)
    {
        seed = rng.nextInt64() & 0x7fffffff;
        Clip full = postProcess (Generator::generate (clip, genParams()), seed);
        Transforms::selectAll (full, false);
        if (! isLocked ("vel"))  Transforms::randomizeVelocities (full, rng);
        if (! isLocked ("gate")) Transforms::randomizeGates (full, rng);
        commitClip (confine (full));
        return;
    }
    clip = c;
    generateNew (true);

    // velocity / gate lanes are re-rolled too, unless locked
    Clip x = clip;
    Transforms::selectAll (x, false);
    if (! isLocked ("vel"))  Transforms::randomizeVelocities (x, rng);
    if (! isLocked ("gate")) Transforms::randomizeGates (x, rng);
    replaceCurrent (x);
}

void ArpventchaProcessor::randomizeVelocities()
{
    applyTransform ([this] (Clip& c) { Transforms::randomizeVelocities (c, rng); });
}

void ArpventchaProcessor::randomizeGates()
{
    applyTransform ([this] (Clip& c) { Transforms::randomizeGates (c, rng); });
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

    // the chain preview ends when its single pass (or the transport) stops
    if (chainPlaying && ! playing.load()) stopChain();

    if (recording.load())
    {
        bool any = false;
        player.recordFifo.drain ([this, &any] (const RecEvent& e) { recEvents.push_back (e); any = true; });
        if (any || ! recPreview.empty())
        {
            recPreview.clear();
            for (auto& t : takeNotes (player.getRecordBeat()))
            {
                auto nn = t.note;
                nn.start += t.strum;
                recPreview.push_back (nn);
            }
        }
        if (any) ++recPreviewVersion;
    }

    if (wasRecordingUi && ! recording.load()) finishRecording();
    wasRecordingUi = recording.load();
}

// ============================================================================ transport / recording
void ArpventchaProcessor::setPlaying (bool p)
{
    if (! p) hostStopLatch.store (true);   // Stop wins over a running host transport
    playing.store (p);
    if (! p && recording.load()) setRecording (false);
}

void ArpventchaProcessor::stopPressed()
{
    if (chainPlaying) { stopChain(); return; }
    hostStopLatch.store (true);   // also stops playback that follows the host's transport
    if (playing.load() || recording.load()) setPlaying (false);   // first press: pause where we are
    else { seek (0.0); panic(); }                                 // second press: back to the start
}

void ArpventchaProcessor::seek (double beat)
{
    auto pc = player.getClip();
    const double len = pc != nullptr ? pc->lengthBeats : clip.lengthBeats;
    player.seek (juce::jlimit (0.0, juce::jmax (0.0, len), beat));
}

void ArpventchaProcessor::setRecording (bool r)
{
    if (r)
    {
        if (chainPlaying) stopChain();
        recEvents.clear();
        recPreview.clear();
        player.recordFifo.drain ([] (const RecEvent&) {});
        recStartPos = player.getPlayheadBeat();
        if (recStartPos >= clip.lengthBeats - 1.0e-6) recStartPos = 0;
        ++recPreviewVersion;
        if (recLoop) setParamValue (apvts, IDs::loop, 1.0f);   // loop recording needs a looping clip
        recording.store (true);
        wasRecordingUi = true;
        if (! playing.load()) setPlaying (true);   // chord mode records its chords from the transport too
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
    // Positions are the *unstrummed* chord start; the strum offset is carried separately so
    // quantizing snaps the chord, not each strummed note.
    const bool clipTime = recLoop || recOverdub;
    const double factor = clipTime ? speed : 1.0;
    auto place = [&] (const RecEvent& e)
    {
        const double b = e.beat - e.strum;
        if (recLoop)
        {
            if (e.clipPos >= 0) return e.clipPos;
            return std::fmod (recStartPos + b * speed, len);
        }
        return recOverdub ? recStartPos + b * speed : b;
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
            out.push_back ({ n, e.beat, e.strum * factor });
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
    wasRecordingUi = false;
    player.recordFifo.drain ([this] (const RecEvent& e) { recEvents.push_back (e); });
    double last = 0;
    for (auto& e : recEvents) last = juce::jmax (last, e.beat);
    auto take = takeNotes (last);
    recEvents.clear();
    recPreview.clear();
    ++recPreviewVersion;
    if (take.empty()) { sendChangeMessage(); return; }

    const double speed = juce::jmax (0.0625, (double) apvts.getRawParameterValue (IDs::speed)->load());
    const double bpb = clip.beatsPerBar();
    const double grid = clip.grid;
    const bool linear = ! recLoop && ! recOverdub;

    // Snap the chord start (not the strummed note) to the grid, then put the strum back.
    auto toNotes = [&] (const std::vector<TakeNote>& tk, double shift, double len, bool wrap)
    {
        std::vector<Note> out;
        for (auto& t : tk)
        {
            Note n = t.note;
            n.start -= shift;
            if (snapRecording)
            {
                n.start = std::round (n.start / grid) * grid;
                n.length = juce::jmax (grid, std::round (n.length / grid) * grid);
            }
            n.start += t.strum;
            if (wrap && len > 0) { n.start = std::fmod (n.start, len); if (n.start < 0) n.start += len; }
            n.selected = false;
            out.push_back (n);
        }
        return out;
    };

    if (linear)
    {
        // A linear take becomes a new clip, trimmed to the bar so it starts musically.
        double first = 1e9;
        for (auto& t : take) first = juce::jmin (first, t.note.start);
        const double shift = std::floor (first / bpb) * bpb;
        double maxEnd = 0;
        for (auto& t : take) maxEnd = juce::jmax (maxEnd, t.note.start - shift + t.strum + t.note.length);
        const double len = juce::jmax (bpb, std::ceil (maxEnd / bpb - 0.02) * bpb);
        Clip rc = clip;
        rc.lengthBeats = len;
        rc.notes = toNotes (take, shift, len, false);
        rc.name = NameGenerator::generate (rc, rng) + " (Take)";
        commitClip (rc);
        library.push_back (clip);
        sendChangeMessage();
        return;
    }

    double newLen = clip.lengthBeats;
    if (! recLoop)
    {
        // Linear overdub: the clip grows if the take runs past its end.
        double maxEnd = 0;
        for (auto& t : take) maxEnd = juce::jmax (maxEnd, t.note.start + t.strum + t.note.length);
        newLen = juce::jmax (newLen, std::ceil (maxEnd / bpb - 0.02) * bpb);
    }
    if (recLoop && ! recOverdub)
    {
        // Replace: keep the most recent loop's worth of notes.
        const double window = newLen / speed;
        take.erase (std::remove_if (take.begin(), take.end(), [&] (const TakeNote& t) { return t.onBeat < last - window - 1.0e-6; }), take.end());
    }
    Clip c = clip;
    c.lengthBeats = newLen;
    if (! recOverdub) c.notes.clear();
    for (auto& n : c.notes) n.selected = false;
    for (auto n : toNotes (take, 0.0, newLen, recLoop))
    {
        bool dup = false;
        for (auto& e : c.notes)
            if (e.pitch == n.pitch && std::abs (e.start - n.start) < 0.05) { dup = true; break; }
        if (! dup) c.notes.push_back (n);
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

/** The HOSTED child to restore: 1.2 files may hold one per hand ("hand" 1 was the left hand: ignored). */
static juce::ValueTree findHosted (const juce::ValueTree& v)
{
    for (auto c : v)
        if (c.hasType ("HOSTED") && (int) c.getProperty ("hand", 0) == 0) return c;
    return {};
}

juce::ValueTree ArpventchaProcessor::hostedState() const
{
    if (hosted == nullptr) return {};
    juce::ValueTree v ("HOSTED");
    if (auto xml = hosted->getPluginDescription().createXml())
        v.setProperty ("desc", xml->toString(), nullptr);
    juce::MemoryBlock mb;
    hosted->getStateInformation (mb);
    v.setProperty ("state", mb.toBase64Encoding(), nullptr);
    return v;
}

void ArpventchaProcessor::restoreHosted (const juce::ValueTree& v)
{
    auto xml = juce::XmlDocument::parse (v.getProperty ("desc").toString());
    if (xml == nullptr) return;
    juce::PluginDescription d;
    if (! d.loadFromXml (*xml)) return;
    juce::MemoryBlock mb;
    mb.fromBase64Encoding (v.getProperty ("state").toString());
    bool needsAsync = false;
    for (auto* fmt : formatManager.getFormats())
        if (fmt->getName() == d.pluginFormatName && fmt->requiresUnblockedMessageThreadDuringCreation (d)) needsAsync = true;
    if (needsAsync && juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        loadHostedPluginAsync (d, {}, mb);   // AUv3 instruments are created asynchronously
        return;
    }
    juce::String err;
    if (! loadHostedPlugin (d, err)) return;
    const juce::ScopedLock sl (hostedLock);
    if (hosted != nullptr && mb.getSize() > 0) hosted->setStateInformation (mb.getData(), (int) mb.getSize());
}

bool ArpventchaProcessor::saveInstrumentTemplate (const juce::String& name)
{
    auto v = paramsSubset (apvts, "s_", "INSTRUMENT_TEMPLATE");
    v.setProperty ("version", 2, nullptr);
    v.setProperty ("templateName", name, nullptr);
    v.setProperty ("presetName", currentPresetName, nullptr);
    v.setProperty ("category", currentPresetCategory, nullptr);
    auto hs = hostedState();
    if (hs.isValid()) v.appendChild (hs, nullptr);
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
    const auto tname = v.getProperty ("templateName", f.getFileNameWithoutExtension()).toString();
    currentPresetName = v.getProperty ("presetName", tname).toString();
    currentPresetCategory = v.getProperty ("category", "User").toString();
    if ((int) v.getProperty ("version", 1) >= 2)
    {
        // version 2 templates carry the VST3 instrument (and its patch)
        auto hv = findHosted (v);
        if (hv.isValid()) restoreHosted (hv);
        else unloadHostedPlugin();
    }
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

// ============================================================================ generator templates
bool ArpventchaProcessor::saveGeneratorTemplate (const juce::File& f)
{
    juce::ValueTree v ("GEN_TEMPLATE");
    v.setProperty ("version", 1, nullptr);
    v.setProperty ("templateName", f.getFileNameWithoutExtension(), nullptr);
    v.appendChild (apvts.copyState(), nullptr);   // every parameter: generator, performance, synth, FX, mixer

    juce::ValueTree x ("SETTINGS");
    x.setProperty ("genMode", (int) genMode, nullptr);
    x.setProperty ("genStyle", genStyle, nullptr);
    x.setProperty ("genSection", genSection, nullptr);
    x.setProperty ("bassOn", bassOn, nullptr);
    x.setProperty ("counterOn", counterOn, nullptr);
    x.setProperty ("bassPreset", bassPresetName, nullptr);
    x.setProperty ("counterPreset", counterPresetName, nullptr);
    x.setProperty ("noteLength", noteLength, nullptr);
    x.setProperty ("exportKey", exportKey, nullptr);
    x.setProperty ("exportOctave", exportOctave, nullptr);
    x.setProperty ("mixerPreset", currentMixerPreset, nullptr);
    x.setProperty ("presetName", currentPresetName, nullptr);
    x.setProperty ("presetCategory", currentPresetCategory, nullptr);
    x.setProperty ("snapRec", snapRecording, nullptr);
    juce::StringArray lk;
    for (auto& kv : locks) if (kv.second) lk.add (kv.first);
    x.setProperty ("locks", lk.joinIntoString (","), nullptr);
    v.appendChild (x, nullptr);

    auto ctx = clip.toValueTree();   // key, scale, time signature, BPM, progression, grid... but no notes
    for (int i = ctx.getNumChildren(); --i >= 0;) ctx.removeChild (i, nullptr);
    v.appendChild (ctx, nullptr);

    if (auto xml = v.createXml()) return xml->writeTo (f);
    return false;
}

bool ArpventchaProcessor::loadGeneratorTemplate (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    auto v = juce::ValueTree::fromXml (*xml);
    if (! v.hasType ("GEN_TEMPLATE")) return false;

    auto params = v.getChildWithName (apvts.state.getType());
    if (params.isValid())
        for (auto p : params)
            if (p.hasProperty ("id") && apvts.getParameter (p.getProperty ("id").toString()) != nullptr)
                setParamValue (apvts, p.getProperty ("id").toString(), (float) (double) p.getProperty ("value"));

    auto x = v.getChildWithName ("SETTINGS");
    genMode = genModeFromInt ((int) x.getProperty ("genMode", (int) genMode));
    genStyle = juce::jlimit (0, Generator::stylesFor (genMode).size() - 1, (int) x.getProperty ("genStyle", genStyle));
    setGenSection (x.getProperty ("genSection", genSection));
    bassOn = x.getProperty ("bassOn", bassOn);
    counterOn = x.getProperty ("counterOn", counterOn);
    setPartPreset (bassPart, x.getProperty ("bassPreset", bassPresetName).toString());
    setPartPreset (counterPart, x.getProperty ("counterPreset", counterPresetName).toString());
    noteLength = juce::jlimit (0, Transforms::noteLengthNames().size() - 1, (int) x.getProperty ("noteLength", noteLength));
    exportKey = juce::jlimit (-1, 11, (int) x.getProperty ("exportKey", exportKey));
    exportOctave = juce::jlimit (-2, 2, (int) x.getProperty ("exportOctave", exportOctave));
    currentMixerPreset = x.getProperty ("mixerPreset", currentMixerPreset);
    currentPresetName = x.getProperty ("presetName", currentPresetName).toString();
    currentPresetCategory = x.getProperty ("presetCategory", currentPresetCategory).toString();
    snapRecording = x.getProperty ("snapRec", snapRecording);
    locks.clear();
    for (auto& k : juce::StringArray::fromTokens (x.getProperty ("locks", "").toString(), ",", ""))
        if (k.isNotEmpty()) locks[k] = true;

    auto ctxTree = v.getChildWithName ("CLIP");
    if (ctxTree.isValid())
    {
        auto ctx = Clip::fromValueTree (ctxTree);
        Clip c = clip;
        c.key = ctx.key; c.scaleIndex = ctx.scaleIndex; c.sig = ctx.sig; c.bpm = ctx.bpm;
        c.progression = ctx.progression; c.grid = ctx.grid; c.rootOctave = ctx.rootOctave;
        replaceCurrent (c);
    }
    regenPending.store (false);
    generateNew (false);   // same seed, the template's settings (undoable)
    regenPending.store (false);
    sendChangeMessage();
    return true;
}

// ============================================================================ state
juce::ValueTree ArpventchaProcessor::extraState() const
{
    juce::ValueTree v ("EXTRA");
    v.setProperty ("genMode", (int) genMode, nullptr);
    v.setProperty ("genStyle", genStyle, nullptr);
    v.setProperty ("genSection", genSection, nullptr);
    v.setProperty ("seed", (juce::int64) seed, nullptr);
    v.setProperty ("theme", themeName, nullptr);
    v.setProperty ("uiScale", uiScale, nullptr);
    v.setProperty ("mobileLayout", mobileLayout, nullptr);
    v.setProperty ("presetName", currentPresetName, nullptr);
    v.setProperty ("presetCategory", currentPresetCategory, nullptr);
    v.setProperty ("snapRec", snapRecording, nullptr);
    v.setProperty ("recLoop", recLoop, nullptr);
    v.setProperty ("recOverdub", recOverdub, nullptr);
    v.setProperty ("mixerPreset", currentMixerPreset, nullptr);
    v.setProperty ("exportKey", exportKey, nullptr);
    v.setProperty ("exportOctave", exportOctave, nullptr);
    v.setProperty ("bassOn", bassOn, nullptr);
    v.setProperty ("counterOn", counterOn, nullptr);
    v.setProperty ("bassPreset", bassPresetName, nullptr);
    v.setProperty ("counterPreset", counterPresetName, nullptr);
    v.setProperty ("noteLength", noteLength, nullptr);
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

    auto hs = hostedState();
    if (hs.isValid()) v.appendChild (hs, nullptr);
    return v;
}

void ArpventchaProcessor::restoreExtraState (const juce::ValueTree& v)
{
    genMode = genModeFromInt ((int) v.getProperty ("genMode", 0));
    genStyle = v.getProperty ("genStyle", 0);
    setGenSection (v.getProperty ("genSection", 0));
    seed = (juce::int64) v.getProperty ("seed", 1);
    themeName = v.getProperty ("theme", themeName).toString();
    uiScale = (float) (double) v.getProperty ("uiScale", 1.0);
    mobileLayout = (bool) v.getProperty ("mobileLayout", mobileLayout);
    currentPresetName = v.getProperty ("presetName", currentPresetName).toString();
    currentPresetCategory = v.getProperty ("presetCategory", currentPresetCategory).toString();
    snapRecording = v.getProperty ("snapRec", true);
    recLoop = v.getProperty ("recLoop", false);
    recOverdub = v.getProperty ("recOverdub", false);
    currentMixerPreset = v.getProperty ("mixerPreset", Mixer::defaultPreset());
    exportKey = juce::jlimit (-1, 11, (int) v.getProperty ("exportKey", -1));
    exportOctave = juce::jlimit (-2, 2, (int) v.getProperty ("exportOctave", 0));
    bassOn = v.getProperty ("bassOn", false);
    counterOn = v.getProperty ("counterOn", false);
    setPartPreset (bassPart, v.getProperty ("bassPreset", "Double Bass (pizz.)").toString());
    setPartPreset (counterPart, v.getProperty ("counterPreset", "Solo Cello").toString());
    noteLength = juce::jlimit (0, Transforms::noteLengthNames().size() - 1, (int) v.getProperty ("noteLength", 0));
    locks.clear();
    for (auto& k : juce::StringArray::fromTokens (v.getProperty ("locks", "").toString(), ",", ""))
        if (k.isNotEmpty() && k != "lh") locks[k] = true;

    for (auto c : v)
        if (c.hasType ("CLIP") && c.getProperty ("role").toString() != "left")   // 1.2 left-hand clips are ignored
            commitClip (Clip::fromValueTree (c), true);

    library.clear();
    for (auto c : v.getChildWithName ("LIBRARY")) library.push_back (Clip::fromValueTree (c));
    chain.clear();
    for (auto e : v.getChildWithName ("CHAIN"))
        chain.push_back ({ (int) e.getProperty ("i", 0), (int) e.getProperty ("r", 1) });

    auto hv = findHosted (v);
    if (hv.isValid()) restoreHosted (hv);
    sendChangeMessage();
}

void ArpventchaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("ARPVENTCHA");
    root.setProperty ("version", 3, nullptr);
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
    if (params.isValid()) apvts.replaceState (params);   // unknown (1.2 lh_*) properties are ignored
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
Clip ArpventchaProcessor::bakeClip (const Clip& c, int passes) const
{
    auto out = OfflineRenderer::bake (c, playerSettings (true), passes);
    Transforms::transposeForExport (out, exportKey, exportOctave);
    return out;
}

juce::String ArpventchaProcessor::exportBaseName (const Clip& src) const
{
    Clip c = src;
    c.notes.clear();
    Transforms::transposeForExport (c, exportKey, 0);
    return ClipIO::exportBaseName (c);
}

bool ArpventchaProcessor::exportClipMidi (const Clip& c, const juce::File& f)
{
    // melody file + "<name> Bass.mid" / "<name> Counter.mid" / "<name> All Parts.mid" when the clip has those parts
    ClipIO::deletePartFiles (f);
    return ! ClipIO::writeMidiWithParts (bakeClip (c, 1), f).isEmpty();
}

juce::StringArray ArpventchaProcessor::writeTempMidiForDrag()
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ArpventchaDrag");
    dir.createDirectory();
    auto f = dir.getChildFile (ClipIO::safeFileName (exportBaseName()) + ".mid");
    ClipIO::deletePartFiles (f);
    juce::StringArray paths;
    for (auto& w : ClipIO::writeMidiWithParts (bakeClip (clip, 1), f)) paths.add (w.getFullPathName());
    return paths;
}

juce::AudioBuffer<float> ArpventchaProcessor::renderHosted (const Clip& baked, double sr, double tail)
{
    const juce::ScopedLock sl (hostedLock); // the audio thread outputs silence meanwhile
    if (hosted == nullptr) return {};
    const int block = getBlockSize() > 0 ? getBlockSize() : 512;
    double lastBeat = baked.lengthBeats;
    for (auto& n : baked.notes) lastBeat = juce::jmax (lastBeat, n.start + n.playedLength());
    const int total = (int) ((lastBeat * 60.0 / juce::jmax (1.0, baked.bpm) + tail) * sr);

    ArpPlayer p;   // plays the baked notes as they are: no chord, strum or octave processing
    p.prepare (sr);
    auto c = baked;
    c.lengthBeats = lastBeat + 1.0;
    p.setClip (std::make_shared<Clip> (c));
    ArpPlayer::Settings st;
    st.transportPlaying = true;
    st.loop = false;

    hosted->reset();
    juce::AudioBuffer<float> out (2, juce::jmax (1, total));
    out.clear();
    juce::AudioBuffer<float> tmp (juce::jmax (2, hosted->getTotalNumInputChannels(), hosted->getTotalNumOutputChannels()), block);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        midi.clear();
        p.process (midi, n, baked.bpm, st);
        juce::AudioBuffer<float> view (tmp.getArrayOfWritePointers(), tmp.getNumChannels(), n);
        view.clear();
        hosted->processBlock (view, midi);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, view, juce::jmin (ch, view.getNumChannels() - 1), 0, n);
        if ((pos / block) % 32 == 0) OfflineRenderer::Progress::update ((float) pos / (float) juce::jmax (1, total));
    }
    hosted->reset();
    return out;
}

juce::AudioBuffer<float> ArpventchaProcessor::renderAudio (const Clip& baked, double tail)
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    using namespace OfflineRenderer;
    std::vector<juce::AudioBuffer<float>> parts;
    std::vector<float> gains;
    const auto melody = ClipIO::melodyClip (baked);
    const bool hasBass = ! baked.bass.empty(), hasCounter = ! baked.counter.empty();
    const float partShare = (hasBass ? 0.15f : 0.0f) + (hasCounter ? 0.15f : 0.0f);
    float at = 0.0f;
    // melody: the loaded VST3 / AUv3, or the built-in synth
    Progress::stage (at, at + 0.75f - partShare); at += 0.75f - partShare;
    const bool bassOnMelody = hasBass && bassFollowsMelody.load();
    if (hosted != nullptr)
    {
        // the bass on the same instrument: render it with the melody through the loaded plugin
        auto withBass = melody;
        if (bassOnMelody) { withBass.notes.insert (withBass.notes.end(), baked.bass.begin(), baked.bass.end()); withBass.sortNotes(); }
        parts.push_back (renderHosted (withBass, sr, tail));
    }
    else parts.push_back (renderDry (melody, synthParamsSnapshot(), sr, tail));
    gains.push_back (0.0f);
    if (bassOnMelody && hosted == nullptr)
    {
        Progress::stage (at, at + 0.15f); at += 0.15f;
        parts.push_back (renderDry (ClipIO::bassClip (baked), synthParamsSnapshot(), sr, tail));
        gains.push_back (bassGainDb);
    }
    // bass and counter melody on their own instruments
    if (auto bp = std::atomic_load (&bassParams); hasBass && ! bassOnMelody && bp != nullptr)
    {
        Progress::stage (at, at + 0.15f); at += 0.15f;
        parts.push_back (renderDry (ClipIO::bassClip (baked), *bp, sr, tail));
        gains.push_back (bassGainDb);
    }
    if (auto cp = std::atomic_load (&counterParams); hasCounter && cp != nullptr)
    {
        Progress::stage (at, at + 0.15f); at += 0.15f;
        parts.push_back (renderDry (ClipIO::counterClip (baked), *cp, sr, tail));
        gains.push_back (counterGainDb);
    }
    Progress::stage (0.75f, 0.92f);
    auto mix = mixAndMaster (parts, gains, fxParamsSnapshot(), baked.bpm, sr,
                             apvts.getRawParameterValue (IDs::fx)->load() > 0.5f);
    Progress::stage (0.92f, 1.0f);
    // With the mixer on, its limiter already sets the final level; otherwise normalise.
    if (apvts.getRawParameterValue ("fx_mxOn")->load() < 0.5f) OfflineRenderer::normalise (mix, -1.0f);
    return mix;
}

bool ArpventchaProcessor::exportClipAudio (const Clip& c, const juce::File& f, int passes, double tail)
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    auto audio = renderAudio (bakeClip (c, passes), tail);
    return OfflineRenderer::writeAudioFile (audio, sr, f);
}

// ============================================================================ batch
Clip ArpventchaProcessor::makeRandomClip (const Clip& context, juce::Random& r, bool dice) const
{
    auto rr = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    Clip ctx = context;
    ctx.notes.clear();
    auto g = genParams();
    g.seed = r.nextInt64() & 0x7fffffff;
    if (dice)
    {
        diceContext (ctx, r);
        if (! isLocked ("section")) g.section = r.nextInt (Generator::sectionNames().size());
        if (! isLocked ("mode"))    g.mode = Generator::randomMode (r);
        if (! isLocked ("style"))   g.style = r.nextInt (Generator::stylesFor (g.mode).size());
        g.style = juce::jlimit (0, Generator::stylesFor (g.mode).size() - 1, g.style);
        if (g.mode == GenMode::Theme || g.mode == GenMode::Song) applyMoodContext (ctx, g.style, r);
        if (! isLocked ("density")) g.density = rr (0.25f, 0.9f);
        if (! isLocked ("range"))   g.range = rr (0.1f, 0.8f);
        if (! isLocked ("length"))  { static const int bars[] = { 2, 4, 4, 4, 8 }; g.lengthBars = bars[r.nextInt (5)]; }
    }
    int noteLen = noteLength;
    if (dice && ! isLocked ("noteLength")) noteLen = r.nextFloat() < 0.5f ? 0 : 1 + r.nextInt (Transforms::noteLengthNames().size() - 1);
    auto c = postProcess (Generator::generate (ctx, g), g.seed, noteLen);
    if (dice)
    {
        if (! isLocked ("vel"))  Transforms::randomizeVelocities (c, r);
        if (! isLocked ("gate")) Transforms::randomizeGates (c, r);
    }
    return c;
}

juce::String ArpventchaProcessor::exportItem (const Clip& item, const juce::File& folder, bool midi, bool mp3, bool wav)
{
    auto baked = bakeClip (item, 1);
    const auto base = ClipIO::safeFileName (ClipIO::exportBaseName (baked));
    // one unique stem for every file type of this item
    juce::String stem = base;
    for (int i = 2; folder.getChildFile (stem + ".mid").exists() || folder.getChildFile (stem + ".mp3").exists()
                    || folder.getChildFile (stem + ".wav").exists() || folder.getChildFile (stem + " Bass.mid").exists()
                    || folder.getChildFile (stem + " Counter.mid").exists(); ++i)
        stem = base + " (" + juce::String (i) + ")";
    bool ok = true;
    if (midi) ok = ! ClipIO::writeMidiWithParts (baked, folder.getChildFile (stem + ".mid")).isEmpty() && ok;
    if (mp3 || wav)
    {
        const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
        auto audio = renderAudio (baked, 5.0);
        if (mp3) ok = OfflineRenderer::writeAudioFile (audio, sr, folder.getChildFile (stem + ".mp3")) && ok;
        if (wav) ok = OfflineRenderer::writeAudioFile (audio, sr, folder.getChildFile (stem + ".wav")) && ok;
    }
    return ok ? stem : juce::String();
}

// ============================================================================ editing / import / mixer
void ArpventchaProcessor::clearAll()
{
    applyTransform ([] (Clip& c) { c.notes.clear(); c.bass.clear(); c.counter.clear(); });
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
    c.arrangement.clear();
    c.clampToLength();
    refreshParts (c);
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

// ============================================================================ pattern section
void ArpventchaProcessor::saveClipToLibrary()
{
    auto c = clip;
    Transforms::selectAll (c, false);
    library.push_back (c);
    sendChangeMessage();
}

void ArpventchaProcessor::addSequencerToChain()
{
    saveClipToLibrary();
    chain.push_back ({ (int) library.size() - 1, 1 });
    sendChangeMessage();
}

Clip ArpventchaProcessor::chainClip() const
{
    std::vector<Clip> clips;
    std::vector<int> reps;
    for (auto& e : chain)
        if (e.clipIndex >= 0 && e.clipIndex < (int) library.size())
        {
            clips.push_back (library[(size_t) e.clipIndex]);
            reps.push_back (e.repeats);
        }
    if (clips.empty()) return {};
    return Transforms::chain (clips, reps);
}

void ArpventchaProcessor::buildChainIntoSequencer()
{
    auto c = chainClip();
    if (c.notes.empty()) return;
    commitClip (c, true);
}

bool ArpventchaProcessor::playChain()
{
    auto c = chainClip();
    if (c.notes.empty()) return false;
    if (recording.load()) setRecording (false);
    retired.push_back (player.getClip());
    if (retired.size() > 32) retired.erase (retired.begin());
    player.setClip (std::make_shared<const Clip> (c));
    player.seek (0.0);
    chainPlaying = true;
    playing.store (true);
    sendChangeMessage();
    return true;
}

void ArpventchaProcessor::stopChain()
{
    if (! chainPlaying) return;
    playing.store (false);
    panic();
    pushClipToAudio();   // back to the sequencer clip (clears chainPlaying)
    player.seek (0.0);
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
    installHosted (std::move (inst));
    return true;
}

void ArpventchaProcessor::installHosted (std::unique_ptr<juce::AudioPluginInstance> inst)
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const int block = getBlockSize() > 0 ? getBlockSize() : 512;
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
}

void ArpventchaProcessor::loadHostedPluginAsync (const juce::PluginDescription& d, std::function<void (bool, const juce::String&)> done,
                                                 juce::MemoryBlock state)
{
    const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    const int block = getBlockSize() > 0 ? getBlockSize() : 512;
    juce::WeakReference<ArpventchaProcessor> weak (this);
    formatManager.createPluginInstanceAsync (d, sr, block,
        [weak, done, state] (std::unique_ptr<juce::AudioPluginInstance> inst, const juce::String& err)
        {
            auto* self = weak.get();
            if (self == nullptr) return;
            if (inst == nullptr) { if (done) done (false, err.isNotEmpty() ? err : juce::String ("the plugin could not be created")); return; }
            self->installHosted (std::move (inst));
            if (state.getSize() > 0)
            {
                const juce::ScopedLock sl (self->hostedLock);
                if (self->hosted != nullptr) self->hosted->setStateInformation (state.getData(), (int) state.getSize());
            }
            if (done) done (true, {});
        });
}

juce::String ArpventchaProcessor::randomHostedPreset()
{
    auto* h = hosted.get();
    if (h == nullptr) return {};
    const int n = h->getNumPrograms();
    if (n > 1)
    {
        const int k = HostedPresets::pickOther (n, h->getCurrentProgram(), rng);
        {
            const juce::ScopedLock sl (hostedLock);
            h->setCurrentProgram (k);
        }
        sendChangeMessage();
        const auto name = h->getProgramName (k).trim();
        return name.isNotEmpty() ? name : "Program " + juce::String (k + 1);
    }
    const auto d = h->getPluginDescription();
    const auto files = HostedPresets::find (d.manufacturerName, d.name, HostedPresets::standardRoots(), juce::File::isAbsolutePath (d.fileOrIdentifier) ? juce::File (d.fileOrIdentifier) : juce::File());
    if (files.isEmpty()) return {};
    const int k = HostedPresets::pickOther (files.size(), files.indexOf (lastHostedPresetFile), rng);
    juce::MemoryBlock mb;
    if (! files[k].loadFileAsData (mb)) return {};
    bool ok = false;
    {
        const juce::ScopedLock sl (hostedLock);
       #if JUCE_PLUGINHOST_VST3
        ok = juce::VST3PluginFormat::setStateFromVSTPresetFile (h, mb);
       #else
        juce::ignoreUnused (h, mb);
       #endif
    }
    if (! ok) return {};
    lastHostedPresetFile = files[k];
    sendChangeMessage();
    return files[k].getFileNameWithoutExtension();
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
