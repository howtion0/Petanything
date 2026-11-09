get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
include("${ROOT}/cmake/openspine-dependencies.cmake")
# IDF's requirements expansion cannot use CONFIGURE_DEPENDS; keep this list local.
file(GLOB RUNTIME "${OPENSPINE_RUNTIME_DIR}/src/spine/*.c")
idf_component_register(SRCS ${RUNTIME} "${ROOT}/common/runtime/SkeletonBinary.c" "${ROOT}/common/runtime/player.c" "${ROOT}/common/renderers/software/raster.c" INCLUDE_DIRS "${ROOT}/include" PRIV_INCLUDE_DIRS "${OPENSPINE_RUNTIME_DIR}/include" "${ROOT}/common/runtime" "${ROOT}/common/renderers/software")
target_compile_features(${COMPONENT_LIB} PUBLIC c_std_99)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-maybe-uninitialized)
