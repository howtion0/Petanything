add_library(OpenLive2DRendererLVGL STATIC)
add_library(OpenLive2D::RendererLVGL ALIAS OpenLive2DRendererLVGL)

target_sources(OpenLive2DRendererLVGL
  PRIVATE
    src/lvgl_renderer.c
)

target_include_directories(OpenLive2DRendererLVGL
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(OpenLive2DRendererLVGL
  PUBLIC
    OpenLive2D::Core
)
