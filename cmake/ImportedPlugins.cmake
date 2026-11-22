set(SUITE_INCLUDE "${CMAKE_SOURCE_DIR}/Source/Suite/shared/include")
set(SUITE_CORE
    Source/Suite/shared/Source/BoomBapProcessor.cpp
    Source/Suite/shared/Source/BoomBapEditor.cpp)

function(suite_add_plugin target product code bundle processor entry)
    juce_add_plugin(${target}
        COMPANY_NAME "Landon Reilly"
        BUNDLE_ID "${bundle}"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE LnRy
        PLUGIN_CODE ${code}
        FORMATS VST3
        PRODUCT_NAME "${product}"
        VST3_CATEGORIES ${ARGN})

    target_sources(${target} PRIVATE
        ${SUITE_CORE}
        ${BOOM_SHARED_UI}
        ${processor}
        ${entry})

    target_include_directories(${target} PRIVATE "${SUITE_INCLUDE}" "${CMAKE_SOURCE_DIR}/Source")

    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

    target_link_libraries(${target} PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endfunction()

suite_add_plugin(BoomBapDrums "BoomBap Drums" BbDr "com.boombap.drums"
    Source/Suite/shared/Source/DrumsProcessor.cpp Source/Suite/plugins/Drums/PluginEntry.cpp
    Fx Dynamics EQ)
suite_add_plugin(BoomBapSamples "BoomBap Samples" BbSa "com.boombap.samples"
    Source/Suite/shared/Source/SamplesProcessor.cpp Source/Suite/plugins/Samples/PluginEntry.cpp
    Fx EQ)
suite_add_plugin(BoomBapLowEnd "BoomBap Low End" BbLe "com.boombap.lowend"
    Source/Suite/shared/Source/LowEndProcessor.cpp Source/Suite/plugins/LowEnd/PluginEntry.cpp
    Fx EQ)
suite_add_plugin(BoomBapLofi "BoomBap Lo-fi" BbLf "com.boombap.lofi"
    Source/Suite/shared/Source/LofiProcessor.cpp Source/Suite/plugins/Lofi/PluginEntry.cpp
    Fx Distortion)
suite_add_plugin(BoomBapEcho "BoomBap Echo & Space" BbEs "com.boombap.echo"
    Source/Suite/shared/Source/EchoProcessor.cpp Source/Suite/plugins/EchoSpace/PluginEntry.cpp
    Fx Delay Reverb)
suite_add_plugin(BoomBapLoop "BoomBap Loop & Performance" BbLp "com.boombap.loop"
    Source/Suite/shared/Source/LoopProcessor.cpp Source/Suite/plugins/LoopPerformance/PluginEntry.cpp
    Fx)

juce_add_console_app(RenderCheck PRODUCT_NAME "RenderCheck")
target_sources(RenderCheck PRIVATE
    Tests/Suite/RenderCheck.cpp
    ${SUITE_CORE}
    ${BOOM_SHARED_UI}
    Source/Suite/shared/Source/DrumsProcessor.cpp
    Source/Suite/shared/Source/SamplesProcessor.cpp
    Source/Suite/shared/Source/LowEndProcessor.cpp
    Source/Suite/shared/Source/LofiProcessor.cpp
    Source/Suite/shared/Source/EchoProcessor.cpp
    Source/Suite/shared/Source/LoopProcessor.cpp)
target_include_directories(RenderCheck PRIVATE "${SUITE_INCLUDE}" "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(RenderCheck PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)
target_link_libraries(RenderCheck PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_plugin(SoundSaturator
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.soundsaturator.prototype
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE Ss01
    FORMATS VST3
    PRODUCT_NAME "BoomBap Sound Saturator")

target_sources(SoundSaturator PRIVATE
    Source/SoundSaturator/PluginProcessor.cpp
    Source/SoundSaturator/PluginEditor.cpp
    ${BOOM_SHARED_UI})
target_include_directories(SoundSaturator PRIVATE Source/SoundSaturator "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(SoundSaturator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SoundSaturator PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(SoundSaturatorTests PRODUCT_NAME "SoundSaturatorTests")
target_sources(SoundSaturatorTests PRIVATE
    Tests/SoundSaturator/DspTests.cpp
    Source/SoundSaturator/PluginProcessor.cpp
    Source/SoundSaturator/PluginEditor.cpp
    ${BOOM_SHARED_UI})
target_include_directories(SoundSaturatorTests PRIVATE Source/SoundSaturator "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(SoundSaturatorTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SoundSaturatorTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_plugin(BoomBapLab
    COMPANY_NAME "Landon Reilly"
    BUNDLE_ID com.boombapstudio.boombaplab
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE LnRy
    PLUGIN_CODE BbLb
    FORMATS VST3
    PRODUCT_NAME "BoomBap Lab")

target_sources(BoomBapLab PRIVATE
    Source/BoomBapLab/PluginProcessor.cpp
    Source/BoomBapLab/PluginEditor.cpp
    ${BOOM_SHARED_UI})
target_include_directories(BoomBapLab PRIVATE Source/BoomBapLab "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(BoomBapLab PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BoomBapLab PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

juce_add_console_app(BoomBapLabTests PRODUCT_NAME "BoomBapLabTests")
target_sources(BoomBapLabTests PRIVATE
    Tests/BoomBapLab/DspTests.cpp
    Source/BoomBapLab/PluginProcessor.cpp
    Source/BoomBapLab/PluginEditor.cpp
    ${BOOM_SHARED_UI})
target_include_directories(BoomBapLabTests PRIVATE Source/BoomBapLab "${CMAKE_SOURCE_DIR}/Source")
target_compile_definitions(BoomBapLabTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BoomBapLabTests PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
