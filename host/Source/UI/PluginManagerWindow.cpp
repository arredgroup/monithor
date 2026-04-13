#include "PluginManagerWindow.h"
#include "UIColors.h"
#include <algorithm>

PluginManagerWindow* PluginManagerWindow::instance = nullptr;

//──────────────────────────────────────────────────────────────────────────────
// PluginManagerWindow
//──────────────────────────────────────────────────────────────────────────────

void PluginManagerWindow::show(PluginHost& host, const juce::File& cacheFile)
{
    if (instance != nullptr)
    {
        instance->toFront(true);
        return;
    }
    instance = new PluginManagerWindow(host, cacheFile);
    instance->setVisible(true);
    instance->centreWithSize(860, 540);
}

PluginManagerWindow::PluginManagerWindow(PluginHost& host, const juce::File& cacheFile)
    : juce::DocumentWindow("Plugin Manager",
                            juce::Colour(0xff181825),
                            juce::DocumentWindow::closeButton)
{
    auto* c = new ContentComponent(host, cacheFile);
    setContentOwned(c, true);
    setResizable(true, false);
    setUsingNativeTitleBar(false);
}

void PluginManagerWindow::closeButtonPressed()
{
    setVisible(false);
    juce::MessageManager::callAsync([] {
        delete instance;
        instance = nullptr;
    });
}

//──────────────────────────────────────────────────────────────────────────────
// ContentComponent
//──────────────────────────────────────────────────────────────────────────────

PluginManagerWindow::ContentComponent::ContentComponent(PluginHost& host, const juce::File& cache)
    : pluginHost(host), cacheFile(cache)
{
    // ── Plugin list ──────────────────────────────────────────────────────────
    pluginList.setModel(this);
    pluginList.setRowHeight(22);
    pluginList.setColour(juce::ListBox::backgroundColourId, Colors::Background);
    pluginList.setColour(juce::ListBox::outlineColourId,    Colors::Border);
    pluginList.setOutlineThickness(1);
    addAndMakeVisible(pluginList);

    // ── Toolbar buttons ──────────────────────────────────────────────────────
    scanAllButton.setColour(juce::TextButton::textColourOffId, Colors::AccentBlue);
    scanAllButton.onClick = [this] { startScanAll(); };
    addAndMakeVisible(scanAllButton);

    importButton.setColour(juce::TextButton::textColourOffId, Colors::AccentBlue);
    importButton.onClick = [this] { doImportFile(); };
    addAndMakeVisible(importButton);

    rescanButton.setColour(juce::TextButton::textColourOffId, Colors::TextDim);
    rescanButton.setEnabled(false);
    rescanButton.onClick = [this] { rescanSelected(); };
    addAndMakeVisible(rescanButton);

    removeButton.setColour(juce::TextButton::textColourOffId, Colors::AccentRed);
    removeButton.setEnabled(false);
    removeButton.onClick = [this] { removeSelected(); };
    addAndMakeVisible(removeButton);

    // ── Search + format filter ───────────────────────────────────────────────
    searchBox.setTextToShowWhenEmpty("Search...", juce::Colours::white.withAlpha(0.3f));
    searchBox.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff313244));
    searchBox.setColour(juce::TextEditor::textColourId,       juce::Colours::white);
    searchBox.addListener(this);
    addAndMakeVisible(searchBox);

    formatFilter.addItem("All",  1);
    formatFilter.addItem("VST3", 2);
    formatFilter.addItem("AU",   3);
    formatFilter.addItem("VST",  4);
    formatFilter.setSelectedId(1);
    formatFilter.onChange = [this] { rebuildFilteredList(); };
    addAndMakeVisible(formatFilter);

    // ── Status bar ───────────────────────────────────────────────────────────
    statusLabel.setColour(juce::Label::textColourId, Colors::TextDim);
    addAndMakeVisible(statusLabel);

    progressBar.setColour(juce::ProgressBar::backgroundColourId, Colors::SurfaceHigh);
    progressBar.setColour(juce::ProgressBar::foregroundColourId,  Colors::AccentBlue);
    progressBar.setVisible(false);
    addAndMakeVisible(progressBar);

    rebuildFilteredList();
}

