juce_add_console_app(AzaTests)
target_sources(AzaTests PRIVATE Tests.cpp)
target_link_libraries(AzaTests PRIVATE AzaStutter juce::juce_recommended_config_flags)
target_include_directories(AzaTests PRIVATE ${CMAKE_SOURCE_DIR}/Source
  $<TARGET_PROPERTY:AzaStutter,INCLUDE_DIRECTORIES>)
