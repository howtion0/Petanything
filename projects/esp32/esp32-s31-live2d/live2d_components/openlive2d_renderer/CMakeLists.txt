idf_component_register(
    SRCS "src/lvgl_renderer.c"
    INCLUDE_DIRS "include"
    REQUIRES openlive2d_core
)

target_link_libraries(${COMPONENT_LIB} PUBLIC m)
