#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../AudioEngine/PluginHost.h"
#include "IconTextButton.h"
#include "AppIcons.h"

// Full-featured plugin manager: scan, import, remove, rescan, filter, sort.
// Singleton: only one instance at a time. Calling show() again brings it to front.
class PluginManagerWindow : public juce::DocumentWindow
{
public:
    static void show(PluginHost& host, const juce::File& cacheFile);

private:
    PluginManagerWindow(PluginHost& host, const juce::File& cacheFile);
    void closeButtonPressed() override;

    static PluginManagerWindow* instance;

    //─────────────────────────────────────────────────────────────────────────
    struct ContentComponent : public juce::Component,
                              public juce::ListBoxModel,
                              private juce::TextEditor::Listener
    {
        ContentComponent(PluginHost& host, const juce::File& cacheFile);
        ~ContentComponent() override;

        // juce::Component
        void resized() override;
        void paint(juce::Graphics&) override;
        void paintOverChildren(juce::Graphics&) override;

        // juce::ListBoxModel
        int  getNumRows() override;
        void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
        void selectedRowsChanged(int lastRowSelected) override;
        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;

        // juce::TextEditor::Listener
        void textEditorTextChanged(juce::TextEditor&) override;

        void rebuildFilteredList();
        void startScanAll();
        void doImportFile();
        void rescanSelected();
        void removeSelected();

    private:
        PluginHost& pluginHost;
        juce::File  cacheFile;

        // alive flag — set to false in destructor so in-flight scan callbacks
        // that capture a weak_ptr know not to touch 'this'.
        std::shared_ptr<bool>   alive { std::make_shared<bool>(true) };

        juce::ListBox         pluginList;
        IconTextButton        scanAllButton { "Scan All", AppIcons::kScan };
        IconTextButton        importButton  { "Import…",  AppIcons::kLoad };
        IconTextButton        rescanButton  { "Rescan",   AppIcons::kScan };
        IconTextButton        removeButton  { "Remove",   AppIcons::kClose };
        juce::TextEditor      searchBox;
        juce::ComboBox        formatFilter;
        juce::Label           statusLabel;
        double                scanProgress  = -1.0;
        juce::ProgressBar     progressBar   { scanProgress };

        juce::Array<juce::PluginDescription> filtered;
        bool scanning = false;

        const juce::PluginDescription* selectedDesc() const;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContentComponent)
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginManagerWindow)
};
