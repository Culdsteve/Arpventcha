// AUv3 hosting through the AUAudioUnit API only (compiled without ARC: manual retain / release).
// Classes are looked up at run time (NSClassFromString) so the binary has no hard references to
// frameworks a remote host might not provide.
#include "AuV3Format.h"

#import <Foundation/Foundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AVFoundation/AVFoundation.h>
#include <dlfcn.h>

namespace arp
{
namespace
{
    Class auClass() { return NSClassFromString (@"AUAudioUnit"); }

    Class formatClass()
    {
        Class c = NSClassFromString (@"AVAudioFormat");
        if (c == nil)
        {
            dlopen ("/System/Library/Frameworks/AVFAudio.framework/AVFAudio", RTLD_LAZY);
            dlopen ("/System/Library/Frameworks/AVFoundation.framework/AVFoundation", RTLD_LAZY);
            c = NSClassFromString (@"AVAudioFormat");
        }
        return c;
    }

    juce::String str (NSString* s) { return s != nil ? juce::String::fromUTF8 ([s UTF8String]) : juce::String(); }

    juce::String fourCC (OSType t)
    {
        juce::String s;
        for (int i = 3; i >= 0; --i) s += (juce::juce_wchar) (char) ((t >> (i * 8)) & 0xff);
        return s;
    }

    OSType toOSType (const juce::String& s)
    {
        if (s.length() != 4) return 0;
        OSType t = 0;
        for (int i = 0; i < 4; ++i) t = (t << 8) | (OSType) (unsigned char) s[i];
        return t;
    }

    juce::String identifierFor (const AudioComponentDescription& d)
    {
        return juce::String (AuV3Format::formatName) + ":" + fourCC (d.componentType) + "," + fourCC (d.componentSubType) + "," + fourCC (d.componentManufacturer);
    }

    bool parse (const juce::String& identifier, AudioComponentDescription& d)
    {
        const auto body = identifier.fromFirstOccurrenceOf (":", false, false);
        juce::StringArray parts;
        parts.addTokens (body, ",", {});
        if (parts.size() != 3) return false;
        d = {};
        d.componentType = toOSType (parts[0]);
        d.componentSubType = toOSType (parts[1]);
        d.componentManufacturer = toOSType (parts[2]);
        return d.componentType != 0 && d.componentSubType != 0;
    }

    bool describe (const AudioComponentDescription& want, juce::PluginDescription& out)
    {
        AudioComponentDescription d = want;
        AudioComponent comp = AudioComponentFindNext (nullptr, &d);
        if (comp == nullptr) return false;
        AudioComponentGetDescription (comp, &d);
        juce::String name, maker;
        CFStringRef cf = nullptr;
        if (AudioComponentCopyName (comp, &cf) == noErr && cf != nullptr)
        {
            const auto full = str ((NSString*) cf);
            CFRelease (cf);
            if (full.contains (": ")) { maker = full.upToFirstOccurrenceOf (": ", false, false); name = full.fromFirstOccurrenceOf (": ", false, false); }
            else name = full;
        }
        out = {};
        out.pluginFormatName = AuV3Format::formatName;
        out.fileOrIdentifier = identifierFor (d);
        out.name = out.descriptiveName = name.isNotEmpty() ? name : fourCC (d.componentSubType);
        out.manufacturerName = maker;
        out.isInstrument = d.componentType == kAudioUnitType_MusicDevice;
        out.category = (d.componentFlags & kAudioComponentFlag_IsV3AudioUnit) != 0 ? "AUv3" : "AU";
        out.numInputChannels = 0;
        out.numOutputChannels = 2;
        out.uniqueId = out.deprecatedUid = (int) (d.componentSubType ^ d.componentManufacturer);
        out.lastFileModTime = juce::Time();
        return true;
    }

    //==============================================================================
    class AuParam : public juce::AudioPluginInstance::HostedParameter
    {
    public:
        explicit AuParam (AUParameter* p) : param ([p retain]), lo (p.minValue), hi (p.maxValue) {}
        ~AuParam() override { [param release]; }

        float getValue() const override
        {
            return hi > lo ? juce::jlimit (0.0f, 1.0f, (float) ((param.value - lo) / (hi - lo))) : 0.0f;
        }
        void setValue (float v) override { param.value = (AUValue) (lo + v * (hi - lo)); }
        float getDefaultValue() const override { return 0.0f; }
        juce::String getName (int maxLen) const override { return str (param.displayName).substring (0, maxLen); }
        juce::String getLabel() const override { return str (param.unitName); }
        juce::String getText (float v, int maxLen) const override
        {
            AUValue value = (AUValue) (lo + v * (hi - lo));
            NSString* s = nil;
            @try { s = [param stringFromValue: &value]; } @catch (NSException*) {}
            return (s != nil ? str (s) : juce::String (value, 2)).substring (0, maxLen);
        }
        float getValueForText (const juce::String& t) const override
        {
            return hi > lo ? juce::jlimit (0.0f, 1.0f, (float) ((t.getFloatValue() - lo) / (hi - lo))) : 0.0f;
        }
        juce::String getParameterID() const override { return juce::String ((juce::int64) param.address); }

