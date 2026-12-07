cmake_minimum_required(VERSION 3.20)
project(BedrockOffhandKeybind VERSION 2.0.0 LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "This project currently supports Windows only.")
endif()

add_library(BedrockOffhandKeybind SHARED
  src/dllmain.cpp
  src/app.cpp
)

target_compile_features(BedrockOffhandKeybind PRIVATE cxx_std_17)
target_compile_definitions(BedrockOffhandKeybind PRIVATE
  WIN32_LEAN_AND_MEAN
  NOMINMAX
  UNICODE
  _UNICODE
)
target_link_libraries(BedrockOffhandKeybind PRIVATE user32)

set_target_properties(BedrockOffhandKeybind PROPERTIES
  OUTPUT_NAME "BedrockOffhandKeybind"
  CXX_VISIBILITY_PRESET hidden
)
