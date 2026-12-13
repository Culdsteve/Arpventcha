#include "AuInstruments.h"
#include <algorithm>

#if defined (__APPLE__)
 #include <TargetConditionals.h>
#endif

#if defined (__APPLE__) && TARGET_OS_OSX
#include <AudioToolbox/AudioToolbox.h>

namespace arp
{
namespace
{
    std::string fourCC (OSType t)
    {
        std::string s;
        for (int i = 3; i >= 0; --i) s += (char) ((t >> (i * 8)) & 0xff);
        return s;
    }

    std::string fromCF (CFStringRef s)
    {
        if (s == nullptr) return {};
        char buf[512] = {};
        if (! CFStringGetCString (s, buf, sizeof (buf), kCFStringEncodingUTF8)) return {};
        return buf;
    }
}

std::vector<AuInstrument> listAuInstruments()
{
    std::vector<AuInstrument> out;
    AudioComponentDescription want {};
    want.componentType = kAudioUnitType_MusicDevice;   // instruments
    for (AudioComponent c = AudioComponentFindNext (nullptr, &want); c != nullptr; c = AudioComponentFindNext (c, &want))
    {
        AudioComponentDescription d {};
        if (AudioComponentGetDescription (c, &d) != noErr) continue;
        AuInstrument a;
        CFStringRef cfName = nullptr;
        if (AudioComponentCopyName (c, &cfName) == noErr && cfName != nullptr)
        {
            const auto full = fromCF (cfName);   // "Manufacturer: Name"
            CFRelease (cfName);
            const auto colon = full.find (": ");
            if (colon != std::string::npos) { a.manufacturer = full.substr (0, colon); a.name = full.substr (colon + 2); }
            else a.name = full;
        }
        if (a.name.empty()) a.name = fourCC (d.componentSubType);
        a.identifier = "AudioUnit:Synths/" + fourCC (d.componentType) + "," + fourCC (d.componentSubType) + "," + fourCC (d.componentManufacturer);
        a.isV3 = (d.componentFlags & kAudioComponentFlag_IsV3AudioUnit) != 0;
        out.push_back (a);
    }
    std::sort (out.begin(), out.end(), [] (const AuInstrument& x, const AuInstrument& y)
               { return x.manufacturer != y.manufacturer ? x.manufacturer < y.manufacturer : x.name < y.name; });
    return out;
}
} // namespace arp

#else

namespace arp
{
std::vector<AuInstrument> listAuInstruments() { return {}; }
}

#endif
