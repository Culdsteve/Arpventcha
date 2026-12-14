#include "Clip.h"
#include "ExtraModes.h"

namespace arp
{
const ScaleDef& Clip::scale() const
{
    const auto& s = Theory::scales();
    return s[(size_t) juce::jlimit (0, (int) s.size() - 1, scaleIndex)];
}

int Clip::numBars() const
{
    return juce::jmax (1, (int) std::ceil (lengthBeats / beatsPerBar() - 1.0e-6));
}

int Clip::degreeAtBeat (double beat) const
{
    if (progression.empty()) return 0;
    const int bar = (int) std::floor (beat / beatsPerBar());
    return progression[(size_t) (((bar % (int) progression.size()) + (int) progression.size()) % (int) progression.size())];
}

void Clip::sortNotes()
{
    auto less = [] (const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); };
    std::stable_sort (notes.begin(), notes.end(), less);
    std::stable_sort (bass.begin(), bass.end(), less);
    std::stable_sort (counter.begin(), counter.end(), less);
}

void Clip::applyArrangement (int bits)
{
    if (arrangement.empty()) return;
    const double bpb = beatsPerBar();
    auto filter = [&] (std::vector<Note>& v, int bit)
    {
        if ((bits & bit) == 0) return;
        v.erase (std::remove_if (v.begin(), v.end(), [&] (const Note& n)
        {
            return (partsAtBar ((int) std::floor ((n.start + 1.0e-6) / bpb)) & bit) == 0;
        }), v.end());
    };
    filter (notes, partMelody);
    filter (bass, partBass);
    filter (counter, partCounter);
}

void Clip::clampToLength()
{
    for (auto* v : { &notes, &bass, &counter })
    {
        v->erase (std::remove_if (v->begin(), v->end(), [this] (const Note& n)
        {
            return n.start >= lengthBeats - 1.0e-9 || n.start < -1.0e-9 || n.pitch < 0 || n.pitch > 127;
        }), v->end());
        for (auto& n : *v)
        {
            n.length = juce::jlimit (1.0 / 64.0, juce::jmax (1.0 / 64.0, lengthBeats - n.start), n.length);
            n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity);
            n.gate = juce::jlimit (0.05f, 2.0f, n.gate);
        }
    }
    sortNotes();
}

bool Clip::anySelected() const
{
    for (auto& n : notes) if (n.selected) return true;
    return false;
}

bool Clip::sameContent (const Clip& o) const
{
    return name == o.name && notes == o.notes && bass == o.bass && counter == o.counter && arrangement == o.arrangement && section == o.section && key == o.key && scaleIndex == o.scaleIndex
           && sig.num == o.sig.num && sig.den == o.sig.den && bpm == o.bpm
           && progression == o.progression && lengthBeats == o.lengthBeats && grid == o.grid;
}

juce::ValueTree Clip::toValueTree() const
{
    juce::ValueTree v ("CLIP");
    v.setProperty ("name", name, nullptr);
    v.setProperty ("key", key, nullptr);
    v.setProperty ("scale", scaleIndex, nullptr);
    v.setProperty ("sigNum", sig.num, nullptr);
    v.setProperty ("sigDen", sig.den, nullptr);
    v.setProperty ("bpm", bpm, nullptr);
    v.setProperty ("length", lengthBeats, nullptr);
    v.setProperty ("grid", grid, nullptr);
    v.setProperty ("octave", rootOctave, nullptr);
    v.setProperty ("mode", (int) mode, nullptr);
    v.setProperty ("style", style, nullptr);
    if (section != 0) v.setProperty ("section", section, nullptr);
    juce::StringArray prog;
    for (auto d : progression) prog.add (juce::String (d));
    v.setProperty ("prog", prog.joinIntoString (","), nullptr);
    auto addNotes = [&v] (const std::vector<Note>& list, const char* type)
    {
        for (auto& n : list)
        {
            juce::ValueTree nt (type);
            nt.setProperty ("p", n.pitch, nullptr);
            nt.setProperty ("s", n.start, nullptr);
            nt.setProperty ("l", n.length, nullptr);
            nt.setProperty ("v", n.velocity, nullptr);
            if (n.gate != 1.0f) nt.setProperty ("g", n.gate, nullptr);
            v.appendChild (nt, nullptr);
        }
    };
    addNotes (notes, "N");
    addNotes (bass, "B");   // bass track (1.4); older versions ignore it
    addNotes (counter, "C");   // counter melody (1.11)
    if (! arrangement.empty())
    {
        juce::StringArray arr;
        for (auto a : arrangement) arr.add (juce::String (a));
        v.setProperty ("arrangement", arr.joinIntoString (","), nullptr);
    }
    return v;
}

