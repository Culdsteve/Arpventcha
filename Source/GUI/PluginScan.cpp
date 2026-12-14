#include "PluginScan.h"
#include "../Engine/Clip.h"

namespace arp
{
namespace PluginScan
{
namespace
{
    juce::File extraFile() { return ClipIO::userDir().getChildFile ("VST3ScanFolders.txt"); }

    /** Bundles and libraries that never contain a VST3 instrument worth finding: do not walk into them. */
    bool isOpaqueBundle (const juce::File& f)
    {
        static const juce::StringArray exts { "app", "appex", "framework", "component", "bundle", "vst", "clap", "aaxplugin",
                                              "photoslibrary", "musiclibrary", "logicx", "band", "xcodeproj", "git", "lproj",
                                              "Trash", "Spotlight-V100", "fseventsd", "DocumentRevisions-V100" };
        return exts.contains (f.getFileExtension().trimCharactersAtStart ("."), true);
    }

    void addIfDir (std::vector<Place>& out, const juce::String& label, const juce::File& dir, int depth)
    {
        if (dir.getFullPathName().isNotEmpty() && dir.isDirectory())
            out.push_back ({ label, dir, depth });
    }
}

juce::File ownBundle()
{
    // currentExecutableFile is the plugin's own binary when this runs as a plugin (dladdr on Apple platforms)
    auto f = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    for (auto p = f; p.getFullPathName().length() > 1; p = p.getParentDirectory())
    {
        if (p.hasFileExtension ("vst3;component;appex;vst")) return p;
        if (p.hasFileExtension ("app") || p == p.getParentDirectory()) break;   // a stand-alone app: no plugin storage around it
    }
    return {};
}

juce::String vst3Problem (const juce::File& bundle)
{
    if (! bundle.exists()) return "the file is gone";
    if (! bundle.isDirectory()) return {};   // a single-file VST3 (Windows / Linux)
    const auto contents = bundle.getChildFile ("Contents");
    const auto macos = contents.getChildFile ("MacOS");
   #if JUCE_MAC || JUCE_IOS
    if (! macos.isDirectory())
    {
        if (contents.getChildFile ("x86_64-win").isDirectory() || contents.getChildFile ("x86-win").isDirectory())
            return "a Windows-only VST3 (no Mac version inside)";
        if (contents.getChildFile ("x86_64-linux").isDirectory() || contents.getChildFile ("aarch64-linux").isDirectory())
            return "a Linux-only VST3 (no Mac version inside)";
        return "no Mac binary inside (Contents/MacOS is missing)";
    }
    juce::File binary;
    for (const auto& e : juce::RangedDirectoryIterator (macos, false, "*", juce::File::findFiles)) { binary = e.getFile(); break; }
    if (binary == juce::File()) return "the bundle's Contents/MacOS folder is empty";
    juce::FileInputStream in (binary);
    if (! in.openedOk()) return "its binary cannot be read here (no permission)";
    juce::MemoryBlock head;
    in.readIntoMemoryBlock (head, 4096);
    if (head.getSize() < 8) return "its binary is damaged";
    auto be32 = [&head] (size_t at) -> juce::uint32
    {
        if (at + 4 > head.getSize()) return 0;
        auto* b = static_cast<const juce::uint8*> (head.getData()) + at;
        return ((juce::uint32) b[0] << 24) | ((juce::uint32) b[1] << 16) | ((juce::uint32) b[2] << 8) | b[3];
    };
    auto le32 = [&head] (size_t at) -> juce::uint32
    {
        if (at + 4 > head.getSize()) return 0;
        auto* b = static_cast<const juce::uint8*> (head.getData()) + at;
        return ((juce::uint32) b[3] << 24) | ((juce::uint32) b[2] << 16) | ((juce::uint32) b[1] << 8) | b[0];
    };
    constexpr juce::uint32 cpuArm64 = 0x0100000c, cpuX64 = 0x01000007;
    bool arm = false, intel = false;
    if (be32 (0) == 0xcafebabe || be32 (0) == 0xcafebabf)      // universal binary
    {
        const auto n = juce::jmin<juce::uint32> (be32 (4), 16);
        const size_t entry = be32 (0) == 0xcafebabe ? 20 : 32;
        for (juce::uint32 i = 0; i < n; ++i)
        {
            const auto cpu = be32 (8 + i * entry);
            arm = arm || cpu == cpuArm64;
            intel = intel || cpu == cpuX64;
        }
    }
    else if (le32 (0) == 0xfeedfacf)                               // one architecture
    {
        arm = le32 (4) == cpuArm64;
        intel = le32 (4) == cpuX64;
    }
    else return "its binary is not a Mac plugin";
    if (! arm && intel) return "Intel-only (x86_64): it needs an Apple-silicon (arm64) version to run here";
   #else
    juce::ignoreUnused (macos);
   #endif
    return {};
}

bool runningOnIPhoneOrIPad()
{
   #if JUCE_IOS
    return true;
   #elif JUCE_MAC
    // The Mac plugin can be hosted on an iPhone / iPad by remote-host apps: the home folder then is an
    // app container under /var/mobile (/private/var/mobile).
    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
    return home.contains ("/var/mobile/") || juce::File ("/private/var/mobile/Containers").isDirectory();
   #else
    return false;
   #endif
}

juce::StringArray extraFolders()
{
    juce::StringArray lines;
    lines.addLines (extraFile().loadFileAsString());
    lines.removeEmptyStrings();
    lines.removeDuplicates (false);
    return lines;
}

void addExtraFolder (const juce::File& dir)
{
    auto lines = extraFolders();
    lines.addIfNotAlreadyThere (dir.getFullPathName());
    extraFile().getParentDirectory().createDirectory();
    extraFile().replaceWithText (lines.joinIntoString ("\n"));
}

std::vector<Place> vst3Places (const juce::FileSearchPath& defaults)
{
    std::vector<Place> out;
    for (int i = 0; i < defaults.getNumPaths(); ++i)
        addIfDir (out, "VST3 folder", defaults[i], 4);
    for (auto& p : extraFolders())
        addIfDir (out, "Your folder", juce::File (p), 8);

    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    const auto docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    // ---- around Arpventcha's own plugin bundle: hosts that import plugins (e.g. StudioPort on iPhone / iPad)
    // keep them side by side or in per-plugin folders next to each other
    const auto own = ownBundle();
    if (own != juce::File() && own.exists())
    {
        const auto folder = own.getParentDirectory();
        addIfDir (out, "Next to Arpventcha (" + folder.getFileName() + ")", folder, 4);
        addIfDir (out, "Around Arpventcha", folder.getParentDirectory(), 6);
        addIfDir (out, "Host plug-in storage", folder.getParentDirectory().getParentDirectory(), 8);
    }

   #if JUCE_MAC || JUCE_IOS
    // ---- iPhone / iPad (an iOS app, or the Mac plugin inside an iPhone / iPad host)
    const juce::File mobile ("/private/var/mobile");
    if (runningOnIPhoneOrIPad())
    {
        addIfDir (out, "On My iPhone / iPad (this app's Documents)", docs, 8);
        addIfDir (out, "The host app's Library", home.getChildFile ("Library"), 8);
        addIfDir (out, "The host app's container", home, 8);
        addIfDir (out, "Files: On My iPhone / iPad", mobile.getChildFile ("Containers/Shared/AppGroup"), 7);
        addIfDir (out, "iCloud Drive", mobile.getChildFile ("Library/Mobile Documents"), 7);
        addIfDir (out, "Other apps' Documents", mobile.getChildFile ("Containers/Data/Application"), 5);
        addIfDir (out, "iPhone / iPad Documents", mobile.getChildFile ("Documents"), 5);
        addIfDir (out, "iPhone / iPad Downloads", mobile.getChildFile ("Media/Downloads"), 5);
        addIfDir (out, "iPhone / iPad Media", mobile.getChildFile ("Media"), 4);
        addIfDir (out, "iPhone / iPad plug-ins", mobile.getChildFile ("Library/Audio/Plug-Ins"), 4);
    }
   #endif

   #if JUCE_MAC
    // ---- Mac: where iPhone / iPad files show up on a Mac
    addIfDir (out, "iCloud Drive", home.getChildFile ("Library/Mobile Documents"), 6);
    addIfDir (out, "iPhone / iPad apps on this Mac", home.getChildFile ("Library/Containers"), 5);
   #endif
    return out;
}

//==============================================================================
Vst3Finder::Vst3Finder (std::vector<Place> p, std::function<void (const juce::String&)> prog,
                        std::function<void (Found, int, bool)> d)
    : juce::Thread ("Arpventcha VST3 scan"), places (std::move (p)), progress (std::move (prog)), done (std::move (d))
{
    startThread();
}

Vst3Finder::~Vst3Finder()
{
    alive->store (false);
    stopThread (4000);
}

void Vst3Finder::walk (const juce::File& dir, int depth)
{
    if (threadShouldExit()) return;
    if (juce::Time::getMillisecondCounter() > deadline) { timedOut = true; return; }
    // places overlap (e.g. Documents inside the app container) and links can loop: visit each real folder once
    const auto real = dir.isSymbolicLink() ? dir.getLinkedTarget() : dir;
    if (! visited.insert (real.getFullPathName()).second) return;

    // hidden folders too: some hosts keep imported plug-ins in them
    for (const auto& entry : juce::RangedDirectoryIterator (real, false, "*", juce::File::findFilesAndDirectories))
    {
        if (threadShouldExit() || timedOut) return;
        const auto f = entry.getFile();
        if (f.hasFileExtension ("vst3"))
        {
            found.vst3.addIfNotAlreadyThere (f.getFullPathName());   // a bundle: never walk into it
            continue;
        }
        if (f.hasFileExtension ("component")) { found.components.addIfNotAlreadyThere (f.getFullPathName()); continue; }
        if (f.hasFileExtension ("vst") && entry.isDirectory()) { found.vst2.addIfNotAlreadyThere (f.getFullPathName()); continue; }
        if (depth > 0 && ! isOpaqueBundle (f) && (entry.isDirectory() || (f.isSymbolicLink() && f.getLinkedTarget().isDirectory())))
            walk (f, depth - 1);
    }
}

void Vst3Finder::run()
{
    deadline = juce::Time::getMillisecondCounter() + 60000;
    int searched = 0;
    for (auto& p : places)
    {
        if (threadShouldExit() || timedOut) break;
        auto flag = alive;
        auto label = p.label + "  (" + p.dir.getFullPathName() + ")";
        juce::MessageManager::callAsync ([flag, label, cb = progress] { if (flag->load() && cb) cb (label); });
        walk (p.dir, p.depth);
        ++searched;
    }
    if (threadShouldExit()) return;
    auto flag = alive;
    juce::MessageManager::callAsync ([flag, files = found, searched, t = timedOut, cb = done]
    {
        if (flag->load() && cb) cb (files, searched, t);
    });
}
} // namespace PluginScan
} // namespace arp
