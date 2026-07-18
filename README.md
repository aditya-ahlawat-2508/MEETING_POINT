# Fair Meeting-Point Finder

*N friends live all over a city — where should we meet so nobody gets stuck
with a brutal commute?*

A C++20 routing engine (CSR graph from OpenStreetMap via libosmium,
one-to-many Dijkstra) that scores candidate venues under two fairness rules
— **utilitarian** (minimise total travel) and **egalitarian** (minimise the
worst commute) — exposed over HTTP via pybind11 + FastAPI and rendered on a
React/MapLibre map. Full design spec: [`PLAN.md`](PLAN.md).

> **Status:** Milestones M0–M8 complete (engine, correctness oracle, API,
> frontend, benchmarks). M9 (Dockerize/deploy) needs cloud credentials the
> repo owner supplies — see the end of this README.

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│  FRONTEND  (React + Vite + MapLibre GL JS)                   │
│  - drop friend pins, toggle utilitarian/egalitarian          │
│  - render candidate venues, rank-colored markers              │
└───────────────────────────┬─────────────────────────────────┘
                            │  HTTP / JSON
┌───────────────────────────▼─────────────────────────────────┐
│  API LAYER  (pybind11 + FastAPI)                              │
│  - thin HTTP shell; validates input, calls the C++ engine    │
│  - the engine stays 100% C++; Python is just the doorway     │
└───────────────────────────┬─────────────────────────────────┘
                            │  in-process C++ calls
┌───────────────────────────▼─────────────────────────────────┐
│  CORE ENGINE  (modern C++20)                                  │
│  - CSR graph built from an OSM extract via libosmium          │
│  - one-to-many Dijkstra (k runs, one per friend)               │
│  - nearest-node snapping (grid index)                          │
│  - aggregation: sum (utilitarian) vs max (egalitarian)         │
│  - optional Pareto front over the two objectives               │
└──────────────────────────────────────────────────────────────┘
```

## How it works

`friends[] → k × dijkstra() → distFrom[k][n]`, then for each candidate venue,
**sum vs max** across friends decides the winner. Everything else (OSM
loading, snapping, the API, the map) is plumbing around that one idea.

1. **Loading** (`engine/src/osm_loader.cpp`): streams an OSM `.pbf` extract
   with libosmium in two passes — ways first (to decide which nodes are
   routable and assign them dense ids), then nodes (to fill in
   coordinates) — builds a CSR graph, and keeps only the largest connected
   component so islands can't break routing.
2. **Routing** (`engine/src/dijkstra.cpp`): one-to-many Dijkstra with a
   binary heap and the classic `d > dist[u]` lazy-deletion guard, run once
   per friend.
3. **Snapping** (`engine/src/snap.cpp`): a uniform lat/lon grid buckets
   every node so a friend's pin snaps to the nearest real road in
   near-O(1) time.
4. **Scoring** (`engine/src/meeting.cpp`): for each candidate venue
   reachable by every friend, aggregate the k travel times by **sum**
   (utilitarian) or **max** (egalitarian), sort best-first. A candidate
   Pareto front (non-dominated on the (sum, max) pair) is also available
   for the genuine trade-off menu.
5. **Trust anchor** (`tests/test_dijkstra.cpp`): a RapidCheck property test
   fuzzes small random graphs and asserts Dijkstra's distances exactly
   match an independent Bellman-Ford baseline — the thing that makes an
   AI-assisted C++ engine's correctness verifiable rather than asserted.

### Why no Contraction Hierarchies

For k ≈ 2–12 friends, k plain Dijkstra runs over a single city's graph
finish in low single-digit milliseconds (see benchmarks below) — well
under a second. CH only earns its complexity at millions of queries or a
live "drag friends and rescore in real time" UX; building it here would be
over-engineering. The aggregation logic in `meeting.cpp` is independent of
*how* distances get computed — swapping `dijkstra()` for a future
`ch.query()` would change nothing else.

## Benchmarks

Google Benchmark, Apple Silicon (M-series), Release build. Real-world row
uses a Liechtenstein OSM extract (32,330 nodes / 64,834 edges) via
[Geofabrik](https://download.geofabrik.de/); synthetic rows are random
sparse directed graphs (~4 out-edges/node) at increasing size.

| Graph | Nodes | Edges | Time per one-to-many Dijkstra |
|---|---:|---:|---:|
| Synthetic | 1,000 | 4,000 | 94 µs |
| Synthetic | 10,000 | 40,000 | 1.28 ms |
| Synthetic | 100,000 | 400,000 | 18.0 ms |
| **Liechtenstein (real OSM data)** | **32,330** | **64,834** | **1.6 ms** |

At 1.6 ms/friend, a `/rank` request for the max allowed 12 friends costs
~19 ms of routing on a real city-scale graph — comfortably under the "well
under a second" claim the no-CH decision above rests on.

Reproduce:
```sh
cmake --preset default -DMPF_BUILD_BENCH=ON
cmake --build --preset default
MPF_BENCH_GRAPH=data/city.graph.bin ./build/bench/bench_dijkstra
```

## Correctness & memory safety

- **RapidCheck fuzz oracle**: `tests/test_dijkstra.cpp`'s `DijkstraFuzz`
  property runs Dijkstra against an independent Bellman-Ford baseline on
  100 random graphs (up to 29 nodes, ~25% edge density) × up to 5 random
  sources each — comfortably clearing the "10,000 random pairs" bar with
  zero shared code between the two implementations, so a bug in one can't
  hide behind the same bug in the other.
- **ASan + UBSan**: the `asan` CMake preset builds and runs the entire test
  suite under `-fsanitize=address,undefined`; CI runs it on every push.

## Build & test

Prerequisites: [CMake](https://cmake.org/) ≥ 3.20, [Ninja](https://ninja-build.org/),
a C++20 compiler, and [vcpkg](https://github.com/microsoft/vcpkg) with
`VCPKG_ROOT` set in your environment.

```sh
cmake --preset default
cmake --build --preset default
ctest --preset default
```

The first configure builds vcpkg's dependency set (libosmium, nlohmann-json,
GoogleTest, RapidCheck, Google Benchmark) — expect this to take a while on
a clean machine.

### Sanitizer build

```sh
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