Clip Clip::fromValueTree (const juce::ValueTree& v)
{
    Clip c;
    if (! v.isValid()) return c;
    c.name = v.getProperty ("name", c.name).toString();
    c.key = v.getProperty ("key", c.key);
    c.scaleIndex = v.getProperty ("scale", c.scaleIndex);
    c.sig.num = v.getProperty ("sigNum", 4);
    c.sig.den = v.getProperty ("sigDen", 4);
    c.bpm = v.getProperty ("bpm", c.bpm);
    c.lengthBeats = v.getProperty ("length", c.lengthBeats);
    c.grid = v.getProperty ("grid", c.grid);
    c.rootOctave = v.getProperty ("octave", c.rootOctave);
    c.mode = genModeFromInt ((int) v.getProperty ("mode", 0));
    c.style = v.getProperty ("style", 0);
    c.section = v.getProperty ("section", 0);
    auto prog = juce::StringArray::fromTokens (v.getProperty ("prog", "0").toString(), ",", "");
    c.progression.clear();
    for (auto& p : prog) if (p.isNotEmpty()) c.progression.push_back (p.getIntValue());
    if (c.progression.empty()) c.progression.push_back (0);
    for (auto nt : v)
    {
        const bool isBass = nt.hasType ("B"), isCounter = nt.hasType ("C");
        if (! nt.hasType ("N") && ! isBass && ! isCounter) continue;
        Note n;
        n.pitch = nt.getProperty ("p", 60);
        n.start = nt.getProperty ("s", 0.0);
        n.length = nt.getProperty ("l", 0.25);
        n.velocity = (float) (double) nt.getProperty ("v", 0.8);
        n.gate = (float) (double) nt.getProperty ("g", 1.0);
        (isBass ? c.bass : isCounter ? c.counter : c.notes).push_back (n);
    }
    for (auto& a : juce::StringArray::fromTokens (v.getProperty ("arrangement", "").toString(), ",", ""))
        if (a.isNotEmpty()) c.arrangement.push_back (juce::jlimit (0, (int) partAll, a.getIntValue()));
    c.sortNotes();
    return c;
}

juce::MidiFile Clip::toMidiFile (int channel) const
{
    constexpr int ppq = 960;
    juce::MidiMessageSequence seq;
    auto tempo = juce::MidiMessage::tempoMetaEvent ((int) std::round (60000000.0 / juce::jmax (1.0, bpm)));
    tempo.setTimeStamp (0);
    seq.addEvent (tempo);
    auto ts = juce::MidiMessage::timeSignatureMetaEvent (sig.num, sig.den);
    ts.setTimeStamp (0);
    seq.addEvent (ts);
    auto tn = juce::MidiMessage::textMetaEvent (3, name);
    tn.setTimeStamp (0);
    seq.addEvent (tn);

    for (auto& n : notes)
    {
        auto on = juce::MidiMessage::noteOn (channel, n.pitch, juce::jlimit (0.01f, 1.0f, n.velocity));
        on.setTimeStamp (std::round (n.start * ppq));
        auto off = juce::MidiMessage::noteOff (channel, n.pitch);
        off.setTimeStamp (std::round ((n.start + juce::jmax (1.0 / 64.0, n.playedLength())) * ppq));
        seq.addEvent (on);
        seq.addEvent (off);
    }
    seq.sort();
    seq.updateMatchedPairs();
    double last = lengthBeats;
    for (auto& n : notes) last = juce::jmax (last, n.start + juce::jmax (1.0 / 64.0, n.playedLength()));
    auto end = juce::MidiMessage::endOfTrack();
    end.setTimeStamp (std::round (last * ppq));
    seq.addEvent (end);

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ppq);
    mf.addTrack (seq);
    return mf;
}

