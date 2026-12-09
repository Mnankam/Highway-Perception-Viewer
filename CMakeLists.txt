cmake_minimum_required(VERSION 3.20)

project(highway_perception
        VERSION 0.1.0
        DESCRIPTION "Visualization of radar and camera perception on the highway"
        LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language standard
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)           # pure ISO C++, no GNU extensions
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # used by clang-tidy and IDEs

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(HWP_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(HWP_BUILD_TESTS "Build the unit tests" ON)

# ---------------------------------------------------------------------------
# Common compiler settings (applied to every target that links hwp_options)
# ---------------------------------------------------------------------------
add_library(hwp_options INTERFACE)
if(MSVC)
  target_compile_options(hwp_options INTERFACE
    /W4 /permissive-
    $<$<BOOL:${HWP_WARNINGS_AS_ERRORS}>:/WX>)
else()
  target_compile_options(hwp_options INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion
    $<$<BOOL:${HWP_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

# ---------------------------------------------------------------------------
# Core library: all logic lives here, so it can be unit-tested
# ---------------------------------------------------------------------------
add_library(hwp_core
  src/scenario.cpp
  src/types.cpp
  src/version.cpp)
add_library(hwp::core ALIAS hwp_core)
target_include_directories(hwp_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_definitions(hwp_core PRIVATE
  HWP_VERSION="${PROJECT_VERSION}")
target_link_libraries(hwp_core PUBLIC hwp_options)

# ---------------------------------------------------------------------------
# Command-line application: thin wrapper around the library
# ---------------------------------------------------------------------------
add_executable(hwp_sim app/main.cpp)
target_link_libraries(hwp_sim PRIVATE hwp::core)

install(TARGETS hwp_sim RUNTIME DESTINATION bin)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(HWP_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()