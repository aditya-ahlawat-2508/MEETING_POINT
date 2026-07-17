cmake_minimum_required(VERSION 3.20)

# The vcpkg toolchain file must be set before project() so manifest-mode
# dependencies are installed at configure time. Pass it via CMakePresets.json
# (recommended) or -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake.

project(meeting_point_finder
    VERSION 0.1.0
    DESCRIPTION "Fair Meeting-Point Finder — C++20 routing engine"
    LANGUAGES CXX)

# ---- Global C++ settings -----------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ---- Options -----------------------------------------------------------------
option(MPF_BUILD_TESTS    "Build the unit / property tests"      ON)
option(MPF_BUILD_BENCH    "Build the Google Benchmark suite"     OFF)  # enabled at M8
option(MPF_BUILD_BINDINGS "Build the pybind11 Python module"     OFF)  # enabled at M6
option(MPF_ASAN           "Build with AddressSanitizer + UBSan"  OFF)

# ---- Sanitizers (applied to everything when MPF_ASAN=ON) ---------------------
if(MPF_ASAN)
    if(MSVC)
        message(WARNING "MPF_ASAN is intended for clang/gcc; ignoring on MSVC.")
    else()
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# ---- Warnings as a baseline --------------------------------------------------
add_library(mpf_warnings INTERFACE)
if(MSVC)
    target_compile_options(mpf_warnings INTERFACE /W4)
else()
    target_compile_options(mpf_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# ---- Subdirectories ----------------------------------------------------------
add_subdirectory(engine)
add_subdirectory(tools)

if(MPF_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(MPF_BUILD_BENCH)
    add_subdirectory(bench)
endif()

if(MPF_BUILD_BINDINGS)
    add_subdirectory(bindings)
endif()

message(STATUS "meeting_point_finder configured: "
    "tests=${MPF_BUILD_TESTS} bench=${MPF_BUILD_BENCH} "
    "bindings=${MPF_BUILD_BINDINGS} asan=${MPF_ASAN}")