Clip Clip::fromMidiFile (const juce::MidiFile& mfIn, const juce::String& nm)
{
    Clip c;
    c.name = nm;
    auto mf = mfIn;
    const double ppq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960.0;
    double maxEnd = 0;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        auto seq = *mf.getTrack (t);
        seq.updateMatchedPairs();
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* e = seq.getEventPointer (i);
            const auto& m = e->message;
            if (m.isTempoMetaEvent()) c.bpm = 60.0 / juce::jmax (1.0e-6, m.getTempoSecondsPerQuarterNote());
            if (m.isTimeSignatureMetaEvent()) { int nn, dd; m.getTimeSignatureInfo (nn, dd); c.sig = { nn, dd }; }
            if (m.isNoteOn())
            {
                Note n;
                n.pitch = m.getNoteNumber();
                n.velocity = m.getFloatVelocity();
                n.start = m.getTimeStamp() / ppq;
                const double off = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / ppq : n.start + 0.25;
                n.length = juce::jmax (1.0 / 64.0, off - n.start);
                maxEnd = juce::jmax (maxEnd, n.end());
                c.notes.push_back (n);
            }
        }
    }
    const double bpb = c.beatsPerBar();
    c.lengthBeats = juce::jmax (bpb, std::ceil (maxEnd / bpb - 1.0e-6) * bpb);
    c.sortNotes();
    return c;
}

namespace ClipIO
{
juce::File userDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Arpventcha");
    d.createDirectory();
    return d;
}

juce::File userSubDir (const juce::String& sub)
{
    auto d = userDir().getChildFile (sub);
    d.createDirectory();
    return d;
}

juce::String safeFileName (const juce::String& name)
{
    // createLegalFileName drops '#', which every file system allows: keep the sharps of "F# Dorian".
    auto s = juce::File::createLegalFileName (name.trim().replace ("#", "\x01")).replace ("\x01", "#");
    return s.isEmpty() ? juce::String ("Arpventcha") : s;
}

bool writeMidi (const Clip& c, const juce::File& f)
{
    auto mf = c.toMidiFile();
    f.deleteFile();
    juce::FileOutputStream out (f);
    if (! out.openedOk()) return false;
    return mf.writeTo (out, 1);
}

bool writeMidiTracks (const std::vector<Clip>& clips, const juce::File& f)
{
    if (clips.empty()) return false;
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (960);
    for (size_t i = 0; i < clips.size(); ++i)
    {
        auto one = clips[i].toMidiFile ((int) i + 1);
        auto track = *one.getTrack (0);
        if (i > 0)
        {
            // only the first track carries tempo / time signature
            for (int e = track.getNumEvents(); --e >= 0;)
            {
                const auto& m = track.getEventPointer (e)->message;
                if (m.isTempoMetaEvent() || m.isTimeSignatureMetaEvent()) track.deleteEvent (e, false);
            }
        }
        mf.addTrack (track);
    }
    f.deleteFile();
    juce::FileOutputStream out (f);
    if (! out.openedOk()) return false;
    return mf.writeTo (out, 1);
}