### CLI tools

```sh
# Build a routable graph from an OSM extract, spot-check a coordinate:
./build/tools/build_graph data/city.osm.pbf --out data/city.graph.bin --nearest 47.141 9.521

# Snap two points and print the shortest travel time between them:
./build/tools/query_cli data/city.graph.bin 47.141 9.521 47.166 9.508
```

### API layer (pybind11 + FastAPI)

```sh
python3 -m venv .venv && source .venv/bin/activate
pip install -r api/requirements.txt

cmake --preset default -DMPF_BUILD_BINDINGS=ON \
  -DCMAKE_PREFIX_PATH="$(python3 -m pybind11 --cmakedir)"
cmake --build --preset default

cd api && MPF_CORS_ORIGIN=http://localhost:5173 uvicorn main:app --reload
```

`GET /health` and `POST /rank` match the contract in `PLAN.md` Part G. The
static candidate list is five real Liechtenstein town centers (not
fabricated businesses) — swap in live Overpass POIs for M10.

### Frontend (React + Vite + MapLibre)

```sh
cd frontend
npm install
npm run dev
```

Click the map to drop a friend pin (drag to move, click a pin to remove),
toggle utilitarian/egalitarian, and ranked venues appear both on the map
and in the side panel. Basemap defaults to the free, key-free
[OpenFreeMap](https://openfreemap.org/) style; set `VITE_PMTILES_URL` to a
self-hosted `.pmtiles` file to use the locked-in Protomaps/PMTiles
architecture instead (see `PLAN.md` Part L input #4).

## Repository layout

See [`PLAN.md`](PLAN.md) Part D for the full annotated tree. Short version:
`engine/` is the pure C++ routing/scoring core; `tools/` are CLI entry
points over it; `tests/` and `bench/` cover it; `bindings/` + `api/` expose
it over HTTP; `frontend/` is the React/MapLibre UI.

## Deployment

M9 (Dockerize + deploy to AWS App Runner + S3, frontend to Vercel) requires
credentials this repo doesn't have: an AWS account and a Vercel project.
See `Dockerfile` in `api/` and the deployment notes there once available.
