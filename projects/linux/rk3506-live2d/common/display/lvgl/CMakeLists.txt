add_library(OpenLive2DDisplayLVGL STATIC)
add_library(OpenLive2D::DisplayLVGL ALIAS OpenLive2DDisplayLVGL)

target_sources(OpenLive2DDisplayLVGL
  PRIVATE
    src/lvgl_display.c
)

target_include_directories(OpenLive2DDisplayLVGL
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

