add_library(primitives_gfx STATIC
    src/primitives_gfx.c
)
target_include_directories(primitives_gfx PUBLIC include)
target_link_libraries(primitives_gfx PRIVATE stm32cubemx)