#include "PluginBrowserWindow.h"

//──────────────────────────────────────────── ContentComponent ────────────────

PluginBrowserWindow::ContentComponent::ContentComponent()
{
    searchBox.setTextToShowWhenEmpty("Search plugins...", juce::Colours::white.withAlpha(0.3f));
    searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff313244));
    searchBox.setColour(juce::TextEditor::textColourId, juce::Colours::white);
    addAndMakeVisible(searchBox);

    formatFilter.addItem("All", 1);
    formatFilter.addItem("VST3",  2);
    formatFilter.addItem("AU",    3);
    formatFilter.addItem("VST",   4);
    formatFilter.setSelectedId(1);
    addAndMakeVisible(formatFilter);

    pluginList.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff1e1e2e));
    addAndMakeVisible(pluginList);

    loadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff89dceb));
    loadButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(loadButton);

    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.54f));
    statusLabel.setFont(11.0f);
    addAndMakeVisible(statusLabel);
}

void PluginBrowserWindow::ContentComponent::resized()
{
    auto area = getLocalBounds().reduced(8);
    auto topRow = area.removeFromTop(28);
    formatFilter.setBounds(topRow.removeFromRight(100));
    topRow.removeFromRight(6);
    searchBox.setBounds(topRow);

    area.removeFromTop(6);
    auto bottom = area.removeFromBottom(36);
    statusLabel.setBounds(bottom.removeFromLeft(bottom.getWidth() - 100));
    loadButton.setBounds(bottom.removeFromRight(90).reduced(0, 4));

    area.removeFromBottom(4);
    pluginList.setBounds(area);
}

void PluginBrowserWindow::ContentComponent::paintOverChildren(juce::Graphics& g)
{
    if (emptyHint.isEmpty()) return;

    auto area = pluginList.getBounds();
    g.setColour(juce::Colour(0xff1e1e2e));
    g.fillRect(area);

    g.setColour(juce::Colours::white.withAlpha(0.35f));
    g.setFont(juce::Font(12.0f));
    g.drawText(emptyHint, area, juce::Justification::centred, true);
}

//──────────────────────────────────────────── PluginBrowserWindow ─────────────

void PluginBrowserWindow::show(ChannelStrip& strip, PluginHost& host,
                                double sr, int bs)
{
    // Window deletes itself on close
    auto* w = new PluginBrowserWindow(strip, host, sr, bs);
    w->setVisible(true);
    w->centreWithSize(500, 480);
}

PluginBrowserWindow::PluginBrowserWindow(ChannelStrip& strip, PluginHost& host,
                                          double sr, int bs)
    : juce::DocumentWindow("Plugins — " + juce::String(strip.getName()),
                            juce::Colour(0xff181825),
                            juce::DocumentWindow::closeButton),
      channelStrip(strip), pluginHost(host), sampleRate(sr), blockSize(bs)
{
    auto* c = new ContentComponent();
    content = c;
    setContentOwned(c, true);
    setResizable(true, false);
    setUsingNativeTitleBar(false);

    c->searchBox.addListener(this);
    c->formatFilter.onChange = [this] { buildFilteredList(); };
    c->loadButton.onClick    = [this] { loadSelected(); };
    c->pluginList.setModel(this);
    c->pluginList.setRowHeight(20);

    buildFilteredList();
}

void PluginBrowserWindow::closeButtonPressed()
{
    setVisible(false);
    juce::MessageManager::callAsync([this] { delete this; });
}

