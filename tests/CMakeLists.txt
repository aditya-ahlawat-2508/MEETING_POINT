# GoogleTest suite, plus the RapidCheck fuzz-vs-brute-force oracle in
# test_dijkstra.cpp (Part J M3) -- the project's trust anchor.

find_package(GTest CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)

add_executable(mpf_tests
    test_placeholder.cpp
    test_graph.cpp
    test_dijkstra.cpp
    test_meeting.cpp
    test_snap.cpp
)

target_link_libraries(mpf_tests PRIVATE
    mpf_engine
    mpf_warnings
    GTest::gtest
    GTest::gtest_main
    rapidcheck_gtest
)

include(GoogleTest)
gtest_discover_tests(mpf_tests)
