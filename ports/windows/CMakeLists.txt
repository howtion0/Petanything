cmake_minimum_required(VERSION 3.16)
project(PetAnythingWindowsCore LANGUAGES C CXX)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
  message(FATAL_ERROR "Native Windows target required; this is not a WSL/Linux target")
endif()
# Existing portable libraries only; no Windows window/audio/network implementation.
enable_testing()
add_subdirectory(../../core "${CMAKE_CURRENT_BINARY_DIR}/core")
