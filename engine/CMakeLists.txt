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

# External deps (libosmium in M1, nlohmann-json in M4) are find_package'd
# and linked here as each milestone starts using them — not before, so an
# unused dependency never masks a broken link line.
