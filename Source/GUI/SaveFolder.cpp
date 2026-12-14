#include "SaveFolder.h"
#include "Widgets.h"
#include "../Engine/Clip.h"
#include "../Engine/OfflineRenderer.h"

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

// ============================================================================ in-window Save As / Open
namespace
{
/** The component the panel covers: the editor's top-level view (so it scales with the mobile layout). */
juce::Component* overlayHostFor (juce::Component* c)
{
    if (c == nullptr) return nullptr;
    while (auto* p = c->getParentComponent())
    {
        if (dynamic_cast<juce::AudioProcessorEditor*> (p) != nullptr) break;
        c = p;
    }
    return c;
}

class FilePanel : public juce::Component, private juce::FileBrowserListener, private juce::ComponentListener
{
public:
    enum class Mode { save, open, folder };
    FilePanel (juce::Component& host, const juce::String& title, Mode m, const juce::File& initial, const juce::String& patterns,
               std::function<void (const juce::File&)> onDone)
        : hostComp (host), mode (m), save (m == Mode::save), filter (patterns, "*", "Files"),
          browser (m == Mode::save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                   : m == Mode::open ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                     : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                   initial, &filter, nullptr),
          callback (std::move (onDone))
    {
        titleLabel.setText (title, juce::dontSendNotification);
        titleLabel.setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (titleLabel);
        browser.setFilenameBoxLabel (save ? "Name:" : mode == Mode::open ? "File:" : "Folder:");
        browser.addListener (this);
        addAndMakeVisible (browser);
        okBtn.setButtonText (okText());
        okBtn.onClick = [this] { confirm(); };
        cancelBtn.onClick = [this] { if (! busy) finish ({}); };
        addAndMakeVisible (okBtn);
        addAndMakeVisible (cancelBtn);
        addChildComponent (progressBar);

        const auto docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        const std::vector<std::pair<juce::String, juce::File>> places {
            { "Exports", ClipIO::userSubDir ("Exports") },
            { "Desktop", juce::File::getSpecialLocation (juce::File::userDesktopDirectory) },
            { "Documents", docs },
            { "Music", juce::File::getSpecialLocation (juce::File::userMusicDirectory) },
            { "Downloads", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads") } };
        for (auto& [name, dir] : places)
        {
            if (! dir.isDirectory()) continue;
            auto* b = placeBtns.add (new juce::TextButton (name));
            b->onClick = [this, d = dir] { browser.setRoot (d); };
            addAndMakeVisible (b);
        }
        auto* nf = placeBtns.add (new juce::TextButton ("New Folder"));
        nf->onClick = [this] { newFolder(); };
        addAndMakeVisible (nf);

        setWantsKeyboardFocus (true);
        host.addAndMakeVisible (this);
        host.addComponentListener (this);
        setBounds (host.getLocalBounds());
        toFront (true);
    }

    ~FilePanel() override { hostComp.removeComponentListener (this); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.55f));
        const auto bg = findColour (juce::ResizableWindow::backgroundColourId);
        g.setColour (bg.brighter (0.06f));
        g.fillRoundedRectangle (box.toFloat(), 14.0f);
        g.setColour (findColour (juce::TextButton::buttonOnColourId).withAlpha (0.8f));
        g.drawRoundedRectangle (box.toFloat().reduced (1.0f), 14.0f, 2.0f);
    }

    void resized() override
    {
        const float b = boostOf (*this);
        const bool wide = getWidth() > getHeight();
        const int rowH = juce::roundToInt ((wide ? 34 : 40) * b), gap = 8;
        box = getLocalBounds().reduced (juce::jmin (40, getWidth() / 30), juce::jmin (30, getHeight() / 30));
        auto r = box.reduced (12);
        titleLabel.setFont (juce::Font (juce::FontOptions ((wide ? 17.0f : 22.0f) * b, juce::Font::bold)));
        auto bottom = r.removeFromBottom (rowH);
        if (save)
        {
            // the export progress bar sits below Save / Cancel
            progressBar.setBounds (bottom);
            r.removeFromBottom (gap);
            bottom = r.removeFromBottom (rowH);
        }
        cancelBtn.setBounds (bottom.removeFromLeft (bottom.getWidth() / 2).reduced (gap / 2, 0));
        okBtn.setBounds (bottom.reduced (gap / 2, 0));
        r.removeFromBottom (gap);
        if (wide)
        {
            // landscape: folder shortcuts in a column on the left, the browser gets the full height
            auto col = r.removeFromLeft (juce::jmax (120, r.getWidth() / 5));
            r.removeFromLeft (gap);
            titleLabel.setBounds (col.removeFromTop (rowH));
            const int h = juce::jmin (rowH, (col.getHeight() - gap * placeBtns.size()) / juce::jmax (1, placeBtns.size()));
            for (auto* p : placeBtns) { p->setBounds (col.removeFromTop (h)); col.removeFromTop (gap); }
        }
        else
        {
            titleLabel.setBounds (r.removeFromTop (rowH));
            r.removeFromTop (gap);
            std::vector<FlowItem> items;
            for (auto* p : placeBtns) items.push_back ({ p, juce::roundToInt (120 * b) });
            const int used = layoutFlow (r, items, rowH, gap, true);
            r.removeFromTop (used + gap);
        }
        browser.setBounds (r);
    }

