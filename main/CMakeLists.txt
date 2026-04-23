# Add C source files here.
add_executable(main
    Src/main.c
    Src/stm32f0xx_hal_msp.c
    Src/stm32f0xx_it.c
)

# Add the map file to the list of files to be removed with 'clean' target
set_target_properties(main PROPERTIES ADDITIONAL_CLEAN_FILES main.map)

# Add user defined include paths
target_include_directories(main PRIVATE
    Inc
)

# Add project symbols (macros)
target_compile_definitions(main PRIVATE
)

# Add linked libraries
target_link_libraries(main
    STM32_Drivers
    Libraries
)

flash_target(main)
