#include "SaveFolder.h"
#include "../Engine/Clip.h"

namespace arp
{
namespace SaveFolder
{
namespace
{
    juce::File memoFile() { return ClipIO::userDir().getChildFile ("last-export-folder.txt"); }

    juce::String mimeFor (const juce::File& f)
    {
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext == ".mid" || ext == ".midi") return "audio/midi";
        if (ext == ".mp3") return "audio/mpeg";
        if (ext == ".wav") return "audio/wav";
        return "application/octet-stream";
    }
}

bool cannotReveal()
{
   #if JUCE_ANDROID || JUCE_IOS
    return true;
   #else
    return false;
   #endif
}

juce::String Target::displayName() const
{
    if (! isValid()) return "(no folder chosen)";
    if (isLocal()) return url.getLocalFile().getFullPathName();
    // content://.../tree/primary%3AMusic%2FArpventcha  ->  Music/Arpventcha
    auto s = juce::URL::removeEscapeChars (url.toString (false));
    s = s.fromLastOccurrenceOf ("/tree/", false, false).upToFirstOccurrenceOf ("/document/", false, false);
    return s.fromFirstOccurrenceOf (":", false, false).isNotEmpty() ? s.fromFirstOccurrenceOf (":", false, false) : s;
}

Target last()
{
    const auto saved = memoFile().loadFileAsString().trim();
    if (saved.isNotEmpty())
    {
        Target t { juce::URL (saved) };
        if (! t.isLocal() || t.localDir().isDirectory()) return t;
    }
   #if JUCE_ANDROID || JUCE_IOS
    return {};
   #else
    return { juce::URL (ClipIO::userSubDir ("Exports")) };
   #endif
}

void remember (const Target& t)
{
    if (t.isValid()) memoFile().replaceWithText (t.url.toString (false));
}

juce::File freshTempDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::tempDirectory)
                 .getChildFile ("ArpventchaExport").getNonexistentChildFile ("job", {}, false);
    d.createDirectory();
    return d;
}

void choose (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title, std::function<void (const Target&)> onChosen)
{
    const auto start = last();
    holder = std::make_unique<juce::FileChooser> (title, start.isLocal() ? start.localDir() : juce::File());
    holder->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [onChosen] (const juce::FileChooser& fc)
        {
            const auto url = fc.getURLResult();
            if (url.isEmpty()) return;
            Target t { url };
            if (t.isLocal() && ! t.localDir().isDirectory()) return;
           #if JUCE_ANDROID
            juce::AndroidDocumentPermission::takePersistentReadWriteAccess (url);   // so the next export can reuse it
           #endif
            remember (t);
            onChosen (t);
        });
}

int copyInto (const Target& t, const juce::Array<juce::File>& files, juce::String& error)
{
    int copied = 0;
    if (! t.isValid()) { error = "No folder chosen"; return 0; }
    if (t.isLocal())
    {
        const auto dir = t.localDir();
        for (auto& f : files)
        {
            const auto dest = dir.getChildFile (f.getFileName());
            if (dest.exists()) dest.deleteFile();
            if (f.copyFileTo (dest)) ++copied;
            else error = "Could not write " + dest.getFullPathName();
        }
        return copied;
    }

    const auto tree = juce::AndroidDocument::fromTree (t.url);
    if (! tree.hasValue()) { error = "That folder can't be opened any more - choose it again"; return 0; }
    for (auto& f : files)
    {
        // replace a file with the same name instead of getting "Name (1).mid"
        for (auto it = juce::AndroidDocumentIterator::makeNonRecursive (tree); it != juce::AndroidDocumentIterator(); ++it)
        {
            const auto child = *it;
            if (child.getInfo().getName() == f.getFileName()) { child.deleteDocument(); break; }
        }
        const auto doc = tree.createChildDocumentWithTypeAndName (mimeFor (f), f.getFileName());
        std::unique_ptr<juce::OutputStream> os (doc.hasValue() ? doc.createOutputStream() : nullptr);
        juce::FileInputStream in (f);
        if (os == nullptr || ! in.openedOk()) { error = "Could not write " + f.getFileName() + " into " + t.displayName(); continue; }
        os->writeFromInputStream (in, -1);
        os->flush();
        ++copied;
    }
    return copied;
}

void chooseAndSave (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title,
                    std::function<juce::Array<juce::File> (const juce::File&)> write,
                    std::function<void (const juce::String&)> done)
{
    choose (holder, title, [write, done] (const Target& t)
    {
        const auto tmp = freshTempDir();
        const auto files = write (tmp);
        if (files.isEmpty()) { tmp.deleteRecursively(); done ("Export failed"); return; }
        juce::String err;
        const int n = copyInto (t, files, err);
        tmp.deleteRecursively();
        if (n == 0) { done (err.isNotEmpty() ? err : juce::String ("Export failed")); return; }
        juce::StringArray names;
        for (auto& f : files) names.add (f.getFileName());
        done ("Saved " + names.joinIntoString (" + ") + "  to  " + t.displayName() + (err.isNotEmpty() ? "  (" + err + ")" : juce::String()));
    });
}

void chooseAndOpen (std::unique_ptr<juce::FileChooser>& holder, const juce::String& title, const juce::File& startDir,
                    const juce::String& patterns, std::function<void (const juce::File&, const juce::String&)> onOpened)
{
   #if JUCE_ANDROID || JUCE_IOS
    juce::ignoreUnused (patterns);
    holder = std::make_unique<juce::FileChooser> (title, startDir, "*");   // the system picker filters by MIME type, not by pattern
   #else
    holder = std::make_unique<juce::FileChooser> (title, startDir, patterns);
   #endif
    holder->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [onOpened] (const juce::FileChooser& fc)
        {
            const auto url = fc.getURLResult();
            if (url.isEmpty()) return;
            if (url.isLocalFile())
            {
                const auto f = url.getLocalFile();
                if (f.existsAsFile()) onOpened (f, f.getFileName());
                return;
            }
            const auto doc = juce::AndroidDocument::fromDocument (url);
            std::unique_ptr<juce::InputStream> in (doc.hasValue() ? doc.createInputStream() : nullptr);
            if (in == nullptr) return;
            auto name = doc.getInfo().getName();
            if (name.isEmpty()) name = "Imported.mid";
            const auto copy = freshTempDir().getChildFile (juce::File::createLegalFileName (name));
            {
                juce::FileOutputStream out (copy);
                if (! out.openedOk()) return;
                out.writeFromInputStream (*in, -1);
            }
            onOpened (copy, name);
        });
}
} // namespace SaveFolder
} // namespace arp
