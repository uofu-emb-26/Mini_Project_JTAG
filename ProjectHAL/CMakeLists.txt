add_library(ProjectHAL
    Src/hal_gpio.c
)

target_include_directories(ProjectHAL PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

target_link_libraries(ProjectHAL PUBLIC
    STM32_Drivers
)
