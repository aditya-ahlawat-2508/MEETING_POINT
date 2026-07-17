# GoogleTest suite. RapidCheck fuzz tests join test_dijkstra.cpp at M3.

find_package(GTest CONFIG REQUIRED)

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
)

include(GoogleTest)
gtest_discover_tests(mpf_tests)
