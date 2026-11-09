idf_component_register(
    SRCS
        "src/core.c"
        "src/debug.c"
        "src/arena.c"
        "src/math2.c"
        "src/moc3.c"
        "src/model.c"
        "src/update.c"
        "src/param.c"
        "src/part.c"
        "src/deformer.c"
        "src/artmesh.c"
        "src/glue.c"
        "src/offscreen.c"
        "src/blendshape.c"
        "src/interpolate.c"
        "src/render.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
)

target_link_libraries(${COMPONENT_LIB} PUBLIC m)
# Keep the original ESP-IDF port's treatment of Purism's compatibility types.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=incompatible-pointer-types)
