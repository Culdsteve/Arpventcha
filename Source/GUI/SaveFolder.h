#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace arp
{
/** Exports work like Import MIDI: a picker opens, you choose a folder, and the files are written into it
    with their automatic names ("Key Scale BPM - Name.mid"). On Android the folder is a document tree
    chosen with the system picker (Downloads, Music, Drive ...); on the desktop it is an ordinary folder. */
namespace SaveFolder
{
    /** A chosen folder: a file:// URL on the desktop, a content:// tree on Android. */
    struct Target
    {
        juce::URL url;
        bool isValid() const          { return ! url.isEmpty(); }
        bool isLocal() const          { return url.isLocalFile(); }
        juce::File localDir() const   { return url.isLocalFile() ? url.getLocalFile() : juce::File(); }
        juce::String displayName() const;
    };

    /** The folder exports went to last (remembered between sessions); on the desktop it starts as Documents/Arpventcha/Exports. */
    Target last();
    void remember (const Target&);

    /** Opens the folder picker. The callback gets the chosen folder (not called when cancelled). */
    void choose (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title, std::function<void (const Target&)> onChosen);

    /** Copies files into the folder (overwriting files with the same name on the desktop).
        Returns the number copied; error explains a failure. */
    int copyInto (const Target&, const juce::Array<juce::File>& files, juce::String& error);

    /** The usual export flow: choose a folder, let write() create the files in a fresh temporary folder,
        copy them into the chosen folder and report "Saved ... to <folder>" (or the error) through done. */
    void chooseAndSave (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title,
                        std::function<juce::Array<juce::File> (const juce::File& tempDir)> write,
                        std::function<void (const juce::String& message)> done);

    /** Opens one file with the picker (like Import MIDI) and hands over a readable local copy plus its display name. */
    void chooseAndOpen (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title, const juce::File& startDir,
                        const juce::String& patterns,
                        std::function<void (const juce::File& localCopy, const juce::String& displayName)> onOpened);

    /** Save As: a save dialog opens in the last export folder with the automatic file name filled in
        ("D Lydian 90bpm - Name.mid"); you can pick any folder, change the name and press Save.
        write (target) creates the file(s) - target is in a temporary folder and carries the chosen name;
        extra files it returns (e.g. "... Bass.mid") are saved next to it. done reports "Saved ..." or the error.
        inWindow: show the dialog inside the plugin window with big controls (mobile layout, and hosts that
        only show the plugin's own window, e.g. remote-screen apps); otherwise the system save dialog. */
    void saveAs (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
                 const juce::String& title, const juce::String& fileName,
                 std::function<juce::Array<juce::File> (const juce::File& target)> write,
                 std::function<void (const juce::String& message)> done);

    /** Choose a folder (Batch): the in-window browser with big controls when inWindow, else the system picker. */
    void chooseFolder (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
                       const juce::String& title, std::function<void (const Target&)> onChosen);

    /** Open a file with the in-window browser (big controls) when inWindow, else like chooseAndOpen. */
    void openFile (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
                   const juce::String& title, const juce::File& startDir, const juce::String& patterns,
                   std::function<void (const juce::File& localCopy, const juce::String& displayName)> onOpened);

    /** The in-window browser (big controls) to pick a folder or a bundle such as a .vst3 (folders are entered
        with a double tap; "Use This" picks the highlighted item, else the open folder). Returns false when
        there is no window to show it in (then nothing is shown). */
    bool browseInWindow (juce::Component* from, const juce::String& title, const juce::File& startDir,
                         std::function<void (const juce::File&)> onChosen);

    /** A fresh empty temporary folder for exports. */
    juce::File freshTempDir();

    /** True on platforms that cannot show a folder in a file manager (Android / iOS). */
    bool cannotReveal();
}
} // namespace arp
