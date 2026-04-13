#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/ChannelStrip.h"

// Shows the list of plugins loaded in one ChannelStrip.
// Clicking a plugin opens its native editor.
// Each row has a remove (×) button.
class PluginChainComponent : public juce::Component,
                              public juce::ListBoxModel
{
public:
    explicit PluginChainComponent(ChannelStrip& strip);

    void refresh();  // call after adding/removing plugins

    // juce::Component
    void resized() override;

    // juce::ListBoxModel
    int  getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;

    // Fixed height hint for the parent to use
    int getPreferredHeight() const;

private:
    // DocumentWindow subclass that notifies us when closed
    struct EditorWindow : public juce::DocumentWindow
    {
        std::function<void()> onClose;
        EditorWindow(const juce::String& name, juce::Colour bg)
            : juce::DocumentWindow(name, bg, juce::DocumentWindow::closeButton) {}
        void closeButtonPressed() override { if (onClose) onClose(); }
    };

    ChannelStrip& channelStrip;
    juce::ListBox listBox;

    // Plugin editor windows (kept alive)
    juce::OwnedArray<EditorWindow> editorWindows;

    void openPluginEditor(int index);
    void removePlugin(int index);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginChainComponent)
};
