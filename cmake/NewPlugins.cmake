function(boom_add_plugin)
    cmake_parse_arguments(ARG "" "TARGET;PRODUCT;BUNDLE;CODE;SYNTH;MIDI_IN;MIDI_OUT;CATEGORY;FOLDER;TEST" "SOURCES" ${ARGN})

    juce_add_plugin(${ARG_TARGET}
        COMPANY_NAME "Landon Reilly"
        BUNDLE_ID ${ARG_BUNDLE}
        IS_SYNTH ${ARG_SYNTH}
        NEEDS_MIDI_INPUT ${ARG_MIDI_IN}
        NEEDS_MIDI_OUTPUT ${ARG_MIDI_OUT}
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE LnRy
        PLUGIN_CODE ${ARG_CODE}
        FORMATS VST3
        PRODUCT_NAME "${ARG_PRODUCT}"
        VST3_CATEGORIES ${ARG_CATEGORY})

    target_sources(${ARG_TARGET} PRIVATE
        ${ARG_SOURCES}
        Source/${ARG_FOLDER}/PluginEditor.cpp
        ${BOOM_SHARED_UI})

    target_include_directories(${ARG_TARGET} PRIVATE Source/${ARG_FOLDER} Source "${CMAKE_SOURCE_DIR}/Source")

    target_compile_definitions(${ARG_TARGET} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(${ARG_TARGET} PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

    juce_add_console_app(${ARG_TARGET}Tests PRODUCT_NAME "${ARG_TARGET}Tests")

    target_sources(${ARG_TARGET}Tests PRIVATE
        ${ARG_SOURCES}
        Tests/${ARG_FOLDER}/${ARG_TEST}
        Tests/${ARG_FOLDER}/HeadlessEditor.cpp)

    target_include_directories(${ARG_TARGET}Tests PRIVATE Source/${ARG_FOLDER} Source)

    target_compile_definitions(${ARG_TARGET}Tests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(${ARG_TARGET}Tests PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endfunction()

boom_add_plugin(
    TARGET BoomBapDrumPunch PRODUCT "BoomBap Drum Punch" BUNDLE com.boombapstudio.drumpunch CODE BbDp
    SYNTH FALSE MIDI_IN FALSE MIDI_OUT FALSE CATEGORY Fx FOLDER DrumPunch TEST DrumPunchTests.cpp
    SOURCES Source/DrumPunch/PluginProcessor.cpp)
boom_add_plugin(
    TARGET BoomBapSpectrum PRODUCT "BoomBap Master Spectrum" BUNDLE com.boombapstudio.masterspectrum CODE BbSp
    SYNTH FALSE MIDI_IN FALSE MIDI_OUT FALSE CATEGORY Fx FOLDER Spectrum TEST SpectrumTests.cpp
    SOURCES Source/Spectrum/PluginProcessor.cpp)
boom_add_plugin(
    TARGET BoomBapNoise PRODUCT "BoomBap Noise" BUNDLE com.boombapstudio.noise CODE BbNz
    SYNTH FALSE MIDI_IN FALSE MIDI_OUT FALSE CATEGORY Fx FOLDER Noise TEST NoiseTests.cpp
    SOURCES Source/Noise/PluginProcessor.cpp)
boom_add_plugin(
    TARGET BoomBapMagnetismus PRODUCT "BoomBap Magnetismus" BUNDLE com.boombapstudio.magnetismus CODE BbMg
    SYNTH FALSE MIDI_IN FALSE MIDI_OUT FALSE CATEGORY Fx FOLDER Magnetismus TEST MagnetismusTests.cpp
    SOURCES Source/Magnetismus/PluginProcessor.cpp)
boom_add_plugin(
    TARGET Transformer PRODUCT "BoomBap Transformer" BUNDLE com.boombapstudio.transformer CODE Trn1
    SYNTH FALSE MIDI_IN FALSE MIDI_OUT FALSE CATEGORY Fx FOLDER Transformer TEST DspTests.cpp
    SOURCES Source/Transformer/PluginProcessor.cpp)

juce_add_console_app(UpdateTests PRODUCT_NAME "UpdateTests")
target_sources(UpdateTests PRIVATE
    Tests/Update/UpdateTests.cpp
    Source/Shared/Updates/ReleaseCheck.cpp)
target_include_directories(UpdateTests PRIVATE "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(UpdateTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(UpdateTests PRIVATE
    juce::juce_core
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
