#pragma once
#include <string>
#include <vector>

namespace arp
{
/** Audio Unit instruments installed on this Mac (empty elsewhere), without loading any of them. */
struct AuInstrument
{
    std::string name, manufacturer;
    std::string identifier;   // JUCE AudioUnit identifier, e.g. "AudioUnit:Synths/aumu,Abcd,Manu"
    bool isV3 = false;        // AUv3 app extension (the kind AUM hosts on iPhone / iPad)
};

std::vector<AuInstrument> listAuInstruments();
} // namespace arp
