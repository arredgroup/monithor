#include "PluginHost.h"

PluginHost::PluginHost()
{
    // Register formats explicitly (addDefaultFormats() removed in JUCE headless builds)
#if JUCE_PLUGINHOST_VST3
    formatManager.addFormat(new juce::VST3PluginFormat());
#endif
#if JUCE_PLUGINHOST_AU
    formatManager.addFormat(new juce::AudioUnitPluginFormat());
#endif
#if JUCE_PLUGINHOST_VST
    formatManager.addFormat(new juce::VSTPluginFormat());
#endif
}

PluginHost::~PluginHost() = default;

void PluginHost::scanForPlugins(ScanCompleteCallback callback)
{
    auto paths = getDefaultSearchPaths();

    // PluginDirectoryScanner scans one format at a time in modern JUCE
    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto& format = *formatManager.getFormat(i);
        juce::PluginDirectoryScanner scanner(pluginList,
                                              format,
                                              paths,
                                              true,          // recursive
                                              juce::File(),  // dead-mans-pedal (unused)
                                              false);        // async instantiation
        juce::String pluginBeingScanned;
        while (scanner.scanNextFile(true, pluginBeingScanned)) {}
    }

    if (callback)
        callback(pluginList.getNumTypes());
}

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
    // getTypes() returns Array<PluginDescription> (values, not pointers)
    for (const auto& type : pluginList.getTypes())
    {
        if (type.name.containsIgnoreCase(name))
            return loadPlugin(type, sampleRate, blockSize, errorMessage);
    }
    errorMessage = "Plugin not found: " + name;
    return nullptr;
}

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
