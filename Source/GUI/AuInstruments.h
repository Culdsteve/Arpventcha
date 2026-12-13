#pragma once
#include <functional>
#include <string>
#include <vector>

namespace arp
{
/** An Audio Unit instrument found by the AUv3 scan (nothing is loaded while scanning). */
struct AuInstrument
{
    std::string name, manufacturer;
    std::string identifier;   // AuV3Format identifier, e.g. "AUv3:aumu,Abcd,Manu"
    bool isV3 = false;        // AUv3 app extension (iPhone / iPad instrument apps are all AUv3)
};

/** True where AUv3 instruments can be scanned and loaded (Apple platforms: Mac, and the Mac plugin
    running on iPhone / iPad inside a host app). */
bool canScanAuInstruments();

/** Scan for AUv3 instruments on this device - an iPhone, iPad or Mac - and hand the list (sorted by maker,
    then name) to done on the message thread.
    Two passes, about 1.5 s apart: the system loads its AUv3 app-extension registry in the background, so a
    single immediate lookup misses the instrument apps installed on iPhone / iPad. */
void scanAuInstruments (std::function<void (std::vector<AuInstrument>)> done);
} // namespace arp
