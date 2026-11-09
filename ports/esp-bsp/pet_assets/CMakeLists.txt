get_filename_component(PET_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
idf_component_register(SRCS "pet_resources.cc" "${PET_ROOT}/core/picture/pet_model.c"
    INCLUDE_DIRS "${PET_ROOT}/core/resources" "${PET_ROOT}/core/picture" "include"
    PRIV_INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}"
    REQUIRES atri_runtime PRIV_REQUIRES esp_app_format 78__esp-wifi-connect openspine esp_http_server esp_netif esp_partition nvs_flash mbedtls esp_timer esp_rom heap json)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
if(CONFIG_PET_BUILTIN_SPINE)
    set(BUILTIN_SPINE "${CMAKE_CURRENT_BINARY_DIR}/builtin_spine.pet")
    execute_process(COMMAND python3 "${PET_ROOT}/tools/pet_asset_pack.py" model yurine
        --output "${BUILTIN_SPINE}" RESULT_VARIABLE builtin_result OUTPUT_QUIET)
    if(NOT builtin_result EQUAL 0)
        message(FATAL_ERROR "Prepare .local/assets/esp32-spine/yurine before building the embedded fallback")
    endif()
    target_add_binary_data(${COMPONENT_LIB} "${BUILTIN_SPINE}" BINARY)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${PET_ROOT}/tools/pet_asset_pack.py"
        "${PET_ROOT}/projects/esp32/spine/tools/spine21_to_json.py"
        "${PET_ROOT}/projects/esp32/spine/tools/asset_paths.py"
        "${PET_ROOT}/.local/assets/esp32-spine/yurine/yurine.skel"
        "${PET_ROOT}/.local/assets/esp32-spine/yurine/yurine.atlas"
        "${PET_ROOT}/.local/assets/esp32-spine/yurine/texture.rgb565"
        "${PET_ROOT}/.local/assets/esp32-spine/yurine/texture.a8"
        "${PET_ROOT}/.local/assets/esp32-spine/yurine/fit.h")
endif()
# This generated header is local build output; values never appear in CMake arguments.
execute_process(COMMAND python3 "${PET_ROOT}/tools/prepare_box3_private.py"
    --output "${CMAKE_CURRENT_BINARY_DIR}/pet_private.h" RESULT_VARIABLE private_result)
if(NOT private_result EQUAL 0)
    message(FATAL_ERROR "Cannot prepare private BOX3 configuration")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PET_ROOT}/tools/prepare_box3_private.py" "${PET_ROOT}/.local/config/box3-wifi.json")
