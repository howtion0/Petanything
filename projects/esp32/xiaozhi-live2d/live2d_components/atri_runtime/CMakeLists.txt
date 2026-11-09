set(ATRI_EMBED "assets/room_window_240x320.rgb565")
if(NOT CONFIG_PET_RESOURCE_OTA)
    list(APPEND ATRI_EMBED "assets/klee/kelit.moc3" "assets/klee/texture_00.rgb565" "assets/klee/texture_00.a8")
endif()
idf_component_register(SRCS "atri_runtime.c" INCLUDE_DIRS "include"
    REQUIRES openlive2d_renderer PRIV_REQUIRES esp_timer heap log
    EMBED_FILES ${ATRI_EMBED})
target_link_libraries(${COMPONENT_LIB} PRIVATE m)
