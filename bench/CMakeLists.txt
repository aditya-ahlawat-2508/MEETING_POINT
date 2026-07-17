# Only processed when MPF_BUILD_BENCH=ON (default OFF; flipped on at M8).

find_package(benchmark CONFIG REQUIRED)

add_executable(bench_dijkstra bench_dijkstra.cpp)
target_link_libraries(bench_dijkstra PRIVATE
    mpf_engine
    mpf_warnings
    benchmark::benchmark
    benchmark::benchmark_main
)
