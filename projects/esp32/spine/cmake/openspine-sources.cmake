include("${CMAKE_CURRENT_LIST_DIR}/openspine-dependencies.cmake")
file(GLOB OPENSPINE_RUNTIME_SOURCES CONFIGURE_DEPENDS "${OPENSPINE_RUNTIME_DIR}/src/spine/*.c")
set(OPENSPINE_SOURCES ${OPENSPINE_RUNTIME_SOURCES}
 "${OPENSPINE_ROOT}/common/runtime/SkeletonBinary.c"
 "${OPENSPINE_ROOT}/common/runtime/player.c"
 "${OPENSPINE_ROOT}/common/renderers/software/raster.c")
set(OPENSPINE_PRIVATE_INCLUDES "${OPENSPINE_RUNTIME_DIR}/include" "${OPENSPINE_ROOT}/common/runtime" "${OPENSPINE_ROOT}/common/renderers/software")
