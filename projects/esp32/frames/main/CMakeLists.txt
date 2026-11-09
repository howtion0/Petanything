idf_component_register(
    SRCS
        "main.c"
        "pet_board.c"
        "pet_controller.c"
        "pet_model.c"
        "pet_motion.c"
    INCLUDE_DIRS "."
)

spiffs_create_partition_assets(
    pet_assets
    "${PROJECT_DIR}/assets"
    FLASH_IN_PROJECT
    MMAP_FILE_SUPPORT_FORMAT ".eaf"
    IMPORT_INC_PATH "${CMAKE_CURRENT_BINARY_DIR}"
)

target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
add_dependencies(${COMPONENT_LIB} assets_pet_assets_bin)