PluginManagerWindow::ContentComponent::~ContentComponent()
{
    *alive = false;
}

// ── ListBoxModel ──────────────────────────────────────────────────────────────

int PluginManagerWindow::ContentComponent::getNumRows()
{
    return filtered.size();
}

void PluginManagerWindow::ContentComponent::paintListBoxItem(
    int row, juce::Graphics& g, int w, int h, bool selected)
{
    // Row background
    if (selected)
        g.fillAll(juce::Colour(0xff45475a));

    if (row < 0 || row >= filtered.size()) return;
    const auto& desc = filtered.getReference(row);

    // Column layout (proportional to total width):
    //   Format  8%   | Name 35%  | Manufacturer 25% | Version 10% | Path rest
    int fmtW  = w * 8  / 100;
    int nameW = w * 35 / 100;
    int mfrW  = w * 25 / 100;
    int verW  = w * 10 / 100;
    int pathW = w - fmtW - nameW - mfrW - verW;

    int x = 0;

    // Format badge
    {
        juce::Colour badge = (desc.pluginFormatName == "VST3")      ? juce::Colour(0xff89dceb)
                           : (desc.pluginFormatName == "AudioUnit") ? juce::Colour(0xffa6e3a1)
                                                                    : juce::Colour(0xfffab387);
        juce::String fmt = (desc.pluginFormatName == "AudioUnit") ? "AU" : desc.pluginFormatName;
        float bx = (float)x + 4.0f;
        float by = 3.0f;
        float bw = (float)fmtW - 8.0f;
        float bh = (float)h - 6.0f;
        g.setColour(badge.withAlpha(0.2f));
        g.fillRoundedRectangle(bx, by, bw, bh, 3.0f);
        g.setColour(badge);
        g.setFont(juce::Font(9.0f));
        g.drawText(fmt, x, 0, fmtW, h, juce::Justification::centred);
    }
    x += fmtW;

    // Name
    g.setColour(Colors::TextPrimary);
    g.setFont(juce::Font(12.0f));
    g.drawText(desc.name, x + 4, 0, nameW - 8, h, juce::Justification::centredLeft, true);
    x += nameW;

    // Manufacturer
    g.setColour(Colors::TextDim);
    g.setFont(juce::Font(11.0f));
    g.drawText(desc.manufacturerName, x + 4, 0, mfrW - 8, h, juce::Justification::centredLeft, true);
    x += mfrW;

    // Version
    g.setColour(Colors::TextDim);
    g.setFont(juce::Font(10.0f));
    g.drawText(desc.version, x + 4, 0, verW - 8, h, juce::Justification::centredLeft, true);
    x += verW;

    // Path (last two components)
    {
        g.setColour(Colors::TextFaint);
        g.setFont(juce::Font(9.0f));
        auto parts = juce::StringArray::fromTokens(desc.fileOrIdentifier, "/", "");
        juce::String display = parts.size() >= 2
            ? ".../" + parts[parts.size() - 2] + "/" + parts[parts.size() - 1]
            : desc.fileOrIdentifier;
        g.drawText(display, x + 4, 0, pathW - 8, h, juce::Justification::centredLeft, true);
    }

    // Bottom separator
    g.setColour(Colors::Border.withAlpha(0.4f));
    g.drawHorizontalLine(h - 1, 0.0f, (float)w);
}

void PluginManagerWindow::ContentComponent::selectedRowsChanged(int /*lastRow*/)
{
    bool sel = pluginList.getSelectedRow() >= 0;
    rescanButton.setEnabled(sel);
    removeButton.setEnabled(sel);
}

void PluginManagerWindow::ContentComponent::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < filtered.size())
        statusLabel.setText(filtered.getReference(row).fileOrIdentifier,
                            juce::dontSendNotification);
}

void PluginManagerWindow::ContentComponent::textEditorTextChanged(juce::TextEditor&)
{
    rebuildFilteredList();
}

// ── Actions ───────────────────────────────────────────────────────────────────

