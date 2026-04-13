#include "PluginChainComponent.h"
#include "UIColors.h"

static constexpr int kRowHeight = 18;

PluginChainComponent::PluginChainComponent(ChannelStrip& strip)
    : channelStrip(strip)
{
    listBox.setModel(this);
    listBox.setRowHeight(kRowHeight);
    listBox.setColour(juce::ListBox::backgroundColourId, Colors::Background);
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
    return std::max(5, channelStrip.getNumPlugins());
}

void PluginChainComponent::paintListBoxItem(int row, juce::Graphics& g,
                                             int w, int h, bool selected)
{
    bool isLoaded = (row < channelStrip.getNumPlugins());

    // Row background
    if (selected && isLoaded)
        g.fillAll(Colors::SurfaceHigh);
    else if (isLoaded)
        g.fillAll(Colors::Surface.brighter(0.05f));
    else
        g.fillAll(Colors::Background);

    // Left accent bar (3px)
    g.setColour(isLoaded ? Colors::AccentGreen : Colors::Border);
    g.fillRect(0, 1, 3, h - 2);

    if (isLoaded)
    {
        auto* plugin = channelStrip.getPlugin(row);
        if (!plugin) return;

        g.setColour(Colors::TextPrimary);
        g.setFont(10.0f);
        g.drawText(plugin->getName(), 6, 0, w - 22, h,
                   juce::Justification::centredLeft, true);

        // Remove (×) button
        g.setColour(Colors::TextDim);
        g.setFont(10.0f);
        g.drawText(juce::CharPointer_UTF8("\xc3\x97"), w - 18, 0, 16, h,
                   juce::Justification::centred);
    }
    else
    {
        // Empty insert slot
        g.setColour(Colors::TextFaint);
        g.setFont(8.0f);
        g.drawText("- - -", 6, 0, w - 8, h, juce::Justification::centredLeft);
    }

    // Bottom separator
    g.setColour(Colors::Background);
    g.drawHorizontalLine(h - 1, 0.0f, (float)w);
}

void PluginChainComponent::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    if (row >= channelStrip.getNumPlugins()) return;  // empty slot — no action

    int w = listBox.getWidth();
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
    auto* window = new EditorWindow(plugin->getName(), Colors::Surface);

    window->setContentOwned(editor, true);
    window->setResizable(true, false);
    window->setVisible(true);
    window->centreWithSize(editor->getWidth(), editor->getHeight());

    // When the window is closed, remove it from our list
    window->onClose = [this, window]() {
        editorWindows.removeObject(window, true);
    };

    editorWindows.add(window);
}

void PluginChainComponent::removePlugin(int index)
{
    // Close any editor window that belongs to this plugin BEFORE the plugin
    // instance is destroyed.  AudioProcessorEditor holds a AudioProcessor&
    // reference; if the plugin is destroyed first that reference dangles.
    auto* plugin = channelStrip.getPlugin(index);
    for (int i = editorWindows.size() - 1; i >= 0; --i)
    {
        if (auto* ed = dynamic_cast<juce::AudioProcessorEditor*>(
                editorWindows[i]->getContentComponent()))
        {
            if (&ed->processor == plugin)
            {
                editorWindows[i]->setVisible(false); // unhook NSViews before deletion
                editorWindows.remove(i, true);
                break;
            }
        }
    }

    channelStrip.removePlugin(index);
    refresh();
}

int PluginChainComponent::getPreferredHeight() const
{
    return std::max(5 * kRowHeight, channelStrip.getNumPlugins() * kRowHeight);
}
