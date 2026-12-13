# Arpventcha 1.10 — Mobile update: Scan for AUv3, VST3 scan for iPhone / iPad

Arpventcha Mobile is used from iPhone and iPad through host / remote apps (StudioPort, AUM ...). This
update fixes the instrument loading there and adds scanning.

## 1. AUv3 instruments were not found — fixed

- **Problem:** "Load AUv3..." found no (or almost no) AUv3 instruments on iPhone / iPad.
  - The list came from a single, immediate `AudioComponentFindNext` lookup. The system loads its AUv3
    app-extension registry in the background, so that first lookup misses the instrument apps installed on
    iPhone / iPad.
  - It never asked the AUv3 registry itself (`AVAudioUnitComponentManager`), which is the list AUM and
    GarageBand show.
- **Now:** the scan asks both:
  - `AVAudioUnitComponentManager` (the AUv3 registry: iPhone / iPad instrument apps, AUv3 on the Mac);
  - `AudioComponentFindNext` (adds AUv2 instruments on the Mac);
  - in two passes about 1.5 s apart, so the extensions that finished registering are included;
  - duplicates are merged, the list is sorted by maker, then name.
  - Classes are still looked up at run time, so the plugin keeps loading in StudioPort on iPhone / iPad
    (no macOS-only symbols; CI keeps checking with `nm -u`).

## 1b. Still not found on iPhone → a native iPhone / iPad app, like AUM and Cubasis

- **Problem (after the first fix):** still no AUv3 synths on the iPhone, while AUM and Cubasis find them.
- **Cause:** AUM and Cubasis are **native iOS apps**; they ask iOS for its AUv3 instruments on the device.
  Every Arpventcha download so far was a Mac / Windows / Android build. When the Mac plugin is shown on a
  phone, the scan runs on the Mac, which cannot see apps installed on the iPhone.
- **Now: Arpventcha for iPhone / iPad** (`Arpventcha-iOS.ipa`), the native app in the mobile layout:
  - **Scan for AUv3...** runs on the device with the same calls AUM / Cubasis use
    (`AVAudioUnitComponentManager` + `AudioComponentFindNext`, instruments of type `aumu`).
  - The chosen synth is created out-of-process (as iOS requires), plays the generated MIDI, and goes
    through the FX chain and Mixer.
  - **Open Plugin Editor** shows the **synth's own screen** (its AUv3 view controller, as in AUM); the
    generic parameter editor only when a synth has no screen. (The Mac builds get this too.)
  - Background audio is enabled; the app's Documents folder shows in Files › On My iPhone / iPad.
  - VST3 plugins cannot run on iOS: the VST3 buttons are disabled there and the page says so.
- **Install:** built unsigned in CI (no Apple Developer account). Install the `.ipa` with a sideloading
  tool (Sideloadly or AltStore) that signs it with your Apple ID. With a free Apple ID the app must be
  re-signed every 7 days; a paid developer account or TestFlight removes that limit.
- Build: `cmake -S . -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS`, target `Arpventcha_Standalone`
  (iOS 13+, arm64).

## 2. "Scan for AUv3" replaces "Load AUv3..." and "Load AUv3 using AUM..."

- **Problem:** the "Load AUv3 using AUM..." button did not work: it only filtered the same broken list.
- The two buttons are replaced by **one button: Scan for AUv3...**
  - It scans the iPhone, iPad or Mac it runs on for AUv3 instruments (type `aumu`).
  - The status line shows "Scanning this iPhone / iPad for AUv3 instruments...", then how many were found.
  - A menu opens with the instruments grouped by maker; pick one to load it.
  - The instruments found are also **added to the instrument list** (marked "(AUv3)"), so they can be
    loaded later with **Load Selected**, without scanning again. Each scan replaces the AUv3 entries, so
    removed apps disappear from the list.
  - A loaded AUv3 plays the generated MIDI through the FX chain and Mixer, like a VST3. It is created
    asynchronously, as AUv3 requires — also when chosen from the list.
  - Nothing found: the status says to install an AUv3 instrument app, open it once, and scan again.
  - Where AUv3 cannot run (Windows, Linux, Android) the button is disabled with a tooltip.

## 3. VST3 scan: also search the iPhone / iPad file structure

- The VST3 scan may already work on the desktop: **in the desktop layout it is unchanged** (the
  "Scan / Manage VST3..." window with the standard VST3 folders).
- **In the mobile layout, and whenever the plugin runs on iPhone / iPad**, the button is
  **Scan for VST3...** and scans inside the page (remote-screen apps only show the plugin window, not a
  separate scan window). It searches:
  - the standard VST3 folders, as before;
  - **on iPhone / iPad** (an iOS app, or the Mac plugin hosted on iPhone / iPad — detected by the
    `/var/mobile` home folder):
    - this app's Documents (Files › On My iPhone / iPad) and its whole container;
    - the shared Files storage (`/private/var/mobile/Containers/Shared/AppGroup`);
    - iCloud Drive (`/private/var/mobile/Library/Mobile Documents`);
    - other apps' Documents, Documents, Downloads, Media and Audio Plug-Ins under `/private/var/mobile`,
      where the system allows reading them;
  - **on a Mac**, where iPhone / iPad files show up: iCloud Drive (`~/Library/Mobile Documents`) and the
    containers of iPhone / iPad apps on Apple silicon (`~/Library/Containers`);
  - every folder you added (below).
- How it searches:
  - on a background thread; the page stays usable and the status line shows the folder being searched;
  - into sub-folders, with a depth limit per place, never into `.vst3`, `.app`, `.appex`, `.framework`,
    `.component` ... bundles, never through symbolic links, each folder once;
  - stops after 45 seconds, so a huge drive cannot hang it.
- Each `.vst3` found is checked (one per message-loop turn) and its instruments are added to the
  instrument list; files already in the list are skipped. The status reports files found, places
  searched and new plugins.
- **Load .vst3 File...** now also accepts a **folder**: it is scanned right away (and everything in it),
  and remembered (`Documents/Arpventcha/VST3ScanFolders.txt`) so every later in-page scan searches it too.

## Build / release

- Version 1.10.0, release tags `v1.10.N`.
- New file `Source/GUI/PluginScan.h/.cpp` (VST3 places + background finder). The AUv3 scan lives in
  `Source/Engine/AuV3Format.mm`; `Source/GUI/AuInstruments.cpp` is the stub for non-Apple platforms.
- Downloads: `Arpventcha-iOS.ipa` (iPhone / iPad app), `Arpventcha-Mobile-macOS.zip` (Arpventcha Mobile VST3 + AU + app) and the usual Windows,
  macOS and Android downloads.