void PluginManagerWindow::ContentComponent::startScanAll()
{
    scanning = true;
    scanProgress = 0.0;
    progressBar.setVisible(true);
    scanAllButton.setEnabled(false);
    importButton.setEnabled(false);
    statusLabel.setText("Starting scan...", juce::dontSendNotification);

    std::weak_ptr<bool> weakAlive = alive;

    pluginHost.scanForPlugins(
        [this, weakAlive](int n) {
            if (auto a = weakAlive.lock(); !a || !*a) return;
            pluginHost.savePluginList(cacheFile);
            scanning      = false;
            scanProgress  = -1.0;
            progressBar.setVisible(false);
            scanAllButton.setEnabled(true);
            importButton.setEnabled(true);
            rebuildFilteredList();
            statusLabel.setText(juce::String(n) + " plugins found",
                                juce::dontSendNotification);
        },
        [this, weakAlive](const juce::String& name, int n) {
            if (auto a = weakAlive.lock(); !a || !*a) return;
            statusLabel.setText("Scanning... " + name + " (" + juce::String(n) + ")",
                                juce::dontSendNotification);
        });
}

void PluginManagerWindow::ContentComponent::doImportFile()
{
    auto chooser = std::make_shared<juce::FileChooser>(
        "Import Plugin File",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.vst3;*.component;*.vst");

    std::weak_ptr<bool> weakAlive = alive;

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser, weakAlive](const juce::FileChooser& fc)
        {
            if (auto a = weakAlive.lock(); !a || !*a) return;
            auto file = fc.getResult();
            if (file == juce::File{}) return;

            int n = pluginHost.importFile(file);
            if (n > 0)
            {
                pluginHost.savePluginList(cacheFile);
                rebuildFilteredList();
                statusLabel.setText(juce::String(n) + " plugin(s) imported from "
                                    + file.getFileName(),
                                    juce::dontSendNotification);
            }
            else
            {
                statusLabel.setText("No plugins found in: " + file.getFileName(),
                                    juce::dontSendNotification);
            }
        });
}

void PluginManagerWindow::ContentComponent::rescanSelected()
{
    auto* desc = selectedDesc();
    if (!desc) return;

    pluginHost.removePlugin(*desc);
    int n = pluginHost.importFile(juce::File(desc->fileOrIdentifier));
    pluginHost.savePluginList(cacheFile);
    rebuildFilteredList();
    statusLabel.setText(n > 0 ? "Rescanned: " + desc->name
                               : "No plugins found during rescan",
                        juce::dontSendNotification);
}

void PluginManagerWindow::ContentComponent::removeSelected()
{
    auto* desc = selectedDesc();
    if (!desc) return;

    juce::String name = desc->name;
    pluginHost.removePlugin(*desc);
    pluginHost.savePluginList(cacheFile);
    rebuildFilteredList();
    statusLabel.setText("Removed: " + name, juce::dontSendNotification);
}

// ── Helpers ───────────────────────────────────────────────────────────────────

const juce::PluginDescription* PluginManagerWindow::ContentComponent::selectedDesc() const
{
    int row = pluginList.getSelectedRow();
    if (row >= 0 && row < filtered.size())
        return &filtered.getReference(row);
    return nullptr;
}

void PluginManagerWindow::ContentComponent::rebuildFilteredList()
{
    // Preserve selection
    int selectedId = -1;
    if (auto* d = selectedDesc()) selectedId = d->uniqueId;

    filtered.clear();
    juce::String search   = searchBox.getText().toLowerCase();
    int          formatId = formatFilter.getSelectedId();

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
            filtered.add(desc);
    }

    // Sort by name ascending
    std::sort(filtered.begin(), filtered.end(),
              [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
                  return a.name.compareIgnoreCase(b.name) < 0;
              });

    pluginList.updateContent();
    pluginList.repaint();
    repaint();  // refresh empty-state overlay

    // Restore selection
    if (selectedId >= 0)
    {
        for (int i = 0; i < filtered.size(); ++i)
        {
            if (filtered.getReference(i).uniqueId == selectedId)
            {
                pluginList.selectRow(i);
                break;
            }
        }
    }

    if (!scanning)
    {
        if (filtered.isEmpty() && pluginHost.getPluginList().getNumTypes() == 0)
            statusLabel.setText("No plugins found \xe2\x80\x94 click Scan All to scan your system",
                                juce::dontSendNotification);
        else if (filtered.isEmpty())
            statusLabel.setText("No plugins match the current filter",
                                juce::dontSendNotification);
        else
            statusLabel.setText(juce::String(filtered.size()) + " plugins",
                                juce::dontSendNotification);
    }
}

