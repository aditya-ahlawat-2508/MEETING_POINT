# Small CLI programs, both linking the engine library. Zero algorithm code
# lives here — these are argv-parsing + printing shells around mpf_engine.

add_executable(build_graph build_graph.cpp)
target_link_libraries(build_graph PRIVATE mpf_engine mpf_warnings)

add_executable(query_cli query_cli.cpp)
target_link_libraries(query_cli PRIVATE mpf_engine mpf_warnings)
