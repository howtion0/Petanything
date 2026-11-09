set(OPENLIVE2D_PURISM_SOURCES
  src/core.c
  src/debug.c
  src/arena.c
  src/math2.c
  src/moc3.c
  src/model.c
  src/update.c
  src/param.c
  src/part.c
  src/deformer.c
  src/artmesh.c
  src/glue.c
  src/offscreen.c
  src/blendshape.c
  src/interpolate.c
  src/render.c
)

add_library(Live2DCubismCore STATIC ${OPENLIVE2D_PURISM_SOURCES})
add_library(OpenLive2D::Core ALIAS Live2DCubismCore)

target_include_directories(Live2DCubismCore
  PUBLIC
    ${OPENLIVE2D_CORE_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (OPENLIVE2D_PURISM_ABI_V5)
  target_compile_definitions(Live2DCubismCore PUBLIC PSM_COMPAT_VERSION=0x05010000L)
endif()

set_target_properties(Live2DCubismCore PROPERTIES POSITION_INDEPENDENT_CODE ON)

if (UNIX)
  target_link_libraries(Live2DCubismCore PUBLIC m)
endif()
