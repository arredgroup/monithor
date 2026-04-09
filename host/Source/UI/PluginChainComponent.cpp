#include "PluginChainComponent.h"

static constexpr int kRowHeight = 22;

PluginChainComponent::PluginChainComponent(ChannelStrip& strip)
    : channelStrip(strip)
{
    listBox.setModel(this);
    listBox.setRowHeight(kRowHeight);
    listBox.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff1e1e2e));
    listBox.setColour(juce::ListBox::outlineColourId,    juce::Colours::transparentBlack);
    addAndMakeVisible(listBox);
}

void PluginChainComponent::refresh()
{
    listBox.updateContent();
    resized();
    repaint();
}

void PluginChainComponent::resized()
{
    listBox.setBounds(getLocalBounds());
}

int PluginChainComponent::getNumRows()
{
    return channelStrip.getNumPlugins();
}

void PluginChainComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int w, int h, bool selected)
{
    if (selected)
        g.fillAll(juce::Colour(0xff45475a));

    auto* plugin = channelStrip.getPlugin(row);
    if (!plugin) return;

    // Plugin name
    g.setColour(juce::Colours::white);
    g.setFont(10.5f);
    g.drawText(plugin->getName(), 4, 0, w - 22, h, juce::Justification::centredLeft, true);

    // Remove (×) button area
    g.setColour(juce::Colours::white.withAlpha(0.4f));
    g.setFont(11.0f);
    g.drawText(juce::CharPointer_UTF8("\xc3\x97"), w - 20, 0, 18, h,
               juce::Justification::centred);
}

void PluginChainComponent::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    int w = listBox.getWidth();
    // Click in the last 20px = remove button
    if (e.x >= w - 20)
        removePlugin(row);
    else
        openPluginEditor(row);
}

void PluginChainComponent::openPluginEditor(int index)
{
    auto* plugin = channelStrip.getPlugin(index);
    if (!plugin) return;

    // Bring existing window to front if already open
    for (auto* win : editorWindows)
    {
        if (win->getName() == plugin->getName())
        {
            win->toFront(true);
            return;
        }
    }

    if (!plugin->hasEditor()) return;

    auto* editor = plugin->createEditor();
    auto* window = new juce::DocumentWindow(
        plugin->getName(),
        juce::Colour(0xff313244),
        juce::DocumentWindow::closeButton);

    window->setContentOwned(editor, true);
    window->setResizable(true, false);
    window->setVisible(true);
    window->centreWithSize(editor->getWidth(), editor->getHeight());

    // When the window is closed, remove it from our list
    window->onCloseButton = [this, window]() {
        editorWindows.removeObject(window, true);
    };

    editorWindows.add(window);
}

void PluginChainComponent::removePlugin(int index)
{
    channelStrip.removePlugin(index);
    refresh();
}

int PluginChainComponent::getPreferredHeight() const
{
    return std::max(kRowHeight, channelStrip.getNumPlugins() * kRowHeight);
}
