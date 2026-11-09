# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

# Add this line to disable the specific warning
add_compile_options(-Wno-missing-field-initializers)

if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/live2d_components")
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/live2d_components")
endif()

# Independent BOX3 multi-backend build explicitly supplies this flag.
if(PET_BOX3_RESOURCES)
    set(ENV{PET_BOX3_RESOURCES} "1")
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../../ports/esp-bsp/pet_assets"
        "${CMAKE_CURRENT_LIST_DIR}/../spine/ports/esp-idf/components/openspine")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# "Trim" the build. Include the minimal set of components, main, and anything it depends on.
idf_build_set_property(MINIMAL_BUILD ON)

set(PROJECT_VER "2.4.2-live2d.1")
project(xiaozhi)