// ── Layout ────────────────────────────────────────────────────────────────────

void PluginManagerWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(Colors::Background);

    // Separator below toolbar
    g.setColour(Colors::Border);
    g.drawHorizontalLine(42, 0.0f, (float)getWidth());

    // Column header strip
    auto headerArea = juce::Rectangle<int>(0, 43, getWidth(), 20);
    g.setColour(Colors::Surface);
    g.fillRect(headerArea);

    // Column header labels (same proportions as paintListBoxItem)
    int tw   = getWidth();
    int fmtW = tw * 8  / 100;
    int nameW= tw * 35 / 100;
    int mfrW = tw * 25 / 100;
    int verW = tw * 10 / 100;

    g.setColour(Colors::TextDim);
    g.setFont(juce::Font(9.0f));
    int hx = 0;
    g.drawText("FMT",          hx + 4, 43, fmtW  - 8, 20, juce::Justification::centredLeft); hx += fmtW;
    g.drawText("Name",         hx + 4, 43, nameW - 8, 20, juce::Justification::centredLeft); hx += nameW;
    g.drawText("Manufacturer", hx + 4, 43, mfrW  - 8, 20, juce::Justification::centredLeft); hx += mfrW;
    g.drawText("Version",      hx + 4, 43, verW  - 8, 20, juce::Justification::centredLeft); hx += verW;
    g.drawText("Path",         hx + 4, 43, tw - hx - 8, 20, juce::Justification::centredLeft);

    // Separator above status bar
    g.setColour(Colors::Border);
    g.drawHorizontalLine(getHeight() - 32, 0.0f, (float)getWidth());
}

void PluginManagerWindow::ContentComponent::paintOverChildren(juce::Graphics& g)
{
    if (filtered.isEmpty() && !scanning)
    {
        auto tableArea = pluginList.getBounds();
        g.setColour(Colors::Background.withAlpha(0.9f));
        g.fillRect(tableArea);

        g.setColour(Colors::TextDim);
        g.setFont(juce::Font(13.0f));
        auto upper = tableArea.withTrimmedBottom(tableArea.getHeight() / 2);
        g.drawText("No plugins found", upper, juce::Justification::centredBottom, false);

        g.setColour(Colors::TextFaint);
        g.setFont(juce::Font(11.0f));
        auto lower = tableArea.withTrimmedTop(tableArea.getHeight() / 2).reduced(20, 0);
        g.drawText("Click \"Scan All\" to scan your system for VST3 and Audio Unit plugins",
                   lower, juce::Justification::centredTop, true);
    }
}

void PluginManagerWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();

    // ── Status bar (bottom 32px) ─────────────────────────────────────────────
    auto statusBar = area.removeFromBottom(32).reduced(6, 4);
    progressBar.setBounds(statusBar.removeFromRight(180).reduced(0, 2));
    statusBar.removeFromRight(8);
    statusLabel.setBounds(statusBar);

    // ── Toolbar (top 42px) ────────────────────────────────────────────────────
    auto toolbar = area.removeFromTop(42).reduced(6, 6);

    scanAllButton.setBounds(toolbar.removeFromLeft(82));
    toolbar.removeFromLeft(4);
    importButton.setBounds(toolbar.removeFromLeft(82));
    toolbar.removeFromLeft(4);
    rescanButton.setBounds(toolbar.removeFromLeft(82));
    toolbar.removeFromLeft(4);
    removeButton.setBounds(toolbar.removeFromLeft(82));

    formatFilter.setBounds(toolbar.removeFromRight(100));
    toolbar.removeFromRight(4);
    searchBox.setBounds(toolbar.removeFromRight(200));

    // ── Column header strip (20px) ───────────────────────────────────────────
    area.removeFromTop(20);

    // ── List (remaining) ──────────────────────────────────────────────────────
    pluginList.setBounds(area);
}
