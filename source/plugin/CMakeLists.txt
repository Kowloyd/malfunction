# MALFUNCTION plugin (JUCE). Formati: macOS AU/VST3/Standalone, Windows i Linux VST3/Standalone.

if(APPLE)
    set(MF_FORMATS AU VST3 Standalone)
else()
    set(MF_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Malfunction
    PRODUCT_NAME              "MALFUNCTION"
    COMPANY_NAME              "Kowloyd"
    BUNDLE_ID                 "com.kowloyd.malfunction"
    PLUGIN_MANUFACTURER_CODE  Kwld
    PLUGIN_CODE               Mlfn
    FORMATS                   ${MF_FORMATS}
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES           Instrument Synth
    AU_MAIN_TYPE              kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD   ${MF_COPY_PLUGIN}
    NEEDS_WEB_BROWSER         ${MF_WEB_GUI}          # Linux: WebKitGTK
    NEEDS_WEBVIEW2            ${MF_WEB_GUI}          # Windows: WebView2 (statički)
    MICROPHONE_PERMISSION_ENABLED FALSE)

# Web GUI ugrađen u plugin (bez servera, bez mreže)
if(MF_WEB_GUI)
    file(GLOB_RECURSE MF_GUI_FILES CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/gui/index.html
        ${PROJECT_SOURCE_DIR}/gui/css/*.css
        ${PROJECT_SOURCE_DIR}/gui/js/*.js)
    juce_add_binary_data(MalfunctionGuiData SOURCES ${MF_GUI_FILES})
    target_link_libraries(Malfunction PRIVATE MalfunctionGuiData)
endif()

target_sources(Malfunction PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    ${PROJECT_SOURCE_DIR}/source/app/ParamLayout.cpp
    ${PROJECT_SOURCE_DIR}/source/app/PresetManager.cpp)

target_include_directories(Malfunction PRIVATE ${PROJECT_SOURCE_DIR}/source)

target_compile_definitions(Malfunction PUBLIC
    MF_WEB_GUI=$<BOOL:${MF_WEB_GUI}>
    JUCE_WEB_BROWSER=$<BOOL:${MF_WEB_GUI}>
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

if(WIN32 AND MF_WEB_GUI)
    # WebView2 (Edge/Chromium) sa statički linkovanim loader-om; bez ovoga JUCE koristi stari IE backend
    target_compile_definitions(Malfunction PUBLIC JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
endif()

target_link_libraries(Malfunction
    PRIVATE
        mf_dsp
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
