juce_add_gui_app(MonithorHost
    PRODUCT_NAME            "Monithor Host"
    BUNDLE_ID               "com.monithor.host"
    VERSION                 "1.0.0"
    COMPANY_NAME            "Monithor"
    ICON_BIG                "${CMAKE_SOURCE_DIR}/../assets/icons/mac/icon_512.png"
    ICON_SMALL              "${CMAKE_SOURCE_DIR}/../assets/icons/mac/icon_256.png"
    HARDENED_RUNTIME_ENABLED TRUE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT    "Monithor needs microphone access to capture audio input channels."
)

if(APPLE)
    set_target_properties(MonithorHost PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS
            "${CMAKE_CURRENT_SOURCE_DIR}/Entitlements.plist"
    )
endif()

# ── Source files ──────────────────────────────────────────────────────────────
target_sources(MonithorHost PRIVATE
    Source/Main.cpp
    Source/AudioEngine/AudioEngine.h
    Source/AudioEngine/AudioEngine.cpp
    Source/AudioEngine/ChannelStrip.h
    Source/AudioEngine/ChannelStrip.cpp
    Source/AudioEngine/PluginHost.h
    Source/AudioEngine/PluginHost.cpp
    Source/AudioEngine/PersonalMixEngine.h
    Source/AudioEngine/PersonalMixEngine.cpp
    Source/Streaming/OpusEncoder.h
    Source/Streaming/OpusEncoder.cpp
    Source/Streaming/RTPServer.h
    Source/Streaming/RTPServer.cpp
    Source/Streaming/WebSocketServer.h
    Source/Streaming/WebSocketServer.cpp
    Source/Protocol/Messages.h
    Source/Protocol/ClientSession.h
    Source/Protocol/ClientSession.cpp
    Source/Discovery/BonjourAdvertiser.h
    Source/Discovery/BonjourAdvertiser.cpp
    Source/UI/MainComponent.h
    Source/UI/MainComponent.cpp
    Source/UI/MixerPanel.h
    Source/UI/MixerPanel.cpp
    Source/UI/ChannelStripComponent.h
    Source/UI/ChannelStripComponent.cpp
    Source/UI/PluginChainComponent.h
    Source/UI/PluginChainComponent.cpp
    Source/UI/PluginBrowserWindow.h
    Source/UI/PluginBrowserWindow.cpp
    Source/UI/UIColors.h
    Source/UI/AppIcons.h
    Source/UI/IconTextButton.h
    Source/UI/IconTextButton.cpp
    Source/UI/GhostChannelSlot.h
    Source/UI/GhostChannelSlot.cpp
    Source/UI/PluginManagerWindow.h
    Source/UI/PluginManagerWindow.cpp
    Source/UI/MonithorLookAndFeel.h
    Source/UI/MonithorLookAndFeel.cpp
    Source/Session/SessionManager.h
    Source/Session/SessionManager.cpp
)

if(APPLE)
    target_sources(MonithorHost PRIVATE
        Source/Native/MacAlertSuppressor.h
        Source/Native/MacAlertSuppressor.mm
        Source/Native/MacProcessArgs.h
        Source/Native/MacProcessArgs.mm
    )
endif()

# ── JUCE modules ──────────────────────────────────────────────────────────────
target_compile_definitions(MonithorHost PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:MonithorHost,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:MonithorHost,JUCE_VERSION>"
    # VST2 disabled — requires Steinberg VST2 SDK (not included)
    JUCE_PLUGINHOST_VST=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=1
    JUCE_PLUGINHOST_LADSPA=0
)

target_include_directories(MonithorHost PRIVATE ${OPUS_INCLUDE_DIR})

target_link_libraries(MonithorHost PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    ${OPUS_LIBRARY}
    nlohmann_json::nlohmann_json
    # macOS frameworks for Bonjour / dns_sd
    "-framework CoreAudio"
    "-framework AudioUnit"
    "-framework AudioToolbox"
    "-framework CoreMIDI"
    "-framework Accelerate"
)

# VST2 SDK path (optional — user must provide)
# set(VST2_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/SDKs/VST2")
# target_include_directories(MonithorHost PRIVATE ${VST2_SDK_PATH})
