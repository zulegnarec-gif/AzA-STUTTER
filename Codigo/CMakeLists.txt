cmake_minimum_required(VERSION 3.22)
project(AzaStutter VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# runtime estatico: el VST3 no necesita instalar el redistribuible de Visual C++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Solo para la compilacion cruzada con llvm-mingw (ver cmake/llvm-mingw.cmake)
if(MINGW)
  include_directories(BEFORE ${CMAKE_SOURCE_DIR}/cmake/mingw-shim)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-include${CMAKE_SOURCE_DIR}/cmake/mingw-shim/compat.h>)
endif()

# JUCE: usa -DJUCE_DIR=ruta si ya lo tienes; si no, se descarga solo (necesita Git)
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

# el manifiesto ejecuta el plugin recien compilado: imposible al compilar de forma cruzada
if(CMAKE_CROSSCOMPILING)
  set(AZA_MANIFEST FALSE)
else()
  set(AZA_MANIFEST TRUE)
endif()

juce_add_plugin(AzaStutter
  PRODUCT_NAME "AzA-STUTTER"
  COMPANY_NAME "AZA"
  PLUGIN_MANUFACTURER_CODE Azaa
  PLUGIN_CODE Azst
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx Delay
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_AUTO_MANIFEST ${AZA_MANIFEST})

juce_add_binary_data(AzaAssets SOURCES
  assets/panel.png assets/boton_on.png assets/boton_off.png
  assets/onda_izq.png assets/onda_der.png
  assets/LiberationSans-Regular.ttf assets/LiberationSans-Bold.ttf)

target_sources(AzaStutter PRIVATE
  Source/Parameters.cpp
  Source/PluginProcessor.cpp
  Source/dsp/StutterEngine.cpp
  Source/dsp/EffectsChain.cpp
  Source/presets/PresetManager.cpp
  Source/ui/PluginEditor.cpp
  Source/ui/Widgets.cpp
  Source/ui/SettingsPanel.cpp)

target_compile_definitions(AzaStutter PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_USE_WINDOWS_MEDIA_FORMAT=0)

target_link_libraries(AzaStutter
  PRIVATE AzaAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags
)
if(MINGW)
  target_link_libraries(AzaStutter PUBLIC kernel32 user32 gdi32 ole32 oleaut32 uuid shell32 shlwapi
    advapi32 version winmm ws2_32 wininet imm32 comdlg32 comctl32 rpcrt4 oleacc dwmapi shcore
    d2d1 d3d11 dxgi dwrite dcomp dxguid windowscodecs uiautomationcore setupapi
    sapi ksuser dbghelp)
  target_sources(AzaStutter PRIVATE cmake/mingw-shim/uuids.cpp)
else()
  target_link_libraries(AzaStutter PUBLIC juce::juce_recommended_lto_flags)
endif()

option(AZA_TESTS "Compilar las pruebas" OFF)
if(AZA_TESTS)
  add_subdirectory(tests)
endif()
