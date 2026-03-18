cmake_minimum_required(VERSION 3.20)

option(BUILD_TESTS "Build host-side unit tests" OFF)

if(BUILD_TESTS)
    # ── Host-side test build (gcc/clang on x86/x64) ────────────────────
    project(BikeCharger_Tests C)
    set(CMAKE_C_STANDARD 23)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    add_compile_options(-Wall -Werror -Wextra -pedantic -g -O0)
    add_compile_definitions(UNIT_TEST)

    # Unity test framework
    add_library(unity STATIC
        ${CMAKE_SOURCE_DIR}/../tests/unity/unity.c
    )
    target_include_directories(unity PUBLIC
        ${CMAKE_SOURCE_DIR}/../tests/unity
    )

    # HAL simulation layer
    add_library(hal_sim STATIC
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_adc.c
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_gpio.c
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_i2c.c
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_uart.c
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_timer.c
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim/hal_sim_display.c
    )
    target_include_directories(hal_sim PUBLIC
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/hal
        ${CMAKE_SOURCE_DIR}/src/config
        ${CMAKE_SOURCE_DIR}/../tests/hal_sim
    )

    # Firmware application library (all non-target-specific sources)
    file(GLOB_RECURSE APP_SOURCES
        src/app/*.c
        src/drivers/*.c
        src/measurement/*.c
        src/persist/*.c
        src/gsm/*.c
        src/ui/*.c
    )
    add_library(firmware_app STATIC ${APP_SOURCES})
    target_include_directories(firmware_app PUBLIC
        src
        src/app
        src/config
        src/hal
        src/measurement
        src/persist
        src/gsm
        src/ui
        src/drivers
    )
    target_link_libraries(firmware_app PRIVATE hal_sim)

    # Enable CTest
    enable_testing()

    # Macro to add a unit test
    macro(add_unit_test TEST_NAME TEST_SOURCE)
        add_executable(${TEST_NAME} ${TEST_SOURCE})
        target_include_directories(${TEST_NAME} PRIVATE
            src
            src/app
            src/config
            src/hal
            src/measurement
            src/persist
            src/gsm
            src/ui
            src/drivers
            ${CMAKE_SOURCE_DIR}/../tests/hal_sim
            ${CMAKE_SOURCE_DIR}/../tests/unity
        )
        target_link_libraries(${TEST_NAME} PRIVATE firmware_app hal_sim unity)
        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    endmacro()

    # Unit tests
    add_unit_test(test_adc_filter ../tests/unit/test_adc_filter.c)
    add_unit_test(test_charging_profile ../tests/unit/test_charging_profile.c)
    add_unit_test(test_charger_sm ../tests/unit/test_charger_sm.c)
    add_unit_test(test_session ../tests/unit/test_session.c)
    add_unit_test(test_safety ../tests/unit/test_safety.c)
    add_unit_test(test_energy_mgmt ../tests/unit/test_energy_mgmt.c)
    add_unit_test(test_maintenance ../tests/unit/test_maintenance.c)
    add_unit_test(test_eeprom_store ../tests/unit/test_eeprom_store.c)
    add_unit_test(test_ui_display ../tests/unit/test_ui_display.c)
    add_unit_test(test_ui_input ../tests/unit/test_ui_input.c)
    add_unit_test(test_gsm_commands ../tests/unit/test_gsm_commands.c)

else()
    # ── Target build (ARM Cortex-M3, STM32F103) ────────────────────────
    project(BikeCharger C ASM)
    set(CMAKE_C_STANDARD 23)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_SYSTEM_NAME Generic)
    set(CMAKE_SYSTEM_PROCESSOR arm)

    set(CMAKE_C_COMPILER arm-none-eabi-gcc)
    set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

    set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/linker/stm32f103.ld)

    add_compile_options(
        -mcpu=cortex-m3
        -mthumb
        -Wall -Werror -Wextra -pedantic
        -ffunction-sections -fdata-sections
        -Os
    )
    add_link_options(
        -mcpu=cortex-m3
        -mthumb
        -T${LINKER_SCRIPT}
        -Wl,--gc-sections
        -Wl,-Map=bikecharger.map
        --specs=nosys.specs
        --specs=nano.specs
    )

    # Collect all firmware sources
    file(GLOB_RECURSE FW_SOURCES
        src/*.c
    )
    set(STARTUP_SOURCE ${CMAKE_SOURCE_DIR}/startup/startup_stm32f103.s)

    add_executable(bikecharger.elf ${FW_SOURCES} ${STARTUP_SOURCE})
    target_include_directories(bikecharger.elf PRIVATE
        src
        src/app
        src/config
        src/hal
        src/measurement
        src/persist
        src/gsm
        src/ui
        src/drivers
    )

    # Generate .hex and .bin from .elf
    add_custom_command(TARGET bikecharger.elf POST_BUILD
        COMMAND arm-none-eabi-objcopy -O ihex bikecharger.elf bikecharger.hex
        COMMAND arm-none-eabi-objcopy -O binary bikecharger.elf bikecharger.bin
        COMMAND arm-none-eabi-size bikecharger.elf
        COMMENT "Generating .hex and .bin, printing size"
    )
endif()
