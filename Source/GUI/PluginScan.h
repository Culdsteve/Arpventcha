#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <set>

namespace arp
{
/** "Scan for VST3": looks for .vst3 instruments in the standard VST3 folders and in the folders an iPhone or
    iPad uses (the host app's Documents = Files "On My iPhone / iPad", the shared app-group containers, iCloud
    Drive, other apps' Documents where the system allows it), plus the matching places on a Mac (iCloud Drive,
    the containers of iPhone / iPad apps on Apple silicon) and any folder you added with "Load .vst3...". */
namespace PluginScan
{
    struct Place
    {
        juce::String label;
        juce::File dir;
        int depth = 4;   // how many folder levels below dir are searched
    };

    /** True when this code runs inside an iPhone / iPad app (also the Mac plugin hosted on iOS). */
    bool runningOnIPhoneOrIPad();

    /** The existing folders to search, most likely first. defaults: the VST3 format's own locations. */
    std::vector<Place> vst3Places (const juce::FileSearchPath& defaults);

    /** Folders you added yourself (remembered between sessions; they are searched by every scan). */
    juce::StringArray extraFolders();
    void addExtraFolder (const juce::File&);

    /** Finds .vst3 bundles / files on a background thread; nothing is loaded. progress and done are called on
        the message thread. Stops after the time limit so huge drives cannot hang the scan. */
    class Vst3Finder : private juce::Thread
    {
    public:
        Vst3Finder (std::vector<Place>, std::function<void (const juce::String& place)> progress,
                    std::function<void (juce::StringArray files, int placesSearched, bool timedOut)> done);
        ~Vst3Finder() override;

    private:
        void run() override;
        void walk (const juce::File& dir, int depth);

        std::vector<Place> places;
        std::function<void (const juce::String&)> progress;
        std::function<void (juce::StringArray, int, bool)> done;
        juce::StringArray found;
        std::set<juce::String> visited;
        juce::uint32 deadline = 0;
        bool timedOut = false;
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    };
}
} // namespace arp