    /** Save mode: the panel stays open while the files are written; the progress bar shows how far it got.
        Call close() when done. */
    void startBusy()
    {
        busy = true;
        progressValue = 0.0;
        progressBar.setVisible (true);
        okBtn.setButtonText ("Saving...");
        okBtn.setEnabled (false);
        cancelBtn.setEnabled (false);
        browser.setEnabled (false);
        for (auto* p : placeBtns) p->setEnabled (false);
        busyTimer.owner = this;
        busyTimer.startTimerHz (20);
    }
    void close()
    {
        busyTimer.stopTimer();
        delete this;
    }
    /** Called with the chosen file (save mode) instead of closing the panel. */
    std::function<void (const juce::File&)> onSaveChosen;

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (busy) return true;
        if (k == juce::KeyPress::escapeKey) { finish ({}); return true; }
        if (k == juce::KeyPress::returnKey) { confirm(); return true; }
        return false;
    }

private:
    juce::Component& hostComp;
    const Mode mode;
    const bool save;
    juce::String okText() const { return save ? "Save" : mode == Mode::open ? "Open" : "Use This Folder"; }
    juce::WildcardFileFilter filter;
    juce::FileBrowserComponent browser;
    juce::Label titleLabel;
    juce::TextButton okBtn, cancelBtn { "Cancel" };
    juce::OwnedArray<juce::TextButton> placeBtns;
    juce::Rectangle<int> box;
    std::function<void (const juce::File&)> callback;
    juce::File pendingReplace;
    bool busy = false;
    double progressValue = 0.0;
    juce::ProgressBar progressBar { progressValue };
    struct BusyTimer : juce::Timer
    {
        FilePanel* owner = nullptr;
        void timerCallback() override { if (owner != nullptr) owner->progressValue = juce::jlimit (0.0, 1.0, (double) OfflineRenderer::Progress::get()); }
    } busyTimer;

    void componentMovedOrResized (juce::Component&, bool, bool) override { setBounds (hostComp.getLocalBounds()); }

    void selectionChanged() override {}
    void fileClicked (const juce::File&, const juce::MouseEvent&) override {}
    void browserRootChanged (const juce::File&) override { pendingReplace = juce::File(); okBtn.setButtonText (okText()); }
    void fileDoubleClicked (const juce::File& f) override
    {
        if (f.isDirectory()) { browser.setRoot (f); return; }
        if (mode != Mode::folder) confirm();
    }

    void confirm()
    {
        if (mode == Mode::folder)
        {
            const auto hi = browser.getHighlightedFile();
            finish (hi.isDirectory() ? hi : browser.getRoot());
            return;
        }
        auto f = browser.getSelectedFile (0);
        if (f == juce::File() || f.isDirectory())
        {
            if (f.isDirectory()) browser.setRoot (f);
            return;
        }
        if (save)
        {
            if (f.getFileName().trim().isEmpty()) return;
            if (f.existsAsFile() && pendingReplace != f)
            {
                pendingReplace = f;   // second press replaces
                okBtn.setButtonText ("Replace?");
                return;
            }
        }
        else if (! f.existsAsFile()) return;
        if (save && onSaveChosen) { auto cb = onSaveChosen; cb (f); return; }
        finish (f);
    }

    void newFolder()
    {
        auto dir = browser.getRoot().getNonexistentChildFile ("New Folder", {}, false);
        if (dir.createDirectory()) { browser.setRoot (dir); }
    }

    void finish (const juce::File& f)
    {
        auto cb = std::move (callback);
        juce::Component::SafePointer<FilePanel> self (this);
        if (cb) cb (f);
        if (self != nullptr) delete this;
    }
};

