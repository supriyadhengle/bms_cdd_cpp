# =============================================================================
#  Unit tests (GoogleTest). Every TEST() becomes its own CTest test, so you can
#  run one test case with:   ctest --test-dir build -R "Pec15.KnownVector"
# =============================================================================
include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)   # needed on Windows only
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(bms_unit_tests
    test_Types.cpp
    test_Pec.cpp
    test_Debouncer.cpp
    test_CellMonitor.cpp
    test_Adbms6832Driver.cpp
    test_BmsCddAdapter.cpp)
target_link_libraries(bms_unit_tests PRIVATE
    bms_adapter bms_sim GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(bms_unit_tests DISCOVERY_TIMEOUT 30)
