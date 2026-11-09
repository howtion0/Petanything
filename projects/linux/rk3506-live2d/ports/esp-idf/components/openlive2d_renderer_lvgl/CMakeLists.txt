set(OPENLIVE2D_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(OPENLIVE2D_LVGL_RENDERER_DIR "${OPENLIVE2D_SDK_ROOT}/common/renderers/lvgl")

idf_component_register(
  SRCS
    "${OPENLIVE2D_LVGL_RENDERER_DIR}/src/lvgl_renderer.c"
  INCLUDE_DIRS
    "${OPENLIVE2D_LVGL_RENDERER_DIR}/include"
  REQUIRES
    openlive2d_core
)

target_link_libraries(${COMPONENT_LIB} PUBLIC m)