/** Shown over the plugin window while an export started from the system Save dialog is written. */
class ProgressPanel : public juce::Component, private juce::Timer
{
public:
    ProgressPanel (juce::Component& host, const juce::String& title)
    {
        label.setText (title, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);
        addAndMakeVisible (bar);
        host.addAndMakeVisible (this);
        setBounds (host.getLocalBounds());
        toFront (false);
        startTimerHz (20);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.45f));
        g.setColour (findColour (juce::ResizableWindow::backgroundColourId).brighter (0.06f));
        g.fillRoundedRectangle (box.toFloat(), 12.0f);
        g.setColour (findColour (juce::TextButton::buttonOnColourId).withAlpha (0.8f));
        g.drawRoundedRectangle (box.toFloat().reduced (1.0f), 12.0f, 2.0f);
    }
    void resized() override
    {
        const float b = boostOf (*this);
        const int rowH = juce::roundToInt (34 * b);
        box = getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 20, juce::roundToInt (460 * b)), rowH * 2 + 40);
        auto r = box.reduced (14);
        label.setFont (juce::Font (juce::FontOptions (16.0f * b, juce::Font::bold)));
        label.setBounds (r.removeFromTop (rowH));
        r.removeFromTop (6);
        bar.setBounds (r.removeFromTop (rowH));
    }
private:
    juce::Label label;
    double value = 0.0;
    juce::ProgressBar bar { value };
    juce::Rectangle<int> box;
    void timerCallback() override { value = juce::jlimit (0.0, 1.0, (double) OfflineRenderer::Progress::get()); }
};

std::atomic<bool>& exportRunning()
{
    static std::atomic<bool> running { false };
    return running;
}

/** Runs write() on a background thread (rendering can take a while), then, on the message thread,
    finished (files) - files is empty when it failed. */
void runInBackground (const juce::File& target, std::function<juce::Array<juce::File> (const juce::File&)> write,
                      std::function<void (const juce::Array<juce::File>&)> finished)
{
    OfflineRenderer::Progress::reset();
    const bool launched = juce::Thread::launch ([target, write, finished]
    {
        auto files = write (target);
        juce::MessageManager::callAsync ([files, finished] { finished (files); });
    });
    if (! launched) finished (write (target));   // no thread: do it here
}

/** Copies the written files from the temporary folder next to `chosen` and reports. */
void deliver (const juce::File& chosen, const juce::File& tmp, const juce::Array<juce::File>& files,
              std::function<void (const juce::String&)> done)
{
    if (files.isEmpty()) { tmp.deleteRecursively(); done ("Export failed"); return; }
    const Target t { juce::URL (chosen.getParentDirectory()) };
    juce::String err;
    const int n = copyInto (t, files, err);
    tmp.deleteRecursively();
    if (n == 0) { done (err.isNotEmpty() ? err : juce::String ("Export failed")); return; }
    remember (t);
    juce::StringArray names;
    for (auto& f : files) names.add (f.getFileName());
    done ("Saved " + names.joinIntoString (" + ") + "  to  " + t.displayName() + (err.isNotEmpty() ? "  (" + err + ")" : juce::String()));
}

/** Writes in the background, with the progress shown by `panel` (the in-window Save panel) or by a
    progress overlay on `host`. */
void writeAndSave (const juce::File& chosen, std::function<juce::Array<juce::File> (const juce::File&)> write,
                   std::function<void (const juce::String&)> done, juce::Component* host, FilePanel* panel = nullptr)
{
    if (exportRunning().exchange (true))
    {
        if (panel != nullptr) panel->close();
        done ("Busy: the previous export is still being written");
        return;
    }
    juce::Component::SafePointer<FilePanel> panelPtr (panel);
    juce::Component::SafePointer<juce::Component> overlay;
    if (panel != nullptr) panel->startBusy();
    else if (host != nullptr) overlay = new ProgressPanel (*host, "Saving " + chosen.getFileName() + "...");
    const auto tmp = freshTempDir();
    runInBackground (tmp.getChildFile (chosen.getFileName()), write,
        [chosen, tmp, done, panelPtr, overlay] (const juce::Array<juce::File>& files)
        {
            exportRunning() = false;
            if (panelPtr != nullptr) panelPtr->close();
            if (overlay != nullptr) delete overlay.getComponent();
            deliver (chosen, tmp, files, done);
        });
}
} // namespace

