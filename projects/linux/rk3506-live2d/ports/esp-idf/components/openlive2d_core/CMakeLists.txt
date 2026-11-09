set(OPENLIVE2D_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(OPENLIVE2D_PURISM_DIR "${OPENLIVE2D_SDK_ROOT}/common/core/purism")

idf_component_register(
  SRCS
    "${OPENLIVE2D_PURISM_DIR}/src/core.c"
    "${OPENLIVE2D_PURISM_DIR}/src/debug.c"
    "${OPENLIVE2D_PURISM_DIR}/src/arena.c"
    "${OPENLIVE2D_PURISM_DIR}/src/math2.c"
    "${OPENLIVE2D_PURISM_DIR}/src/moc3.c"
    "${OPENLIVE2D_PURISM_DIR}/src/model.c"
    "${OPENLIVE2D_PURISM_DIR}/src/update.c"
    "${OPENLIVE2D_PURISM_DIR}/src/param.c"
    "${OPENLIVE2D_PURISM_DIR}/src/part.c"
    "${OPENLIVE2D_PURISM_DIR}/src/deformer.c"
    "${OPENLIVE2D_PURISM_DIR}/src/artmesh.c"
    "${OPENLIVE2D_PURISM_DIR}/src/glue.c"
    "${OPENLIVE2D_PURISM_DIR}/src/offscreen.c"
    "${OPENLIVE2D_PURISM_DIR}/src/blendshape.c"
    "${OPENLIVE2D_PURISM_DIR}/src/interpolate.c"
    "${OPENLIVE2D_PURISM_DIR}/src/render.c"
  INCLUDE_DIRS
    "${OPENLIVE2D_SDK_ROOT}/common/core/include"
    "${OPENLIVE2D_PURISM_DIR}/include"
  PRIV_INCLUDE_DIRS
    "${OPENLIVE2D_PURISM_DIR}/src"
)

target_link_libraries(${COMPONENT_LIB} PUBLIC m)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=incompatible-pointer-types)
