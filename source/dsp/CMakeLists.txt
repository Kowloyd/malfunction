# mf_dsp — platformski nezavisna DSP biblioteka. NE smije zavisiti od JUCE-a.

add_library(mf_dsp STATIC
    voice/VoiceAllocator.cpp
    engines/AnalogVoice.cpp
    engines/Granular.cpp
    engines/Corrupt.cpp
    engines/Feedback.cpp
    rhythm/Drums.cpp
    rhythm/Sequencer.cpp
    modulation/ModEngine.cpp
    fx/FxModules.cpp
    fx/FxRack.cpp
    fx/MasterFx.cpp
    presets/FactoryBank.cpp
    MalfunctionEngine.cpp
)

target_include_directories(mf_dsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
# originalni CHESTITKA! / PROSTOR? engine-i: SYSTEM → strožija upozorenja ne važe za tuđi kod
target_include_directories(mf_dsp SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../fx_shared)
target_compile_features(mf_dsp PUBLIC cxx_std_20)
target_link_libraries(mf_dsp PRIVATE mf_compiler_settings)
set_target_properties(mf_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)
