# Use unique names for ATRI's original atlas so it can coexist with Klee's
# texture_00 assets in the same firmware image.
set(ATRI_MODEL_ALIAS "${CMAKE_CURRENT_BINARY_DIR}/atri_model.moc3")
set(ATRI_TEXTURE_ALIAS "${CMAKE_CURRENT_BINARY_DIR}/atri_texture_00.rgb565")
set(ATRI_ALPHA_ALIAS "${CMAKE_CURRENT_BINARY_DIR}/atri_texture_00.a8")
configure_file("${CMAKE_CURRENT_LIST_DIR}/assets/ATRI.moc3" "${ATRI_MODEL_ALIAS}" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/assets/texture_00.rgb565" "${ATRI_TEXTURE_ALIAS}" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/assets/texture_00.a8" "${ATRI_ALPHA_ALIAS}" COPYONLY)

idf_component_register(
    SRCS "atri_runtime.c"
    INCLUDE_DIRS "include"
    REQUIRES openlive2d_renderer
    PRIV_REQUIRES esp_timer heap log
    EMBED_FILES
        "assets/klee/kelit.moc3"
        "assets/room_window_240x320.rgb565"
        "assets/klee/texture_00.rgb565"
        "assets/klee/texture_00.a8"
        "${ATRI_MODEL_ALIAS}"
        "${ATRI_TEXTURE_ALIAS}"
        "${ATRI_ALPHA_ALIAS}"
)

target_link_libraries(${COMPONENT_LIB} PRIVATE m)