    private:
        AUParameter* param;
        const double lo, hi;
    };

    //==============================================================================
    class AuV3Instance : public juce::AudioPluginInstance
    {
    public:
        AuV3Instance (AUAudioUnit* u, const juce::PluginDescription& d)
            : juce::AudioPluginInstance (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
              unit ([u retain]), desc (d)
        {
            @autoreleasepool
            {
                NSArray* params = unit.parameterTree != nil ? unit.parameterTree.allParameters : nil;
                int count = 0;
                for (AUParameter* p in params)
                {
                    if (++count > 1024) break;
                    addHostedParameter (std::make_unique<AuParam> (p));
                }
            }
        }

        ~AuV3Instance() override
        {
            releaseResources();
            [unit release];
        }

        const juce::String getName() const override { return desc.name; }
        void fillInPluginDescription (juce::PluginDescription& d) const override { d = desc; }

        void prepareToPlay (double sr, int block) override
        {
            releaseResources();
            @autoreleasepool
            {
                NSError* err = nil;
                if (Class fc = formatClass())
                {
                    id fmt = [[fc alloc] initStandardFormatWithSampleRate: sr channels: 2];
                    if (fmt != nil && unit.outputBusses.count > 0)
                        [unit.outputBusses[0] setFormat: fmt error: &err];
                    [fmt release];
                }
                maxFrames = (AUAudioFrameCount) juce::jmax (block, 4096);
                unit.maximumFramesToRender = maxFrames;
                @try
                {
                    if ([unit allocateRenderResourcesAndReturnError: &err])
                    {
                        renderBlock = [unit.renderBlock copy];
                        midiBlock = [unit.scheduleMIDIEventBlock copy];
                    }
                } @catch (NSException*) {}
            }
            sampleTime = 0;
        }

        void releaseResources() override
        {
            if (renderBlock == nil) return;
            [renderBlock release];
            renderBlock = nil;
            if (midiBlock != nil) { [midiBlock release]; midiBlock = nil; }
            @try { [unit deallocateRenderResources]; } @catch (NSException*) {}
        }

        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
        {
            const int n = buffer.getNumSamples();
            if (renderBlock == nil || buffer.getNumChannels() < 1) { buffer.clear(); return; }

            struct TwoBufferList { UInt32 mNumberBuffers; AudioBuffer mBuffers[2]; } abl;
            for (int start = 0; start < n;)
            {
                const int frames = juce::jmin (n - start, (int) maxFrames);
                if (midiBlock != nil)
                    for (const auto m : midi)
                        if (m.samplePosition >= start && m.samplePosition < start + frames)
                            midiBlock (AUEventSampleTimeImmediate + (AUEventSampleTime) (m.samplePosition - start), 0,
                                       (NSInteger) m.numBytes, m.data);

                abl.mNumberBuffers = 2;
                for (int ch = 0; ch < 2; ++ch)
                {
                    abl.mBuffers[ch].mNumberChannels = 1;
                    abl.mBuffers[ch].mDataByteSize = (UInt32) (frames * (int) sizeof (float));
                    abl.mBuffers[ch].mData = buffer.getWritePointer (juce::jmin (ch, buffer.getNumChannels() - 1), start);
                }
                AudioTimeStamp ts {};
                ts.mSampleTime = sampleTime;
                ts.mFlags = kAudioTimeStampSampleTimeValid;
                AudioUnitRenderActionFlags flags = 0;
                const auto status = renderBlock (&flags, &ts, (AUAudioFrameCount) frames, 0, (AudioBufferList*) &abl, nil);
                for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch)
                {
                    auto* dest = buffer.getWritePointer (ch, start);
                    if (status != noErr) juce::FloatVectorOperations::clear (dest, frames);
                    else if (abl.mBuffers[ch].mData != dest && abl.mBuffers[ch].mData != nullptr)   // the AU used its own buffer
                        juce::FloatVectorOperations::copy (dest, (const float*) abl.mBuffers[ch].mData, frames);
                }
                sampleTime += frames;
                start += frames;
            }
        }

        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return true; }
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }   // the generic parameter editor is used

