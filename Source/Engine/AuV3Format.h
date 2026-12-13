#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace arp
{
/** A small Audio Unit host built only on the AUv3 API (AUAudioUnit), which exists on macOS, iOS and
    iPadOS. It replaces JUCE's AudioUnit hosting so the plugin binary has no macOS-only dependencies
    (remote hosts such as StudioPort load the macOS plugin on iPhone / iPad and reject those).
    Loads AUv3 instruments, and AUv2 instruments through Apple's AUv3 bridge.

    Identifiers look like "AUv3:aumu,Subt,Manu". Created asynchronously (AUv3 requires it).
    Plugin editor: the instrument's own AUv3 screen, or the generic parameter editor if it has none. */
class AuV3Format : public juce::AudioPluginFormat
{
public:
    static constexpr const char* formatName = "AUv3";

    /** True on Apple platforms where the AUv3 API can be reached. */
    static bool isAvailable();

    juce::String getName() const override { return formatName; }
    void findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>&, const juce::String& identifier) override;
    bool fileMightContainThisPluginType (const juce::String& identifier) override { return identifier.startsWith (juce::String (formatName) + ":"); }
    juce::String getNameOfPluginFromIdentifier (const juce::String& identifier) override;
    bool pluginNeedsRescanning (const juce::PluginDescription&) override { return false; }
    bool doesPluginStillExist (const juce::PluginDescription&) override;
    bool canScanForPlugins() const override { return isAvailable(); }
    bool isTrivialToScan() const override { return true; }
    juce::StringArray searchPathsForPlugins (const juce::FileSearchPath&, bool recursive, bool allowAsync) override;
    juce::FileSearchPath getDefaultLocationsToSearch() override { return {}; }
    bool requiresUnblockedMessageThreadDuringCreation (const juce::PluginDescription&) const override { return true; }

protected:
    void createPluginInstance (const juce::PluginDescription&, double initialSampleRate, int initialBufferSize,
                               PluginCreationCallback) override;
};
} // namespace arp
