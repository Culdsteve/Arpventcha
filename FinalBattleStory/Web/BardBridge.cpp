// Compiled with -Darp=bbarp (see build.sh): Bardbarian's engine in its own namespace.
#include "BardBridge.h"
#include "../Engine/Bard/SynthPresets.h"
#include "../Engine/Bard/DrumKit.h"

namespace fbs::bard
{
namespace
{
    constexpr int block = 512;

    template <typename Render>
    juce::AudioBuffer<float> run (const std::vector<Event>& events, int total, int channel, Render&& render)
    {
        juce::AudioBuffer<float> out (2, juce::jmax (1, total)), tmp (2, block);
        out.clear();
        juce::MidiBuffer midi;
        size_t e = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            midi.clear();
            for (; e < events.size() && events[e].sample < pos + n; ++e)
            {
                const auto& ev = events[e];
                const int at = juce::jlimit (0, n - 1, ev.sample - pos);
                if (ev.on) midi.addEvent (juce::MidiMessage::noteOn (channel, ev.pitch, juce::jlimit (0.01f, 1.0f, ev.velocity)), at);
                else       midi.addEvent (juce::MidiMessage::noteOff (channel, ev.pitch), at);
            }
            tmp.setSize (2, n, false, false, true);
            tmp.clear();
            render (tmp, midi, n);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, tmp, ch, 0, n);
        }
        return out;
    }
}

const std::vector<PresetInfo>& presets()
{
    static const std::vector<PresetInfo> list = []
    {
        std::vector<PresetInfo> v;
        for (auto& p : bbarp::SynthPresets::factory())
        {
            PresetInfo i { p.name, p.category, {} };
            for (auto& kv : p.values) i.values[kv.first] = kv.second;
            v.push_back (i);
        }
        return v;
    }();
    return list;
}

juce::AudioBuffer<float> renderSynth (const std::vector<Event>& events, const std::map<juce::String, float>& values,
                                      double sr, int total)
{
    auto sp = bbarp::defaultsOf (bbarp::SynthParams::descriptors());
    bbarp::ParamValues pv;
    for (auto& kv : values) pv[kv.first] = kv.second;
    bbarp::applyValues (sp, bbarp::SynthParams::descriptors(), pv);
    bbarp::HybridSynth synth;
    synth.prepare (sr, block);
    synth.setParams (sp);
    return run (events, total, 1, [&] (juce::AudioBuffer<float>& b, const juce::MidiBuffer& m, int n)
    {
        synth.setParams (sp);
        synth.renderNextBlock (b, m, 0, n);
    });
}

juce::AudioBuffer<float> renderDrums (const std::vector<Event>& events, double sr, int total)
{
    bbarp::DrumKit kit;
    kit.prepare (sr, block);
    return run (events, total, bbarp::DrumKit::channel, [&] (juce::AudioBuffer<float>& b, const juce::MidiBuffer& m, int n)
    {
        kit.render (b, m, 0, n);
    });
}
}