        int getNumPrograms() override { return juce::jmax (1, (int) presets().count); }
        int getCurrentProgram() override
        {
            AUAudioUnitPreset* cur = unit.currentPreset;
            if (cur == nil) return 0;
            NSArray* all = presets();
            for (NSUInteger i = 0; i < all.count; ++i)
                if (((AUAudioUnitPreset*) all[i]).number == cur.number) return (int) i;
            return 0;
        }
        void setCurrentProgram (int i) override
        {
            NSArray* all = presets();
            if (i >= 0 && (NSUInteger) i < all.count)
            {
                @try { unit.currentPreset = all[(NSUInteger) i]; } @catch (NSException*) {}
            }
        }
        const juce::String getProgramName (int i) override
        {
            NSArray* all = presets();
            return i >= 0 && (NSUInteger) i < all.count ? str (((AUAudioUnitPreset*) all[(NSUInteger) i]).name) : juce::String();
        }
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock& mb) override
        {
            @autoreleasepool
            {
                @try
                {
                    NSDictionary* st = unit.fullState;
                    if (st == nil) return;
                    NSData* data = [NSPropertyListSerialization dataWithPropertyList: st format: NSPropertyListBinaryFormat_v1_0
                                                                             options: 0 error: nil];
                    if (data != nil) mb.append (data.bytes, (size_t) data.length);
                } @catch (NSException*) {}
            }
        }

        void setStateInformation (const void* bytes, int size) override
        {
            @autoreleasepool
            {
                @try
                {
                    NSData* data = [NSData dataWithBytes: bytes length: (NSUInteger) size];
                    id pl = [NSPropertyListSerialization propertyListWithData: data options: NSPropertyListMutableContainersAndLeaves
                                                                       format: nil error: nil];
                    if ([pl isKindOfClass: [NSDictionary class]]) unit.fullState = (NSDictionary*) pl;
                } @catch (NSException*) {}
            }
        }

    private:
        AUAudioUnit* unit;
        juce::PluginDescription desc;
        AURenderBlock renderBlock = nil;
        AUScheduleMIDIEventBlock midiBlock = nil;
        AUAudioFrameCount maxFrames = 4096;
        double sampleTime = 0;

        NSArray* presets() const
        {
            NSArray* a = nil;
            @try { a = unit.factoryPresets; } @catch (NSException*) {}
            return a != nil ? a : @[];
        }
    };
} // namespace

//==============================================================================
bool AuV3Format::isAvailable() { return auClass() != nil; }

void AuV3Format::findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>& results, const juce::String& identifier)
{
    AudioComponentDescription d;
    juce::PluginDescription pd;
    if (parse (identifier, d) && describe (d, pd)) results.add (new juce::PluginDescription (pd));
}

juce::String AuV3Format::getNameOfPluginFromIdentifier (const juce::String& identifier)
{
    AudioComponentDescription d;
    juce::PluginDescription pd;
    return parse (identifier, d) && describe (d, pd) ? pd.name : identifier;
}

bool AuV3Format::doesPluginStillExist (const juce::PluginDescription& pd)
{
    AudioComponentDescription d;
    return parse (pd.fileOrIdentifier, d) && AudioComponentFindNext (nullptr, &d) != nullptr;
}

juce::StringArray AuV3Format::searchPathsForPlugins (const juce::FileSearchPath&, bool, bool)
{
    juce::StringArray ids;
    AudioComponentDescription want {};
    want.componentType = kAudioUnitType_MusicDevice;
    for (AudioComponent c = AudioComponentFindNext (nullptr, &want); c != nullptr; c = AudioComponentFindNext (c, &want))
    {
        AudioComponentDescription d {};
        if (AudioComponentGetDescription (c, &d) == noErr) ids.addIfNotAlreadyThere (identifierFor (d));
    }
    return ids;
}

void AuV3Format::createPluginInstance (const juce::PluginDescription& pd, double, int, PluginCreationCallback callback)
{
    AudioComponentDescription d;
    if (! parse (pd.fileOrIdentifier, d)) { callback (nullptr, "Not an Audio Unit identifier"); return; }
    Class cls = auClass();
    if (cls == nil) { callback (nullptr, "AUv3 is not available here"); return; }
    juce::PluginDescription full;
    if (! describe (d, full)) { callback (nullptr, "This Audio Unit is not installed"); return; }

    auto cb = std::make_shared<PluginCreationCallback> (std::move (callback));
    @try
    {
        [cls instantiateWithComponentDescription: d
                                         options: 0
                               completionHandler: ^(AUAudioUnit* au, NSError* err)
        {
            if (au != nil) [au retain];
            const auto errText = err != nil ? str (err.localizedDescription) : juce::String();
            juce::MessageManager::callAsync ([cb, au, full, errText]
            {
                if (au == nil) { (*cb) (nullptr, errText.isNotEmpty() ? errText : juce::String ("The Audio Unit could not be opened")); return; }
                std::unique_ptr<juce::AudioPluginInstance> inst (new AuV3Instance (au, full));
                [au release];
                (*cb) (std::move (inst), {});
            });
        }];
    }
    @catch (NSException* e)
    {
        (*cb) (nullptr, "Could not open the Audio Unit: " + str (e.reason));
    }
}
} // namespace arp