void saveAs (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
             const juce::String& title, const juce::String& fileName,
             std::function<juce::Array<juce::File> (const juce::File&)> write,
             std::function<void (const juce::String&)> done)
{
    const auto folder = last();
    const auto ext = fileName.fromLastOccurrenceOf (".", true, false);
    auto ensureExt = [ext] (juce::File f) { return f.hasFileExtension (ext) ? f : f.withFileExtension (ext); };

   #if ! (JUCE_ANDROID || JUCE_IOS)
    if (inWindow)
        if (auto* host = overlayHostFor (from))
        {
            const auto start = (folder.isLocal() ? folder.localDir() : ClipIO::userSubDir ("Exports")).getChildFile (fileName);
            auto* panel = new FilePanel (*host, title, FilePanel::Mode::save, start, "*" + ext, [] (const juce::File&) {});
            juce::Component::SafePointer<FilePanel> sp (panel);
            panel->onSaveChosen = [write, done, ensureExt, sp] (const juce::File& f)
            {
                if (sp != nullptr) writeAndSave (ensureExt (f), write, done, nullptr, sp.getComponent());
            };
            return;
        }
   #else
    juce::ignoreUnused (inWindow);
   #endif

    juce::Component::SafePointer<juce::Component> host (overlayHostFor (from));
    const auto startDir = folder.isLocal() ? folder.localDir() : juce::File();
    holder = std::make_unique<juce::FileChooser> (title, startDir != juce::File() ? startDir.getChildFile (fileName) : juce::File(), "*" + ext);
    holder->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
        [write, done, ensureExt, fileName, host] (const juce::FileChooser& fc)
        {
            const auto url = fc.getURLResult();
            if (url.isEmpty()) return;
            if (url.isLocalFile()) { writeAndSave (ensureExt (url.getLocalFile()), write, done, host.getComponent()); return; }
           #if JUCE_ANDROID
            // a document the system picker created: write the main file into it
            if (exportRunning().exchange (true)) { done ("Busy: the previous export is still being written"); return; }
            juce::Component::SafePointer<juce::Component> overlay;
            if (host != nullptr) overlay = new ProgressPanel (*host, "Saving...");
            const auto tmp = freshTempDir();
            runInBackground (tmp.getChildFile (fileName), write, [url, tmp, done, overlay] (const juce::Array<juce::File>& files)
            {
                exportRunning() = false;
                if (overlay != nullptr) delete overlay.getComponent();
                const auto doc = juce::AndroidDocument::fromDocument (url);
                std::unique_ptr<juce::OutputStream> os (doc.hasValue() ? doc.createOutputStream() : nullptr);
                juce::FileInputStream in (files.isEmpty() ? juce::File() : files.getFirst());
                if (os == nullptr || ! in.openedOk()) { tmp.deleteRecursively(); done ("Export failed"); return; }
                os->writeFromInputStream (in, -1);
                os->flush();
                tmp.deleteRecursively();
                done ("Saved " + doc.getInfo().getName());
            });
           #else
            done ("Export failed: that location can't be written");
           #endif
        });
}

void chooseFolder (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
                   const juce::String& title, std::function<void (const Target&)> onChosen)
{
   #if ! (JUCE_ANDROID || JUCE_IOS)
    if (inWindow)
        if (auto* host = overlayHostFor (from))
        {
            const auto start = last();
            new FilePanel (*host, title, FilePanel::Mode::folder,
                           start.isLocal() ? start.localDir() : ClipIO::userSubDir ("Exports"), "*",
                           [onChosen] (const juce::File& f)
                           {
                               if (! f.isDirectory()) return;
                               const Target t { juce::URL (f) };
                               remember (t);
                               onChosen (t);
                           });
            return;
        }
   #else
    juce::ignoreUnused (from, inWindow);
   #endif
    choose (holder, title, onChosen);
}

bool browseInWindow (juce::Component* from, const juce::String& title, const juce::File& startDir,
                     std::function<void (const juce::File&)> onChosen)
{
   #if JUCE_ANDROID || JUCE_IOS
    juce::ignoreUnused (from, title, startDir, onChosen);
    return false;
   #else
    auto* host = overlayHostFor (from);
    if (host == nullptr) return false;
    new FilePanel (*host, title, FilePanel::Mode::folder, startDir.isDirectory() ? startDir : juce::File::getSpecialLocation (juce::File::userHomeDirectory),
                   "*", [onChosen] (const juce::File& f) { if (f.exists()) onChosen (f); });
    return true;
   #endif
}

void openFile (std::unique_ptr<juce::FileChooser>& holder, juce::Component* from, bool inWindow,
               const juce::String& title, const juce::File& startDir, const juce::String& patterns,
               std::function<void (const juce::File&, const juce::String&)> onOpened)
{
   #if ! (JUCE_ANDROID || JUCE_IOS)
    if (inWindow)
        if (auto* host = overlayHostFor (from))
        {
            new FilePanel (*host, title, FilePanel::Mode::open, startDir, patterns, [onOpened] (const juce::File& f)
            {
                if (f.existsAsFile()) onOpened (f, f.getFileName());
            });
            return;
        }
   #else
    juce::ignoreUnused (from, inWindow);
   #endif
    chooseAndOpen (holder, title, startDir, patterns, onOpened);
}
} // namespace SaveFolder
} // namespace arp
