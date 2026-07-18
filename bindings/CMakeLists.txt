# pybind11 module exposing the engine to Python. Only processed when
# MPF_BUILD_BINDINGS=ON (default OFF; M0 left this a stub, M6 wires it up).
#
# pybind11 is intentionally not in vcpkg.json (Part D) -- it's resolved via
# the Python environment (pip install pybind11), matching how a Python API
# layer would normally pull it in. Point CMake at it with:
#   -DCMAKE_PREFIX_PATH=$(python3 -m pybind11 --cmakedir)
# or by activating the venv in api/ first (its pybind11 --cmakedir is on
# CMAKE_PREFIX_PATH implicitly once found).

find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(mpf_py module.cpp)
target_link_libraries(mpf_py PRIVATE mpf_engine)
