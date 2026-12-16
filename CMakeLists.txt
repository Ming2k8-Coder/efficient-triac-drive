cmake_minimum_required(VERSION 3.16)
project(EfficientTriacDrive C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Common compiler warnings for safety-critical embedded code
if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wstrict-prototypes -Wshadow)
endif()

# Option to build unit test suite
option(BUILD_TESTS "Build simulation and unit test suites" ON)

# -----------------------------------------------------------------------------
# Core Algorithmic Library (Hardware-Agnostic, MISRA-C Compliant)
# -----------------------------------------------------------------------------
add_library(triac_core STATIC
    core/src/triac_modulator.c
    core/src/triac_filter.c
)

target_include_directories(triac_core PUBLIC
    core/inc
)

# -----------------------------------------------------------------------------
# STM32F072 Target Driver (Optional embedded cross-compilation)
# -----------------------------------------------------------------------------
option(BUILD_STM32_TARGET "Build STM32F072 HAL BSP driver" OFF)

if(BUILD_STM32_TARGET)
    add_library(triac_bsp STATIC
        target_stm32f072/src/bsp_triac.c
        target_stm32f072/src/bsp_timer_opm.c
    )
    target_include_directories(triac_bsp PUBLIC
        target_stm32f072/inc
        core/inc
    )
    target_link_libraries(triac_bsp PUBLIC triac_core)
endif()

# -----------------------------------------------------------------------------
# Test Suites
# -----------------------------------------------------------------------------
if(BUILD_TESTS)
    enable_testing()

    # 1. 1,000,000 Cycle DC Bias Verification Test
    add_executable(test_dc_bias_simulation
        tests/test_dc_bias_simulation.c
    )
    target_link_libraries(test_dc_bias_simulation PRIVATE triac_core)
    add_test(NAME TestDcBias COMMAND test_dc_bias_simulation)

    # 2. Power Linearity & Dispersion Entropy Test
    add_executable(test_power_linearity
        tests/test_power_linearity.c
    )
    target_link_libraries(test_power_linearity PRIVATE triac_core)
    if(UNIX)
        target_link_libraries(test_power_linearity PRIVATE m)
    endif()
    add_test(NAME TestPowerLinearity COMMAND test_power_linearity)

    # 3. Multi-Zone Anti-Coincidence Phase Interleaving Test
    add_executable(test_multizone_interleaving
        tests/test_multizone_interleaving.c
    )
    target_link_libraries(test_multizone_interleaving PRIVATE triac_core)
    if(UNIX)
        target_link_libraries(test_multizone_interleaving PRIVATE m)
    endif()
    add_test(NAME TestMultizoneInterleaving COMMAND test_multizone_interleaving)
endif()
