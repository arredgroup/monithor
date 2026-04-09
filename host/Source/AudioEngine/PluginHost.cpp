#include "PluginHost.h"

PluginHost::PluginHost()
{
    formatManager.addDefaultFormats();
}

PluginHost::~PluginHost() = default;

void PluginHost::scanForPlugins(ScanCompleteCallback callback)
{
    juce::PluginDirectoryScanner scanner(pluginList, formatManager,
                                         getDefaultSearchPaths(),
                                         true,   // recursive
                                         juce::File());
    juce::String pluginName;
    while (scanner.scanNextFile(true, pluginName)) {}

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
    for (auto* type : pluginList.getTypes())
    {
        if (type->name.containsIgnoreCase(name))
            return loadPlugin(*type, sampleRate, blockSize, errorMessage);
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
    // Standard macOS plugin locations
    paths.add(juce::File("/Library/Audio/Plug-Ins/VST3"));
    paths.add(juce::File("/Library/Audio/Plug-Ins/VST"));
    paths.add(juce::File("/Library/Audio/Plug-Ins/Components"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/VST3"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/VST"));
    paths.add(juce::File("~/Library/Audio/Plug-Ins/Components"));
    return paths;
}
