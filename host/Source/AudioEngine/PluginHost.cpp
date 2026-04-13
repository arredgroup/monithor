#include "PluginHost.h"

PluginHost::PluginHost()
{
#if JUCE_PLUGINHOST_VST3
    formatManager.addFormat(std::make_unique<juce::VST3PluginFormat>());
#endif
#if JUCE_PLUGINHOST_AU
    formatManager.addFormat(std::make_unique<juce::AudioUnitPluginFormat>());
#endif
#if JUCE_PLUGINHOST_VST
    formatManager.addFormat(std::make_unique<juce::VSTPluginFormat>());
#endif
}

PluginHost::~PluginHost()
{
    activeScanner.reset();
}

// ── scanForPlugins ─────────────────────────────────────────────────────────────

void PluginHost::scanForPlugins(ScanCompleteCallback onComplete,
                                 ScanProgressCallback onProgress)
{
    activeScanner.reset();
    activeScanner = std::make_unique<Scanner>(pluginList,
                                               formatManager,
                                               getDefaultSearchPaths(),
                                               std::move(onComplete),
                                               std::move(onProgress));
}

// ── Scanner implementation ─────────────────────────────────────────────────────

PluginHost::Scanner::Scanner(juce::KnownPluginList& list,
                               juce::AudioPluginFormatManager& mgr,
                               juce::FileSearchPath p,
                               ScanCompleteCallback complete,
                               ScanProgressCallback progress)
    : pluginList(list), formatManager(mgr), paths(std::move(p)),
      onComplete(std::move(complete)), onProgress(std::move(progress))
{
    // Build a flat list of (formatName, identifier) pairs for all formats/paths.
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* fmt = formatManager.getFormat(i);
        auto identifiers = fmt->searchPathsForPlugins(paths, /*recursive=*/true,
                                                       /*allowAsync=*/false);
        for (const auto& id : identifiers)
            fileQueue.push_back({fmt->getName(), id});
    }

    if (!fileQueue.empty())
        startTimer(20);
    else if (onComplete)
        onComplete(pluginList.getNumTypes());
}

PluginHost::Scanner::~Scanner()
{
    stopTimer();
    if (childActive)
        child.kill();
}

void PluginHost::Scanner::timerCallback()
{
    if (childActive)
    {
        // Check for timeout.
        if ((juce::Time::getCurrentTime() - childStart).inSeconds() > kChildTimeoutSec)
        {
            child.kill();
            finishCurrentChild(/*timedOut=*/true);
            return;
        }

        // Check if the child has finished.
        if (!child.isRunning())
            finishCurrentChild(/*timedOut=*/false);

        return;
    }

    // No active child — start the next one or declare completion.
    if (fileIndex < static_cast<int>(fileQueue.size()))
    {
        startNextChild();
    }
    else
    {
        stopTimer();
        int count = pluginList.getNumTypes();
        auto cb = std::move(onComplete);
        juce::MessageManager::callAsync([cb, count]() mutable {
            if (cb) cb(count);
        });
    }
}

void PluginHost::Scanner::startNextChild()
{
    const auto& entry = fileQueue[fileIndex++];

    // Derive display name for progress reporting (last path component).
    auto displayName = entry.identifier.fromLastOccurrenceOf("/", false, false);
    if (displayName.isEmpty()) displayName = entry.identifier;

    if (onProgress)
        onProgress(displayName, pluginList.getNumTypes());

    // Launch ourselves with --scan-plugin <format> <identifier>.
    // Each element of the StringArray becomes a separate argv entry, so paths
    // containing spaces are handled correctly by the OS.
    auto binaryPath = juce::File::getSpecialLocation(
        juce::File::currentExecutableFile).getFullPathName();

    juce::StringArray args;
    args.add(binaryPath);
    args.add("--scan-plugin");
    args.add(entry.formatName);
    args.add(entry.identifier);

    childActive = child.start(args, juce::ChildProcess::wantStdOut);
    childStart  = juce::Time::getCurrentTime();

    if (!childActive && onProgress)
        onProgress("Failed to launch scanner for: " + displayName,
                   pluginList.getNumTypes());
}

void PluginHost::Scanner::finishCurrentChild(bool timedOut)
{
    childActive = false;

    if (timedOut)
    {
        if (onProgress)
            onProgress("Timeout scanning plugin", pluginList.getNumTypes());
        return;
    }

    // Read all buffered output (child already exited, so this returns immediately).
    const auto output = child.readAllProcessOutput();

    if (output.isNotEmpty())
    {
        if (auto xml = juce::XmlDocument::parse(output))
        {
            for (auto* elem : xml->getChildIterator())
            {
                juce::PluginDescription desc;
                if (desc.loadFromXml(*elem))
                    pluginList.addType(desc);
            }
        }
    }

    // Non-zero exit code means the child crashed — treat it as a failed plugin.
    if (child.getExitCode() != 0 && onProgress)
        onProgress("Plugin crashed during scan", pluginList.getNumTypes());
}

// ── removePlugin / importFile ─────────────────────────────────────────────────

void PluginHost::removePlugin(const juce::PluginDescription& desc)
{
    for (const auto& type : pluginList.getTypes())
    {
        if (type.uniqueId         == desc.uniqueId &&
            type.fileOrIdentifier == desc.fileOrIdentifier)
        {
            pluginList.removeType(type);
            return;
        }
    }
}

int PluginHost::importFile(const juce::File& file)
{
    int found = 0;
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* fmt = formatManager.getFormat(i);
        juce::OwnedArray<juce::PluginDescription> typesFound;
        pluginList.scanAndAddFile(file.getFullPathName(), /*dontRescan=*/false, typesFound, *fmt);
        found += typesFound.size();
    }
    return found;
}

// ── loadPlugin ────────────────────────────────────────────────────────────────

std::unique_ptr<juce::AudioPluginInstance> PluginHost::loadPlugin(
    const juce::PluginDescription& desc,
    double sampleRate, int blockSize,
    juce::String& errorMessage)
{
    return formatManager.createPluginInstance(desc, sampleRate, blockSize, errorMessage);
}

std::unique_ptr<juce::AudioPluginInstance> PluginHost::loadPluginByName(
    const juce::String& name,
    double sampleRate, int blockSize,
    juce::String& errorMessage)
{
    for (const auto& type : pluginList.getTypes())
    {
        if (type.name.containsIgnoreCase(name))
            return loadPlugin(type, sampleRate, blockSize, errorMessage);
    }
    errorMessage = "Plugin not found: " + name;
    return nullptr;
}

// ── Persistence ───────────────────────────────────────────────────────────────

void PluginHost::savePluginList(const juce::File& file) const
{
    if (auto xml = pluginList.createXml())
        xml->writeTo(file);
}

bool PluginHost::loadPluginList(const juce::File& file)
{
    if (!file.existsAsFile()) return false;
    if (auto xml = juce::XmlDocument::parse(file))
    {
        pluginList.recreateFromXml(*xml);
        return true;
    }
    return false;
}

// ── Search paths ──────────────────────────────────────────────────────────────

juce::FileSearchPath PluginHost::getDefaultSearchPaths()
{
    juce::FileSearchPath paths;
    paths.add(juce::File("/Library/Audio/Plug-Ins/VST3"));
    paths.add(juce::File("/Library/Audio/Plug-Ins/VST"));
    paths.add(juce::File("/Library/Audio/Plug-Ins/Components"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/VST3"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/VST"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/Components"));
    return paths;
}