juce::String exportBaseName (const Clip& c)
{
    // "Key Scale BPM Section - Name": the song type (section) sits after the BPM, before the name.
    static const char* sections[] = { "", "Intro", "Verse", "Pre-Chorus", "Chorus", "Bridge", "Breakdown",
                                      "Build-Up", "Interlude", "Outro", "Ending" };
    const juce::String sec = c.section > 0 && c.section < (int) std::size (sections) ? juce::String (" ") + sections[c.section] : juce::String();
    // a Theme carries its mood after the song type: "... 72bpm Verse Relaxing - Name"
    const auto moods = ExtraModes::moodNames();
    const juce::String mood = c.mode == GenMode::Theme && c.style >= 0 && c.style < moods.size() ? " " + moods[c.style] : juce::String();
    return Theory::keyNames()[juce::jlimit (0, 11, c.key)] + " " + juce::String (c.scale().name) + " "
           + juce::String ((int) std::round (c.bpm)) + "bpm" + sec + mood + " - " + c.name;
}

Clip bassClip (const Clip& c)
{
    Clip b = c;
    b.notes = c.bass;
    b.bass.clear();
    b.counter.clear();
    b.name = c.name + " Bass";
    return b;
}

Clip counterClip (const Clip& c)
{
    Clip b = c;
    b.notes = c.counter;
    b.bass.clear();
    b.counter.clear();
    b.name = c.name + " Counter";
    return b;
}

Clip melodyClip (const Clip& c)
{
    Clip m = c;
    m.bass.clear();
    m.counter.clear();
    return m;
}

static juce::File siblingWith (const juce::File& f, const juce::String& suffix)
{
    return f.getSiblingFile (f.getFileNameWithoutExtension() + suffix + f.getFileExtension());
}

juce::File bassFileFor (const juce::File& melodyFile)     { return siblingWith (melodyFile, " Bass"); }
juce::File counterFileFor (const juce::File& melodyFile)  { return siblingWith (melodyFile, " Counter"); }
juce::File allPartsFileFor (const juce::File& melodyFile) { return siblingWith (melodyFile, " All Parts"); }

void deletePartFiles (const juce::File& melodyFile)
{
    bassFileFor (melodyFile).deleteFile();
    counterFileFor (melodyFile).deleteFile();
    allPartsFileFor (melodyFile).deleteFile();
}

juce::Array<juce::File> writeMidiWithParts (const Clip& c, const juce::File& f)
{
    juce::Array<juce::File> files;
    if (! writeMidi (melodyClip (c), f)) return files;
    files.add (f);
    if (! c.bass.empty())
    {
        auto bf = bassFileFor (f);
        if (writeMidi (bassClip (c), bf)) files.add (bf);
    }
    if (! c.counter.empty())
    {
        auto cf = counterFileFor (f);
        if (writeMidi (counterClip (c), cf)) files.add (cf);
    }
    if (! c.bass.empty() || ! c.counter.empty())
    {
        // one file with every part: melody on channel 1, bass on 2, counter on 3
        auto m = melodyClip (c);
        auto b = bassClip (c), k = counterClip (c);
        juce::MidiFile mf;
        mf.setTicksPerQuarterNote (960);
        int ch = 1;
        for (auto* part : { &m, &b, &k })
        {
            const int channel = ch++;
            if (part->notes.empty() && channel > 1) continue;
            auto one = part->toMidiFile (channel);
            auto track = *one.getTrack (0);
            if (channel > 1)
                for (int e = track.getNumEvents(); --e >= 0;)
                {
                    const auto& msg = track.getEventPointer (e)->message;
                    if (msg.isTempoMetaEvent() || msg.isTimeSignatureMetaEvent()) track.deleteEvent (e, false);
                }
            mf.addTrack (track);
        }
        auto af = allPartsFileFor (f);
        af.deleteFile();
        juce::FileOutputStream out (af);
        if (out.openedOk() && mf.writeTo (out, 1)) files.add (af);
    }
    return files;
}

juce::File writeTempMidiForDrag (const Clip& c)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ArpventchaDrag");
    dir.createDirectory();
    auto f = dir.getChildFile (safeFileName (c.name) + ".mid");
    writeMidi (melodyClip (c), f);
    return f;
}
} // namespace ClipIO
} // namespace arp
