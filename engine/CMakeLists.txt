# The C++ core (the resume centrepiece). Pure algorithm code — no JSON, no
# HTTP, no Python. bindings/ and api/ translate; this library computes.
#
# Built STATIC with position-independent code so it can be linked either
# into a CLI tool (tools/) or into the pybind11 shared module (bindings/,
# M6) without a separate install/RPATH story.

add_library(mpf_engine STATIC
    src/graph.cpp
    src/osm_loader.cpp
    src/dijkstra.cpp
    src/snap.cpp
    src/meeting.cpp
    src/serialize.cpp
)

target_include_directories(mpf_engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

set_target_properties(mpf_engine PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_link_libraries(mpf_engine PRIVATE mpf_warnings)

# --- libosmium (M1): header-only, so vcpkg ships no CMake package for it --
# just a location to add to the include path (see its vcpkg `usage` file).
find_path(OSMIUM_INCLUDE_DIR "osmium/version.hpp")
if(NOT OSMIUM_INCLUDE_DIR)
    message(FATAL_ERROR "libosmium headers not found — check vcpkg.json / vcpkg install")
endif()
target_include_directories(mpf_engine PRIVATE ${OSMIUM_INCLUDE_DIR})

# libosmium's PBF reader depends on protozero (header-only) and zlib
# (PBF blocks are zlib-deflated); bzip2/expat are for the .osm.bz2/.osm.xml
# readers we don't use, so they're intentionally not linked here.
find_path(PROTOZERO_INCLUDE_DIR "protozero/pbf_reader.hpp")
if(NOT PROTOZERO_INCLUDE_DIR)
    message(FATAL_ERROR "protozero headers not found — check vcpkg.json / vcpkg install")
endif()
target_include_directories(mpf_engine PRIVATE ${PROTOZERO_INCLUDE_DIR})

find_package(ZLIB REQUIRED)
target_link_libraries(mpf_engine PRIVATE ZLIB::ZLIB)

# meeting.cpp (M4) is pure C++ structs/algorithms -- no JSON. nlohmann-json
# is only needed where JSON <-> C++ translation actually happens, i.e.
# bindings/ and api/ (M6), not here.
