#include "AuInstruments.h"

// On Apple platforms the scan lives in Source/Engine/AuV3Format.mm (next to the AUv3 host).
#if ! defined (__APPLE__)
namespace arp
{
bool canScanAuInstruments() { return false; }
void scanAuInstruments (std::function<void (std::vector<AuInstrument>)> done) { if (done) done ({}); }
}
#endif
