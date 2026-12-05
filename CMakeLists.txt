cmake_minimum_required(VERSION 3.22)
project(Pum VERSION 0.40.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(PUM_BUILD_TESTS "Build offline render test" OFF)
option(PUM_ASAN "AddressSanitizer (tests)" OFF)
if(PUM_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer -g -D_GLIBCXX_ASSERTIONS)
    add_link_options(-fsanitize=address)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/Drums.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()

# fontit (SIL OFL): IBM Plex Mono ja VT323
juce_add_binary_data(PumFonts SOURCES
    Resources/IBMPlexMono-Regular.ttf
    Resources/IBMPlexMono-Medium.ttf
    Resources/VT323-Regular.ttf)
set_target_properties(PumFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(Pum
    COMPANY_NAME "s2000591"
    PRODUCT_NAME "Pum"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Pum1
    VST3_CATEGORIES Instrument Drum
    FORMATS VST3 Standalone)

# käännöksen tunniste otsikkoriville ja SETUP-sivulle (v0.25): git-commit
execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} OUTPUT_VARIABLE PUM_GIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT PUM_GIT)
    set(PUM_GIT "?")
endif()
string(TIMESTAMP PUM_BUILD_UTC "%Y-%m-%d %H:%M" UTC)   # konfigurointiaika UTC:nä (GitHubissa jokainen käännös konfiguroi)
set(PUM_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/UiCommon.cpp Source/PadViews.cpp Source/HitView.cpp Source/EnvEditor.cpp Source/SeqView.cpp Source/Panels.cpp Source/EditorMix.cpp Source/EditorSeq.cpp Source/LogicView.cpp Source/SampleView.cpp Source/MixView.cpp)   # MixView: MIXER-MODUULI   # LogicView: LOGIC-MODUULI
target_sources(Pum PRIVATE ${PUM_SOURCES})
target_include_directories(Pum PRIVATE ${KIRJASTO})
target_compile_definitions(Pum PUBLIC
    PUM_VERSION="${PROJECT_VERSION}" PUM_GIT="${PUM_GIT}" PUM_BUILD_UTC="${PUM_BUILD_UTC}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Pum
    PRIVATE PumFonts juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# KEVYT VERSIO: Pum Sampler, sama koodi ja tilamuoto (kitit avautuvat täydessä Pumissa), vain SAMPLE-generaattori
juce_add_plugin(PumSampler
    COMPANY_NAME "s2000591"
    PRODUCT_NAME "Pum Sampler"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE PumS
    VST3_CATEGORIES Instrument Sampler Drum
    FORMATS VST3 Standalone)
target_sources(PumSampler PRIVATE ${PUM_SOURCES})
target_include_directories(PumSampler PRIVATE ${KIRJASTO})
target_compile_definitions(PumSampler PUBLIC
    PUM_LITE=1
    PUM_VERSION="${PROJECT_VERSION}" PUM_GIT="${PUM_GIT}" PUM_BUILD_UTC="${PUM_BUILD_UTC}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(PumSampler
    PRIVATE PumFonts juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(PUM_BUILD_TESTS)
    juce_add_console_app(RenderTest PRODUCT_NAME "RenderTest")
    target_sources(RenderTest PRIVATE tests/RenderTest.cpp ${PUM_SOURCES})
    target_include_directories(RenderTest PRIVATE Source ${KIRJASTO})
    target_compile_definitions(RenderTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 PUM_NO_PLUGIN_ENTRY=1 PUM_VERSION="${PROJECT_VERSION}" PUM_GIT="${PUM_GIT}" PUM_BUILD_UTC="${PUM_BUILD_UTC}")
    target_link_libraries(RenderTest PRIVATE PumFonts juce::juce_audio_utils juce::juce_recommended_config_flags)
    # rasitustesti: soitto reaaliajassa minuutteja editori auki (kaatumisten jäljitys; -DPUM_ASAN=ON = AddressSanitizer)
    juce_add_console_app(Stress PRODUCT_NAME "Stress")
    target_sources(Stress PRIVATE tests/Stress.cpp ${PUM_SOURCES})
    target_include_directories(Stress PRIVATE Source ${KIRJASTO})
    target_compile_definitions(Stress PRIVATE
        JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 PUM_NO_PLUGIN_ENTRY=1 PUM_VERSION="${PROJECT_VERSION}" PUM_GIT="${PUM_GIT}" PUM_BUILD_UTC="${PUM_BUILD_UTC}")
    target_link_libraries(Stress PRIVATE PumFonts juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
