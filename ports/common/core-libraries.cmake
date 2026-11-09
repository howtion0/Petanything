# Include from a configured BSP CMake project; uses its compiler and toolchain.
# The existing code needs libc/libm and, for C++ headers, a C++17 consumer.
get_filename_component(_PA_CORE_SOURCE "${CMAKE_CURRENT_LIST_DIR}/../../core" ABSOLUTE)
function(petanything_add_core_libraries)
  if(TARGET petanything_frames_model OR TARGET Live2DCubismCore)
    message(FATAL_ERROR "PetAnything core already registered; do not add it twice")
  endif()
  set(PA_BUILD_TESTS OFF)
  add_subdirectory("${_PA_CORE_SOURCE}" "${CMAKE_CURRENT_BINARY_DIR}/petanything-core")
endfunction()