void PluginBrowserWindow::buildFilteredList()
{
    filteredPlugins.clear();
    juce::String search = content->searchBox.getText().toLowerCase();
    int formatId = content->formatFilter.getSelectedId();

    for (const auto& desc : pluginHost.getPluginList().getTypes())
    {
        bool matchFormat = (formatId == 1) ||
                           (formatId == 2 && desc.pluginFormatName == "VST3") ||
                           (formatId == 3 && desc.pluginFormatName == "AudioUnit") ||
                           (formatId == 4 && desc.pluginFormatName == "VST");

        bool matchSearch = search.isEmpty() ||
                           desc.name.toLowerCase().contains(search) ||
                           desc.manufacturerName.toLowerCase().contains(search);

        if (matchFormat && matchSearch)
            filteredPlugins.add(desc);
    }

    content->pluginList.updateContent();
    content->pluginList.repaint();

    if (filteredPlugins.isEmpty() && pluginHost.getPluginList().getNumTypes() == 0)
    {
        content->emptyHint = "No plugins found\nUse the Plugins button in the toolbar to scan your system";
        content->statusLabel.setText("No plugins \xe2\x80\x94 scan first",
                                     juce::dontSendNotification);
    }
    else
    {
        content->emptyHint.clear();
        content->statusLabel.setText(juce::String(filteredPlugins.size()) + " plugins",
                                     juce::dontSendNotification);
    }
    content->repaint();
}

int PluginBrowserWindow::getNumRows()
{
    return filteredPlugins.size();
}

void PluginBrowserWindow::paintListBoxItem(int row, juce::Graphics& g,
                                            int w, int h, bool selected)
{
    if (selected)
        g.fillAll(juce::Colour(0xff45475a));

    if (row >= filteredPlugins.size()) return;
    const auto& desc = filteredPlugins.getReference(row);

    // Format badge
    juce::Colour badgeColor = (desc.pluginFormatName == "VST3") ? juce::Colour(0xff89dceb)
                            : (desc.pluginFormatName == "AudioUnit") ? juce::Colour(0xffa6e3a1)
                            : juce::Colour(0xfffab387);
    g.setColour(badgeColor.withAlpha(0.2f));
    g.fillRoundedRectangle(4.0f, 3.0f, 38.0f, h - 6.0f, 3.0f);
    g.setColour(badgeColor);
    g.setFont(9.0f);
    juce::String fmt = (desc.pluginFormatName == "AudioUnit") ? "AU" : desc.pluginFormatName;
    g.drawText(fmt, 4, 0, 38, h, juce::Justification::centred);

    // Name + manufacturer
    g.setColour(juce::Colours::white);
    g.setFont(12.0f);
    g.drawText(desc.name, 48, 0, w - 100, h, juce::Justification::centredLeft);
    g.setColour(juce::Colours::white.withAlpha(0.54f));
    g.setFont(10.0f);
    g.drawText(desc.manufacturerName, w - 120, 0, 116, h, juce::Justification::centredRight);
}

void PluginBrowserWindow::listBoxItemDoubleClicked(int, const juce::MouseEvent&)
{
    loadSelected();
}

void PluginBrowserWindow::loadSelected()
{
    int sel = content->pluginList.getSelectedRow();
    if (sel < 0 || sel >= filteredPlugins.size()) return;

    const auto& desc = filteredPlugins.getReference(sel);
    content->statusLabel.setText("Loading " + desc.name + "...", juce::dontSendNotification);
    content->loadButton.setEnabled(false);

    juce::String err;
    std::unique_ptr<juce::AudioPluginInstance> plugin;

    // Wrap in try/catch: some plugins throw exceptions (or trigger NSAlerts)
    // during createPluginInstance(). Without this, an uncaught exception leaves
    // the window unresponsive and the close button stops working.
    try
    {
        plugin = pluginHost.loadPlugin(desc, sampleRate, blockSize, err);
    }
    catch (const std::exception& e)
    {
        err = juce::String(e.what());
    }
    catch (...)
    {
        err = "Unknown exception while loading plugin";
    }

    if (plugin)
    {
        channelStrip.addPlugin(std::move(plugin));
        // Remove from the AppKit window/view hierarchy synchronously so that
        // _windowChangedKeyState / _handleDeactivateEvent fire while C++ objects
        // are still alive.  The C++ deletion is deferred so loadSelected() can
        // return before 'this' is gone.
        setVisible(false);
        juce::MessageManager::callAsync([this] { delete this; });
    }
    else
    {
        // Keep window open so the user can choose a different plugin or close manually.
        content->loadButton.setEnabled(true);
        content->statusLabel.setText("Error: " + err, juce::dontSendNotification);
    }
}
