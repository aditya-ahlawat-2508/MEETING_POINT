# pybind11 module. Only processed when MPF_BUILD_BINDINGS=ON (default OFF;
# flipped on at M6). pybind11 is intentionally not in vcpkg.json (Part D) —
# it is wired in here via find_package(pybind11) once M6 starts, typically
# resolved through the Python environment (pip install pybind11) rather
# than vcpkg.

message(FATAL_ERROR
    "bindings/: pybind11 wiring lands in Milestone M6 — "
    "don't enable MPF_BUILD_BINDINGS before then.")
