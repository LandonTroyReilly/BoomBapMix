cmake_minimum_required(VERSION 3.22)

project(BoomBapMix VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(BBM_SHARED_SOURCES
    Source/PluginProcessor.cpp
    Source/Parameters/ParameterLayout.cpp
    Source/Parameters/FactoryPresets.cpp
    Source/Modes/Drum/DrumProcessor.cpp
    Source/Modes/Sample/SampleProcessor.cpp
    Source/Modes/Bass/BassProcessor.cpp)

juce_add_plugin(BoomBapMix
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.boombapstudio.boombapmix
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE BbMx
    FORMATS VST3
    PRODUCT_NAME "Boom Bap Mix"
    VST3_CATEGORIES Fx)

target_sources(BoomBapMix PRIVATE
    ${BBM_SHARED_SOURCES}
    Source/PluginEditor.cpp
    Source/UI/LookAndFeel.cpp)

target_include_directories(BoomBapMix PRIVATE Source)

target_compile_definitions(BoomBapMix PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapMix PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(BoomBapMixTests PRODUCT_NAME "BoomBapMixTests")

target_sources(BoomBapMixTests PRIVATE
    ${BBM_SHARED_SOURCES}
    Tests/Dsp/DspTests.cpp
    Tests/Dsp/HeadlessEditor.cpp)

target_include_directories(BoomBapMixTests PRIVATE Source)

target_compile_definitions(BoomBapMixTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapMixTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

set(BBMA_SOURCES
    Source/Master/PluginProcessor.cpp
    Source/Master/Parameters/ParameterLayout.cpp
    Source/Master/Parameters/FactoryPresets.cpp)

juce_add_plugin(BoomBapMaster
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.boombapstudio.boombapmaster
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE BbMa
    FORMATS VST3
    PRODUCT_NAME "Boom Bap Master"
    VST3_CATEGORIES Mastering)

target_sources(BoomBapMaster PRIVATE
    ${BBMA_SOURCES}
    Source/Master/PluginEditor.cpp
    Source/UI/LookAndFeel.cpp)

target_include_directories(BoomBapMaster PRIVATE Source/Master Source)

target_compile_definitions(BoomBapMaster PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapMaster PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(BoomBapMasterTests PRODUCT_NAME "BoomBapMasterTests")

target_sources(BoomBapMasterTests PRIVATE
    ${BBMA_SOURCES}
    Tests/Master/MasterTests.cpp
    Tests/Master/HeadlessEditor.cpp)

target_include_directories(BoomBapMasterTests PRIVATE Source/Master Source)

target_compile_definitions(BoomBapMasterTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapMasterTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

set(BBSC_SOURCES
    Source/Scratch/PluginProcessor.cpp
    Source/Scratch/Parameters/ParameterLayout.cpp
    Source/Scratch/Index/FolderIndex.cpp)

juce_add_plugin(BoomBapScratch
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.boombapstudio.boombapscratch
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE BbSc
    FORMATS VST3
    PRODUCT_NAME "Boom Bap Scratch"
    VST3_CATEGORIES Instrument)

target_sources(BoomBapScratch PRIVATE
    ${BBSC_SOURCES}
    Source/Scratch/PluginEditor.cpp
    Source/UI/LookAndFeel.cpp)

target_include_directories(BoomBapScratch PRIVATE Source/Scratch Source)

target_compile_definitions(BoomBapScratch PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapScratch PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(BoomBapScratchTests PRODUCT_NAME "BoomBapScratchTests")

target_sources(BoomBapScratchTests PRIVATE
    ${BBSC_SOURCES}
    Tests/Scratch/ScratchTests.cpp
    Tests/Scratch/HeadlessEditor.cpp)

target_include_directories(BoomBapScratchTests PRIVATE Source/Scratch Source)

target_compile_definitions(BoomBapScratchTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapScratchTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

set(BBHM_SOURCES
    Source/Harmonics/PluginProcessor.cpp
    Source/Harmonics/Parameters/ParameterLayout.cpp
    Source/Harmonics/Parameters/FactoryPresets.cpp)

juce_add_plugin(BoomBapHarmonics
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.boombapstudio.boombapharmonics
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE BbHm
    FORMATS VST3
    PRODUCT_NAME "Boom Bap Harmonics"
    VST3_CATEGORIES Fx)

target_sources(BoomBapHarmonics PRIVATE
    ${BBHM_SOURCES}
    Source/Harmonics/PluginEditor.cpp
    Source/UI/LookAndFeel.cpp)

target_include_directories(BoomBapHarmonics PRIVATE Source/Harmonics Source)

target_compile_definitions(BoomBapHarmonics PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapHarmonics PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(BoomBapHarmonicsTests PRODUCT_NAME "BoomBapHarmonicsTests")

target_sources(BoomBapHarmonicsTests PRIVATE
    ${BBHM_SOURCES}
    Tests/Harmonics/HarmonicsTests.cpp
    Tests/Harmonics/HeadlessEditor.cpp)

target_include_directories(BoomBapHarmonicsTests PRIVATE Source/Harmonics Source)

target_compile_definitions(BoomBapHarmonicsTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoomBapHarmonicsTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

include(cmake/NewPlugins.cmake)
include(cmake/ImportedPlugins.cmake)
