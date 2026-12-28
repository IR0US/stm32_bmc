add_library(tft_driver STATIC
    src/tft_driver.c
)
target_include_directories(tft_driver PUBLIC include)
target_link_libraries(tft_driver PRIVATE stm32cubemx)