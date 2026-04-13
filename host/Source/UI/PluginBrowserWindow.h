#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../AudioEngine/ChannelStrip.h"
#include "../AudioEngine/PluginHost.h"
#include "IconTextButton.h"
#include "AppIcons.h"

// Modal window for browsing and loading plugins into a ChannelStrip.
class PluginBrowserWindow : public juce::DocumentWindow,
                             private juce::ListBoxModel,
                             private juce::TextEditor::Listener
{
public:
    // Opens the browser window. Caller does not own the window (it deletes itself on close).
    static void show(ChannelStrip& strip, PluginHost& host,
                     double sampleRate, int blockSize);

private:
    PluginBrowserWindow(ChannelStrip& strip, PluginHost& host,
                        double sampleRate, int blockSize);

    void closeButtonPressed() override;
    void buildFilteredList();

    // ListBoxModel
    int  getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;

    // TextEditor::Listener
    void textEditorTextChanged(juce::TextEditor&) override { buildFilteredList(); }

    void loadSelected();

    //──────────────────────────────────────────────────────────────────────────
    struct ContentComponent : public juce::Component
    {
        juce::TextEditor    searchBox;
        juce::ComboBox      formatFilter;
        juce::ListBox       pluginList;
        IconTextButton      loadButton { "Load", AppIcons::kPlay };
        juce::Label         statusLabel;
        juce::String        emptyHint;  // set by owner when list is empty

        ContentComponent();
        void resized() override;
        void paintOverChildren(juce::Graphics&) override;
    };

    ChannelStrip& channelStrip;
    PluginHost&   pluginHost;
    double        sampleRate;
    int           blockSize;

    ContentComponent* content;  // owned by DocumentWindow

    juce::Array<juce::PluginDescription> filteredPlugins;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginBrowserWindow)
};
