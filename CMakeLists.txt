cmake_minimum_required(VERSION 3.22)

project(Chorder VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: lokaler Pfad (-DJUCE_PATH=...) oder automatischer Download
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# CLAP (Bitwig, Reaper u.a.) ueber clap-juce-extensions
if(NOT CHORDER_NO_CLAP)
    include(FetchContent)
    FetchContent_Declare(
        clap-juce-extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(clap-juce-extensions)
endif()

# Zwei Varianten aus demselben Code:
#  Chorder             MIDI-Effekt (Bitwig, Logic MIDI FX, Reaper ...)
#  Chorder Instrument  Instrument mit MIDI-Ausgang (Ableton Live: auf eigener Spur, andere Spuren holen "MIDI From")
function(chorder_target target product code bundle au_type is_instr)
    if(is_instr)
        set(midi_fx FALSE)
        set(synth TRUE)
        set(cats Instrument Generator)
    else()
        set(midi_fx TRUE)
        set(synth FALSE)
        set(cats Fx Generator)
    endif()

    juce_add_plugin(${target}
        COMPANY_NAME "Dani Koenig"
        BUNDLE_ID "ch.danikoenig.${bundle}"
        PLUGIN_MANUFACTURER_CODE Dkng
        PLUGIN_CODE ${code}
        FORMATS ${CHORDER_FORMATS}
        AU_MAIN_TYPE ${au_type}
        PRODUCT_NAME "${product}"
        IS_SYNTH ${synth}
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT ${midi_fx}
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES ${cats})

    target_sources(${target} PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Look.cpp)

    target_compile_definitions(${target} PUBLIC
        CHORDER_INSTRUMENT=$<IF:$<BOOL:${is_instr}>,1,0>
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

if(APPLE)
    set(CHORDER_FORMATS VST3 AU)
else()
    set(CHORDER_FORMATS VST3)
endif()

chorder_target(Chorder     "Chorder"            Chd1 chorder     kAudioUnitType_MIDIProcessor FALSE)
chorder_target(ChorderInst "Chorder Instrument" Chd2 chorderinst kAudioUnitType_MusicDevice   TRUE)

if(NOT CHORDER_NO_CLAP)
    clap_juce_extensions_plugin(TARGET Chorder
        CLAP_ID "ch.danikoenig.chorder"
        CLAP_FEATURES note-effect)

    clap_juce_extensions_plugin(TARGET ChorderInst
        CLAP_ID "ch.danikoenig.chorderinst"
        CLAP_FEATURES instrument note-effect)
endif()

# Optionaler Test (nur lokal): -DCHORDER_TEST_SRC=tests/GuiSnapshot.cpp
if(CHORDER_TEST_SRC)
    add_executable(ChorderTest ${CHORDER_TEST_SRC})
    target_link_libraries(ChorderTest PRIVATE Chorder)
    target_include_directories(ChorderTest PRIVATE $<TARGET_PROPERTY:Chorder,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ChorderTest PRIVATE $<TARGET_PROPERTY:Chorder,COMPILE_DEFINITIONS> JUCE_MODAL_LOOPS_PERMITTED=1)

    # dieselbe Pruefung fuer die Instrument-Variante (Stereo-Ausgang, CHORDER_INSTRUMENT=1)
    add_executable(ChorderInstTest ${CHORDER_TEST_SRC})
    target_link_libraries(ChorderInstTest PRIVATE ChorderInst)
    target_include_directories(ChorderInstTest PRIVATE $<TARGET_PROPERTY:ChorderInst,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ChorderInstTest PRIVATE $<TARGET_PROPERTY:ChorderInst,COMPILE_DEFINITIONS> JUCE_MODAL_LOOPS_PERMITTED=1)
endif()
