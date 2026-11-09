set(APP_NAME OpenLive2DLinuxLVGLX11ESP32Sim)

set(OPENLIVE2D_LVGL_VENDOR_DIR ${OPENLIVE2D_ROOT_DIR}/lib/vendor/lvgl/lvgl)

if (NOT EXISTS ${OPENLIVE2D_LVGL_VENDOR_DIR}/CMakeLists.txt)
  message(FATAL_ERROR "LVGL vendor source is missing. Run scripts/vendor/fetch_lvgl.sh v9.3.0")
endif()

find_package(X11 REQUIRED)

set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_BUILD_CONF_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config CACHE PATH "" FORCE)
set(LV_BUILD_USE_KCONFIG OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

add_subdirectory(${OPENLIVE2D_LVGL_VENDOR_DIR} ${CMAKE_CURRENT_BINARY_DIR}/lvgl)

add_executable(${APP_NAME}
  src/main.c
)

target_link_libraries(${APP_NAME}
  PRIVATE
    lvgl
    OpenLive2D::DisplayLVGL
    OpenLive2D::RendererLVGL
    OpenLive2D::Core
    ${X11_LIBRARIES}
)

target_include_directories(${APP_NAME}
  PRIVATE
    ${X11_INCLUDE_DIR}
    ${OPENLIVE2D_ROOT_DIR}/third_party/opengl/stb
)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(${APP_NAME}
    PRIVATE
      -O3
      -ffast-math
  )
endif()
