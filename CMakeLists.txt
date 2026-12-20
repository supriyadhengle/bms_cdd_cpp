# =============================================================================
#  BMS CDD - Complex Device Driver for an ADBMS6832 battery cell monitor
#  Top-level build script
# =============================================================================
cmake_minimum_required(VERSION 3.20)
project(BmsCdd VERSION 0.1.0 LANGUAGES C CXX)

# ---- Options -----------------------------------------------------------------
option(BMS_BUILD_HOST     "Build PC-only parts: simulator, demo app, unit tests" ON)
option(BMS_BUILD_TESTS    "Build the GoogleTest unit tests"                      ON)
option(BMS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors"                ON)
option(BMS_ENABLE_COVERAGE "Instrument code for gcov/lcov coverage"             OFF)

# ---- Language standard ---------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # used by clang-tidy and VS Code

# ---- Common warning flags --------------------------------------------------
add_library(bms_warnings INTERFACE)
target_compile_options(bms_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    $<$<BOOL:${BMS_WARNINGS_AS_ERRORS}>:-Werror>)

# Embedded rules for production code: no exceptions, no RTTI.
add_library(bms_embedded_flags INTERFACE)
target_compile_options(bms_embedded_flags INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>)

if(BMS_ENABLE_COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

# ---- Production code (runs on the ECU) ------------------------------------
# bms_core: hardware-independent C++ (types, PEC, ADBMS6832 driver, monitor)
add_library(bms_core STATIC
    src/afe/Pec.cpp
    src/afe/Adbms6832Driver.cpp
    src/core/CellMonitor.cpp)
target_include_directories(bms_core PUBLIC include)
target_link_libraries(bms_core PRIVATE bms_warnings bms_embedded_flags)

# bms_autosar_stubs: stand-ins for Std_Types, RTE and DEM (replaced by the real BSW on an ECU)
add_library(bms_autosar_stubs STATIC
    stubs/autosar/Rte_BmsCdd.c
    stubs/autosar/Dem.c)
target_include_directories(bms_autosar_stubs PUBLIC stubs/autosar)
target_link_libraries(bms_autosar_stubs PRIVATE bms_warnings)

# bms_adapter: the extern "C" CDD API that the AUTOSAR side calls
add_library(bms_adapter STATIC src/adapter/BmsCdd.cpp)
target_link_libraries(bms_adapter
    PUBLIC  bms_core bms_autosar_stubs
    PRIVATE bms_warnings bms_embedded_flags)

# ---- PC-only code ------------------------------------------------------------
if(BMS_BUILD_HOST)
    # Simulated ADBMS6832 chain + host implementation of bms::platform::afeSpi()
    add_library(bms_sim STATIC
        sim/SimulatedAdbms6832.cpp
        sim/HostPlatform.cpp)
    target_include_directories(bms_sim PUBLIC sim)
    target_link_libraries(bms_sim PUBLIC bms_core PRIVATE bms_warnings)

    add_executable(bms_demo app/main.cpp)
    target_link_libraries(bms_demo PRIVATE bms_adapter bms_sim bms_warnings)

    if(BMS_BUILD_TESTS)
        enable_testing()
        add_subdirectory(tests)
    endif()
endif()

# ---- Documentation (optional): cmake --build build --target docs ----------
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating Doxygen HTML in docs/html")
endif()

# ---- Install (used by the release job later) ---------------------------------
install(TARGETS bms_core bms_adapter ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
