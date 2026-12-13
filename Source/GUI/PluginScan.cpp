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
                                              "photoslibrary", "musiclibrary", "logicx", "band", "xcodeproj", "git", "lproj" };
        return exts.contains (f.getFileExtension().trimCharactersAtStart ("."), true);
    }

    void addIfDir (std::vector<Place>& out, const juce::String& label, const juce::File& dir, int depth)
    {
        if (dir.getFullPathName().isNotEmpty() && dir.isDirectory())
            out.push_back ({ label, dir, depth });
    }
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

   #if JUCE_MAC || JUCE_IOS
    // ---- iPhone / iPad (an iOS app, or the Mac plugin inside an iPhone / iPad host)
    const juce::File mobile ("/private/var/mobile");
    if (runningOnIPhoneOrIPad())
    {
        addIfDir (out, "On My iPhone / iPad (this app's Documents)", docs, 8);
        addIfDir (out, "This app's container", home, 6);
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
    // ---- Mac: the same places as seen from macOS
    addIfDir (out, "Audio Plug-Ins", juce::File ("/Library/Audio/Plug-Ins"), 3);
    addIfDir (out, "Audio Plug-Ins (user)", home.getChildFile ("Library/Audio/Plug-Ins"), 3);
    addIfDir (out, "iCloud Drive", home.getChildFile ("Library/Mobile Documents"), 6);
    addIfDir (out, "iPhone / iPad apps on this Mac", home.getChildFile ("Library/Containers"), 5);
    addIfDir (out, "App group containers", home.getChildFile ("Library/Group Containers"), 4);
    addIfDir (out, "Documents", docs, 5);
    addIfDir (out, "Downloads", home.getChildFile ("Downloads"), 4);
    addIfDir (out, "Desktop", juce::File::getSpecialLocation (juce::File::userDesktopDirectory), 3);
   #elif JUCE_WINDOWS
    addIfDir (out, "Documents", docs, 4);
    addIfDir (out, "Downloads", home.getChildFile ("Downloads"), 4);
   #elif JUCE_LINUX
    addIfDir (out, "VST3 (user)", home.getChildFile (".vst3"), 4);
    addIfDir (out, "Documents", docs, 4);
    addIfDir (out, "Downloads", home.getChildFile ("Downloads"), 4);
   #endif
    return out;
}

//==============================================================================
Vst3Finder::Vst3Finder (std::vector<Place> p, std::function<void (const juce::String&)> prog,
                        std::function<void (juce::StringArray, int, bool)> d)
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
    const auto key = dir.getFullPathName();
    if (! visited.insert (key).second) return;   // places overlap (e.g. Documents inside the app container)

    for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*", juce::File::findFilesAndDirectories
                                                                                | juce::File::ignoreHiddenFiles))
    {
        if (threadShouldExit() || timedOut) return;
        const auto f = entry.getFile();
        if (f.hasFileExtension ("vst3"))
        {
            found.addIfNotAlreadyThere (f.getFullPathName());   // a bundle: never walk into it
            continue;
        }
        if (entry.isDirectory() && depth > 0 && ! f.isSymbolicLink() && ! isOpaqueBundle (f))
            walk (f, depth - 1);
    }
}

void Vst3Finder::run()
{
    deadline = juce::Time::getMillisecondCounter() + 45000;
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
