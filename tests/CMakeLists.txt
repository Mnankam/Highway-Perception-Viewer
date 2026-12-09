# ---------------------------------------------------------------------------
# GoogleTest: use the system package if installed (e.g. libgtest-dev),
# otherwise download a fixed version so the build stays reproducible.
# ---------------------------------------------------------------------------
find_package(GTest 1.14 QUIET)
if(NOT GTest_FOUND)
  message(STATUS "GoogleTest not found on the system - fetching v1.15.2")
  include(FetchContent)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

add_executable(hwp_tests
  test_scenario.cpp
  test_types.cpp)
target_link_libraries(hwp_tests PRIVATE hwp::core GTest::gtest_main)
# Lets tests find the shipped scenario files independent of the working directory
target_compile_definitions(hwp_tests PRIVATE HWP_SCENARIO_DIR="${PROJECT_SOURCE_DIR}/scenarios")
target_link_libraries(hwp_tests PRIVATE hwp::core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(hwp_tests)