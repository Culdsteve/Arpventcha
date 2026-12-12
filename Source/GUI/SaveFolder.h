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

    /** A fresh empty temporary folder for exports. */
    juce::File freshTempDir();

    /** True on platforms that cannot show a folder in a file manager (Android / iOS). */
    bool cannotReveal();
}
} // namespace arp
