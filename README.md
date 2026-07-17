# Fair Meeting-Point Finder

*N friends live all over a city — where should we meet so nobody gets stuck
with a brutal commute?*

A C++20 routing engine (CSR graph from OpenStreetMap, one-to-many Dijkstra)
that scores candidate venues under two fairness rules — **utilitarian**
(minimise total travel) and **egalitarian** (minimise the worst commute) —
exposed over HTTP and rendered on a map. Full design spec: [`PLAN.md`](PLAN.md).

> **Status:** Milestone M0 (scaffold) only. No algorithms are implemented
> yet — see [`PLAN.md`](PLAN.md) Part J for the build order.

## Build & test

Prerequisites: [CMake](https://cmake.org/) ≥ 3.20, [Ninja](https://ninja-build.org/),
a C++20 compiler, and [vcpkg](https://github.com/microsoft/vcpkg) with
`VCPKG_ROOT` set in your environment.

```sh
cmake --preset default
cmake --build --preset default
ctest --preset default
```

The first configure will build vcpkg's dependency set (libosmium,
nlohmann-json, GoogleTest, RapidCheck, Google Benchmark) — expect this to
take a while on a clean machine.

### Sanitizer build

```sh
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

## Repository layout

See [`PLAN.md`](PLAN.md) Part D for the full annotated tree. Short version:
`engine/` is the pure C++ routing/scoring core; `tools/` are CLI entry
points over it; `tests/` and `bench/` cover it; `bindings/` + `api/` (added
at M6) expose it over HTTP; `frontend/` (added at M7) is the React/MapLibre
UI.

## How it works / Benchmarks

Written up once the engine and benchmark suite exist (Milestone M8).
