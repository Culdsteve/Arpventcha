// AUv3 hosting through the AUAudioUnit API only (compiled without ARC: manual retain / release).
// Classes are looked up at run time (NSClassFromString) so the binary has no hard references to
// frameworks a remote host might not provide.
#include "AuV3Format.h"
#include "../GUI/AuInstruments.h"
#include <algorithm>
#include <map>

#import <Foundation/Foundation.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AVFoundation/AVFoundation.h>
#if TARGET_OS_IPHONE
 #import <UIKit/UIKit.h>
#else
 #import <AppKit/AppKit.h>
#endif
#include <juce_gui_extra/juce_gui_extra.h>
#include <dlfcn.h>

// The AUv3 view controller API lives in CoreAudioKit. Declared here (not imported) and checked at run
// time, so the binary keeps no hard references to it.
#if TARGET_OS_IPHONE
 typedef UIViewController ArpAUViewController;
#else
 typedef NSViewController ArpAUViewController;
#endif
@interface AUAudioUnit (ArpventchaViewController)
- (void) requestViewControllerWithCompletionHandler: (void (^)(ArpAUViewController* viewController)) completionHandler;
@end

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

    /** AVAudioUnitComponentManager: the system's AUv3 registry (the list AUM and other iPhone / iPad hosts
        show). Looked up at run time like the other classes. */
    id componentManager()
    {
        formatClass();   // loads AVFAudio if the host has not
        Class c = NSClassFromString (@"AVAudioUnitComponentManager");
        if (c == nil || ! [c respondsToSelector: @selector (sharedAudioUnitComponentManager)]) return nil;
        return [(id) c performSelector: @selector (sharedAudioUnitComponentManager)];
    }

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

    void splitName (const juce::String& full, juce::String& maker, juce::String& name);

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
            splitName (full, maker, name);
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

    void splitName (const juce::String& full, juce::String& maker, juce::String& name)
    {
        if (full.contains (": ")) { maker = full.upToFirstOccurrenceOf (": ", false, false); name = full.fromFirstOccurrenceOf (": ", false, false); }
        else name = full;
    }

    /** Every Audio Unit instrument (type 'aumu') the system knows right now: first from the AUv3 registry
        (AVAudioUnitComponentManager - this is what finds iPhone / iPad instrument apps), then from
        AudioComponentFindNext (adds AUv2 instruments on the Mac). Keyed by identifier, so no duplicates. */
    std::map<std::string, AuInstrument> collectInstruments()
    {
        std::map<std::string, AuInstrument> found;
        @autoreleasepool
        {
            AudioComponentDescription want {};
            want.componentType = kAudioUnitType_MusicDevice;

            if (AVAudioUnitComponentManager* mgr = (AVAudioUnitComponentManager*) componentManager())
            {
                @try
                {
                    NSArray* comps = nil;
                    if ([mgr respondsToSelector: @selector (componentsMatchingDescription:)])
                        comps = [mgr componentsMatchingDescription: want];
                    for (id obj in comps)
                    {
                        AVAudioUnitComponent* c = (AVAudioUnitComponent*) obj;
                        AudioComponentDescription d = [c audioComponentDescription];
                        if (d.componentType != kAudioUnitType_MusicDevice) continue;
                        AuInstrument a;
                        a.identifier = identifierFor (d).toStdString();
                        a.name = str ([c name]).toStdString();
                        a.manufacturer = str ([c manufacturerName]).toStdString();
                        if (a.name.empty()) a.name = fourCC (d.componentSubType).toStdString();
                        a.isV3 = (d.componentFlags & kAudioComponentFlag_IsV3AudioUnit) != 0;
                        if (! a.isV3)
                        {
                            AudioComponentDescription full {};
                            if (AudioComponent comp = [c audioComponent])
                                if (AudioComponentGetDescription (comp, &full) == noErr)
                                    a.isV3 = (full.componentFlags & kAudioComponentFlag_IsV3AudioUnit) != 0;
                        }
                        found[a.identifier] = a;
                    }
                }
                @catch (NSException*) {}
            }

            for (AudioComponent c = AudioComponentFindNext (nullptr, &want); c != nullptr; c = AudioComponentFindNext (c, &want))
            {
                AudioComponentDescription d {};
                if (AudioComponentGetDescription (c, &d) != noErr) continue;
                const auto key = identifierFor (d).toStdString();
                auto& a = found[key];
                a.identifier = key;
                a.isV3 = a.isV3 || (d.componentFlags & kAudioComponentFlag_IsV3AudioUnit) != 0;
                if (a.name.empty())
                {
                    juce::String maker, name;
                    CFStringRef cf = nullptr;
                    if (AudioComponentCopyName (c, &cf) == noErr && cf != nullptr)
                    {
                        splitName (str ((NSString*) cf), maker, name);
                        CFRelease (cf);
                    }
                    a.name = (name.isNotEmpty() ? name : fourCC (d.componentSubType)).toStdString();
                    a.manufacturer = maker.toStdString();
                }
            }
        }
        return found;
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
    /** The instrument's own screen (its AUv3 view controller), as AUM / Cubasis show it.
        Falls back to the generic parameter editor when the instrument has no screen. */
    class AuV3Editor : public juce::AudioProcessorEditor
    {
    public:
        AuV3Editor (juce::AudioPluginInstance& p, AUAudioUnit* unit) : juce::AudioProcessorEditor (p)
        {
            setSize (640, 440);
            setResizable (true, false);
            message.setText ("Opening the instrument's screen...", juce::dontSendNotification);
            message.setJustificationType (juce::Justification::centred);
            addAndMakeVisible (message);
            addChildComponent (view);

            juce::Component::SafePointer<AuV3Editor> safe (this);
            const SEL req = @selector (requestViewControllerWithCompletionHandler:);
            if (! [unit respondsToSelector: req])
            {
               #if TARGET_OS_IPHONE
                dlopen ("/System/Library/Frameworks/CoreAudioKit.framework/CoreAudioKit", RTLD_LAZY);
               #else
                dlopen ("/System/Library/Frameworks/CoreAudioKit.framework/Versions/A/CoreAudioKit", RTLD_LAZY);
               #endif
            }
            if (! [unit respondsToSelector: req]) { attach (nil); return; }
            @try
            {
                [unit requestViewControllerWithCompletionHandler: ^(ArpAUViewController* vc)
                {
                    if (vc != nil) [vc retain];
                    juce::MessageManager::callAsync ([safe, vc]
                    {
                        if (safe == nullptr) { if (vc != nil) [vc release]; return; }
                        safe->attach (vc);
                    });
                }];
            }
            @catch (NSException*) { attach (nil); }
        }

        ~AuV3Editor() override
        {
            view.setView (nullptr);
            generic.reset();
            if (controller != nil) [controller release];
        }

        void resized() override
        {
            message.setBounds (getLocalBounds());
            view.setBounds (getLocalBounds());
            if (generic != nullptr) generic->setBounds (getLocalBounds());
        }

    private:
       #if TARGET_OS_IPHONE
        juce::UIViewComponent view;
       #else
        juce::NSViewComponent view;
       #endif
        juce::Label message;
        std::unique_ptr<juce::GenericAudioProcessorEditor> generic;
        ArpAUViewController* controller = nil;

        void attach (ArpAUViewController* vc)
        {
            controller = vc;   // already retained
            if (vc == nil || vc.view == nil)
            {
                message.setVisible (false);
                generic = std::make_unique<juce::GenericAudioProcessorEditor> (*getAudioProcessor());
                addAndMakeVisible (*generic);
                resized();
                return;
            }
            CGSize size = vc.preferredContentSize;
            if (size.width < 50 || size.height < 50) size = vc.view.frame.size;
            if (size.width < 50 || size.height < 50) size = CGSizeMake (640, 440);
            message.setVisible (false);
            view.setVisible (true);
            view.setView ((void*) vc.view);
            setSize (juce::jlimit (200, 2400, (int) size.width), juce::jlimit (150, 1800, (int) size.height));
            resized();
        }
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
        juce::AudioProcessorEditor* createEditor() override { return new AuV3Editor (*this, unit); }
        bool hasEditor() const override { return true; }   // the instrument's own screen (or generic editor)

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
    for (auto& [key, a] : collectInstruments()) ids.add (juce::String (key));
    return ids;
}

//==============================================================================
bool canScanAuInstruments() { return AuV3Format::isAvailable(); }

void scanAuInstruments (std::function<void (std::vector<AuInstrument>)> done)
{
    if (! AuV3Format::isAvailable()) { if (done) done ({}); return; }
    // First pass now: asking the registry makes the system load its AUv3 app extensions in the background.
    auto first = std::make_shared<std::map<std::string, AuInstrument>> (collectInstruments());
    juce::Timer::callAfterDelay (1500, [first, done]
    {
        auto all = *first;
        for (auto& [key, a] : collectInstruments()) all[key] = a;   // second pass: the extensions that finished loading
        std::vector<AuInstrument> out;
        for (auto& [key, a] : all) out.push_back (a);
        std::sort (out.begin(), out.end(), [] (const AuInstrument& x, const AuInstrument& y)
        {
            const auto mx = juce::String (juce::CharPointer_UTF8 (x.manufacturer.c_str())), my = juce::String (juce::CharPointer_UTF8 (y.manufacturer.c_str()));
            const int c = mx.compareIgnoreCase (my);
            return c != 0 ? c < 0 : juce::String (juce::CharPointer_UTF8 (x.name.c_str())).compareIgnoreCase (juce::String (juce::CharPointer_UTF8 (y.name.c_str()))) < 0;
        });
        if (done) done (std::move (out));
    });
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
