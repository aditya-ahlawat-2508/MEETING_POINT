# Fair Meeting-Point Finder — Full Build Plan (C++ core)

> **Purpose of this document:** This is the master specification you hand to Claude Code. It describes *exactly* what to build, in what order, with what data structures, so that Claude Code can implement it phase by phase without guessing. Read the whole thing once, then work through **Part J (Build Order)** one milestone at a time.

---

## Part A — What we are building (in one paragraph)

A web app that answers: *"N friends live all over a city — where should we meet so nobody gets stuck with a brutal commute?"* The user drops N pins on a map, the backend computes travel time from **each friend to every road-network node** using one-to-many Dijkstra, then scores every candidate venue (cafes/parks/malls) under two fairness rules — **utilitarian** (minimise the sum of everyone's travel) and **egalitarian** (minimise the worst single person's travel) — and returns the best meeting spots plus a "meeting-quality" heat overlay. The heavy graph engine is **modern C++**; a thin API layer exposes it over HTTP; a React + MapLibre frontend is what the visitor actually touches.

---

## Part B — Architecture (the three layers)

```
┌─────────────────────────────────────────────────────────────┐
│  FRONTEND  (React + Vite + MapLibre GL JS)                   │
│  - drop friend pins, toggle utilitarian/egalitarian          │
│  - render candidate venues + meeting-quality heat overlay    │
└───────────────────────────┬─────────────────────────────────┘
                            │  HTTP / JSON
┌───────────────────────────▼─────────────────────────────────┐
│  API LAYER  (pybind11 + FastAPI  — recommended)              │
│  - thin HTTP shell; validates input, calls the C++ engine    │
│  - the engine stays 100% C++; Python is just the doorway     │
└───────────────────────────┬─────────────────────────────────┘
                            │  in-process C++ calls
┌───────────────────────────▼─────────────────────────────────┐
│  CORE ENGINE  (modern C++20)  ← the resume centrepiece       │
│  - CSR graph built from an OSM extract via libosmium         │
│  - one-to-many Dijkstra (k runs, one per friend)              │
│  - nearest-node snapping (grid index)                         │
│  - aggregation: sum (utilitarian) vs max (egalitarian)        │
│  - optional Pareto front over the two objectives              │
└──────────────────────────────────────────────────────────────┘
```

**Deployment shape:** C++ engine compiled into a shared lib → wrapped by the API → containerised with Docker → deployed on AWS App Runner (or ECS Fargate). The preprocessed graph blob lives in S3 and is downloaded on container start. The static frontend is deployed on Vercel and calls the API over HTTPS.

---

## Part C — Locked-in tech decisions (so Claude Code doesn't dither)

| Concern | Decision | Why |
|---|---|---|
| Core language | **C++20** | You know C++; it's the native language of routing engines (OSRM, RoutingKit). |
| Build system | **CMake + Ninja** | Standard, Claude Code handles it well. |
| Dependency manager | **vcpkg** | One-line installs for libosmium, GoogleTest, etc. |
| OSM parsing | **libosmium** | The library real routing engines use. |
| Graph storage | **CSR (compressed sparse row)** | Cache-friendly, zero per-node allocation. |
| Shortest path | **Plain Dijkstra (one-to-many)** | For a handful of friends this is fast enough. **We do NOT need Contraction Hierarchies for this project** — see Part I. |
| JSON | **nlohmann/json** | Ergonomic, header-only. |
| API layer | **pybind11 + FastAPI** (primary) | You already know Python/APIs; engine stays pure C++. *(Alternative: pure-C++ with **Crow** if you want "whole backend in C++" bragging rights — see Part H.)* |
| Frontend | **React + Vite + TypeScript + MapLibre GL JS** | Free, open, no tile bill with PMTiles. |
| Basemap tiles | **PMTiles (Protomaps)** self-hosted | Avoids any tile-provider API key. |
| Unit tests | **GoogleTest** | Standard. |
| Property tests | **RapidCheck** | The fuzz-vs-brute-force oracle. |
| Benchmarks | **Google Benchmark** | Credible perf numbers. |
| Memory safety | **AddressSanitizer + UBSan** in CI | The C++ credibility signal. |
| CI | **GitHub Actions** | Free for public repos. |
| Container | **Docker** (multi-stage) | Standard. |
| Cloud | **AWS App Runner** + **S3** + **Vercel** | You know AWS. |

---

## Part D — Repository structure (tell Claude Code to scaffold exactly this)

```
meeting-point-finder/
├── CMakeLists.txt                 # top-level; pulls in engine + tests + bindings
├── vcpkg.json                     # manifest: libosmium, nlohmann-json, gtest, rapidcheck, benchmark
├── README.md                      # setup, benchmarks, "how it works"
├── .github/workflows/ci.yml       # build + test + ASan/UBSan on every push
│
├── engine/                        # ← the C++ core (the resume centrepiece)
│   ├── include/mpf/
│   │   ├── graph.hpp              # CSR Graph struct + node coordinates
│   │   ├── osm_loader.hpp         # OSM .pbf → Graph
│   │   ├── dijkstra.hpp           # one-to-many Dijkstra
│   │   ├── snap.hpp              # lat/lon → nearest node (grid index)
│   │   ├── meeting.hpp            # aggregation + Pareto (the product logic)
│   │   └── serialize.hpp         # save/load prebuilt graph (mmap or cereal)
│   └── src/
│       ├── graph.cpp
│       ├── osm_loader.cpp
│       ├── dijkstra.cpp
│       ├── snap.cpp
│       ├── meeting.cpp
│       └── serialize.cpp
│
├── tools/                         # small CLI programs
│   ├── build_graph.cpp            # reads city.osm.pbf → writes city.graph.bin
│   └── query_cli.cpp              # command-line meeting-point query for testing
│
├── tests/
│   ├── test_graph.cpp
│   ├── test_dijkstra.cpp          # incl. RapidCheck fuzz vs brute-force
│   ├── test_meeting.cpp
│   └── test_snap.cpp
│
├── bench/
│   └── bench_dijkstra.cpp
│
├── bindings/                      # pybind11 → exposes engine to Python
│   └── module.cpp
│
├── api/                           # FastAPI thin shell (if using pybind11 route)
│   ├── main.py
│   ├── requirements.txt
│   └── Dockerfile
│
├── frontend/                      # React + Vite + MapLibre
│   ├── package.json
│   ├── vite.config.ts
│   ├── index.html
│   └── src/
│       ├── App.tsx
│       ├── Map.tsx               # MapLibre wrapper, friend pins, heat overlay
│       ├── api.ts               # fetch() calls to the backend
│       └── components/
│           ├── FairnessToggle.tsx
│           └── ResultsPanel.tsx
│
└── data/                          # (gitignored) OSM extracts + prebuilt graphs
    ├── city.osm.pbf
    └── city.graph.bin
```

---

## Part E — Core data structures (the part interviewers probe)

### E1. `Graph` — CSR layout
```cpp
using NodeId = uint32_t;   // ~ up to 4B nodes; a city is < 5M
using EdgeId = uint32_t;
using Weight = uint32_t;   // travel time in SECONDS (integer — avoids float drift)

struct Graph {
    // CSR: the out-edges of node u live in the half-open range [head[u], head[u+1])
    std::vector<EdgeId> head;      // size = numNodes + 1
    std::vector<NodeId> target;    // size = numEdges
    std::vector<Weight> weight;    // size = numEdges

    // Geometry, needed for snapping + drawing
    std::vector<float>  lat;       // size = numNodes
    std::vector<float>  lon;       // size = numNodes

    NodeId numNodes() const { return static_cast<NodeId>(head.size() - 1); }
    EdgeId numEdges() const { return static_cast<EdgeId>(target.size()); }
};
```
**Claude Code must be able to explain:** why CSR beats `unordered_map<int, vector<Edge>>` (contiguous memory → cache locality, zero per-node heap allocation, index arithmetic instead of pointer chasing).

### E2. Distance arrays — the output of each search
For k friends we hold **k arrays of size numNodes**: `distFrom[i][v]` = seconds from friend i to node v. `INF = UINT32_MAX` marks unreachable.

### E3. Grid snap index — lat/lon → nearest node
A uniform spatial grid (bucket the nodes by rounded lat/lon into a `unordered_map<cellKey, vector<NodeId>>`), so snapping a GPS point is O(1)-ish: look in its cell + 8 neighbours, take the closest node by haversine. (A k-d tree is the alternative; grid is simpler and enough here.)

---

## Part F — Algorithm specifications (exact behaviour)

### F1. OSM loader (`osm_loader.cpp`)
- Use libosmium to stream the `.osm.pbf`.
- **Node pass:** collect node id → (lat, lon). Assign each a dense internal `NodeId` (0..n-1) via a hash map from OSM id to internal id.
- **Way pass:** keep only ways with a `highway=*` tag that is routable (whitelist: `motorway, trunk, primary, secondary, tertiary, unclassified, residential, living_street, service, road`; plus `footway/path/pedestrian` if you want walking). For each consecutive node pair in a way, add an edge **both directions** unless `oneway=yes` (respect `oneway` on the driving profile).
- **Edge weight = length / assumed_speed.** Length via haversine between endpoints; assumed speed from a per-highway-class lookup table (e.g. residential 30 km/h, primary 50 km/h). Store weight in **integer seconds**.
- Build CSR: count out-degree per node → prefix-sum into `head` → fill `target`/`weight`.
- **Largest connected component only:** run one BFS/union-find, drop nodes not in the biggest component (islands break routing). Document this.

### F2. One-to-many Dijkstra (`dijkstra.cpp`)
- Signature: `void dijkstra(const Graph&, NodeId source, std::vector<Weight>& dist, std::vector<NodeId>* parent = nullptr)`.
- `std::priority_queue<pair<Weight,NodeId>, vector<...>, greater<>>`, lazy deletion via the `if (d > dist[u]) continue;` guard.
- Optional `parent[]` for path reconstruction (needed only if you draw the actual routes).
- **Reuse buffers:** the `dist` vector is `assign`-reset each call, not reallocated, to avoid churn across k runs.

### F3. Snapping (`snap.cpp`)
- Build the grid once after loading the graph.
- `NodeId snap(float lat, float lon)` → nearest node; return a sentinel if nothing within a max radius (e.g. 2 km) so the API can report "no road nearby."

### F4. Meeting engine (`meeting.cpp`) — the product logic
```cpp
enum class Fairness { Utilitarian, Egalitarian };

struct Candidate { NodeId node; float lat, lon; std::string name; };
struct ScoredCandidate { Candidate c; Weight score; std::vector<Weight> perFriend; };

// Runs k Dijkstras, scores all candidates, returns them sorted best-first.
std::vector<ScoredCandidate> rankMeetingPoints(
    const Graph& g,
    const std::vector<NodeId>& friends,      // already snapped
    const std::vector<Candidate>& candidates,
    Fairness mode);
```
- Run `dijkstra` once per friend → `distFrom[k][n]`.
- For each candidate node v: gather `distFrom[i][v]` for all i. If any is INF → mark unreachable, skip. Else score = **sum** (utilitarian) or **max** (egalitarian). Keep `perFriend` for the UI ("your commute: 22 min").
- Sort ascending by score; return top results.

### F5. Pareto front (optional, the "wow")
- Compute *both* scores (sum and max) for every reachable candidate.
- A candidate is **dominated** if another candidate is ≤ in both objectives and < in at least one. Return the **non-dominated set** — the genuine trade-off menu ("this spot is best for the group total; that one is fairest to the worst-off"). O(candidates²) is fine for hundreds of venues.

---

## Part G — API contract (what the HTTP layer exposes)

**`POST /rank`**
Request:
```json
{
  "friends": [{"lat": 27.17, "lon": 78.01}, {"lat": 27.20, "lon": 78.05}],
  "fairness": "egalitarian",
  "candidate_types": ["cafe", "park", "mall"],
  "max_results": 10
}
```
Response:
```json
{
  "results": [
    {
      "name": "Central Park Cafe",
      "lat": 27.185, "lon": 78.03,
      "score_seconds": 1320,
      "per_friend_seconds": [1100, 1320]
    }
  ],
  "unreachable_friends": []
}
```

**`GET /heatmap?fairness=...`** (optional) → returns a downsampled grid of meeting-quality scores for the overlay.

**`GET /health`** → `{"status":"ok","nodes":123456,"edges":345678}` for load-balancer checks.

Rules: validate lat/lon ranges; cap `friends` (e.g. ≤ 12) and `max_results`; enable CORS for the Vercel origin only; return clear 4xx on bad input.

---

## Part H — API layer choice (make this ONE decision before starting)

- **Recommended — pybind11 + FastAPI:** `bindings/module.cpp` exposes `load_graph()` and `rank_meeting_points()` to Python; `api/main.py` is a ~60-line FastAPI app. Engine stays 100% C++. Lowest friction given your Python/API experience.
- **Alternative — pure C++ (Crow):** whole backend in C++, one binary. More impressive ("entire backend is C++"), slightly more plumbing. Choose this only if you want that specific talking point.

> **Instruction to Claude Code:** default to the pybind11 + FastAPI route unless told otherwise. Keep all engine logic in `engine/`; the binding and API must contain **zero** algorithm code — only translation between JSON and C++ types.

---

## Part I — Why NO Contraction Hierarchies here (important — say this in interviews)

For k ≈ 2–12 friends, k plain Dijkstra runs over a single-city graph complete in well under a second. **CH only earns its complexity when you need millions of queries or a live "drag friends around and rescore in real time" experience.** Building CH here would be over-engineering. The clean design win: the aggregation logic in `meeting.cpp` is **independent of how distances are computed** — if you ever add CH as a phase-2 speed upgrade, you swap the `dijkstra()` call for `ch.query()` and *nothing else changes*. Mention this separation; it shows judgment.

---

## Part J — Build order (the milestones — do these IN ORDER)

Each milestone has an **acceptance test** — do not move on until it passes.

**M0 — Scaffold.** CMake + vcpkg + directory tree + empty CI. *Accept:* `cmake --build` succeeds on an empty `main`.

**M1 — Graph + loader.** CSR struct, libosmium loader, largest-CC filter, `build_graph` CLI. *Accept:* loading a small city prints sane node/edge counts; a spot-checked node has correct coordinates.

**M2 — Dijkstra + snapping.** One-to-many Dijkstra, grid snap, `query_cli` that takes two lat/lons and prints travel time. *Accept:* known short trip returns a plausible time; snapping a known address hits the right road.

**M3 — Correctness oracle.** GoogleTest + RapidCheck: on random small synthetic graphs, assert Dijkstra distances equal a brute-force Bellman-Ford/Floyd-Warshall baseline for 10,000 random pairs. *Accept:* fuzz suite green. **This is the trust anchor — do not skip.**

**M4 — Meeting engine.** Candidate loading (start with a static POI list, add Overpass later), `rankMeetingPoints`, utilitarian vs egalitarian, optional Pareto. *Accept:* `test_meeting.cpp` verifies sum/max on a hand-built 5-node graph with known answers.

**M5 — Serialization.** Save/load prebuilt graph so the server starts fast. *Accept:* load-from-blob produces byte-identical routing to load-from-pbf.

**M6 — API layer.** pybind11 binding + FastAPI (`/rank`, `/health`). *Accept:* `curl` a `/rank` request, get correct JSON.

**M7 — Frontend.** React + MapLibre + PMTiles basemap, draggable friend pins, fairness toggle, results panel, heat overlay. *Accept:* drop pins in browser → see ranked venues on the map.

**M8 — Benchmarks + README.** Google Benchmark on Dijkstra; README with the benchmark table and a "how it works" section. *Accept:* `README` shows real numbers.

**M9 — Dockerise + deploy.** Multi-stage Dockerfile, push graph blob to S3, deploy API to App Runner, frontend to Vercel, wire CORS. *Accept:* public URL works end-to-end from another machine.

**M10 (optional) — Overpass live venues + LLM explainer.** Pull real POIs by type; optional Claude call to explain "why this spot is fairest." *Accept:* live venue fetch works; explainer text renders.

---

## Part K — API keys you need (short list — this project is cheap)

| Service | Needed? | Key required? | Notes |
|---|---|---|---|
| **OpenStreetMap extract** (Geofabrik) | Yes | **No** | Free `.osm.pbf` download for your city/region. |
| **Overpass API** (candidate venues) | Optional (M10) | **No** | Free, rate-limited. Or use a static POI list first. |
| **Nominatim** (address → lat/lon geocoding) | Optional | **No** | Free public endpoint (respect usage policy) or self-host. |
| **PMTiles / Protomaps basemap** | Yes | **No** | Self-host the tile file → no tile-provider key. |
| **MapTiler / Mapbox** (alternative basemap) | Only if you skip PMTiles | **Yes (free tier)** | Only if you don't self-host tiles. |
| **AWS** (App Runner + S3) | Yes (for deploy) | **Yes** — your AWS access key/secret | You already have this. |
| **Anthropic Claude API** | Optional (M10 explainer) | **Yes** | Only if you add the LLM "why this spot" feature. |

**Bottom line:** the *core* project needs **zero paid API keys**. The only mandatory credential is your **AWS** account for deployment. Everything else is free/open, with the Claude key optional for the M10 flourish.

---

## Part L — Inputs YOU must provide (before/while building)

1. **Choose a city/region** and download its OSM extract (`.osm.pbf`) from Geofabrik. Start small (one metro area, not a whole country) — the meeting-point use case is inherently intra-city. Put it at `data/city.osm.pbf`.
2. **Decide the API route:** pybind11+FastAPI (recommended) or pure-C++ Crow. Tell Claude Code once.
3. **Pick candidate venue types** for v1 (e.g. `cafe`, `park`, `mall`) — hardcode a static list first, wire Overpass later.
4. **A basemap PMTiles file** for your region (Protomaps lets you extract one) or a MapTiler key.
5. **AWS credentials** configured locally (`aws configure`) for the deploy step.
6. *(Optional)* **Anthropic API key** in an env var if you do the M10 explainer.
7. **Runtime input (the user provides in the browser, not you):** the friend pin locations and the fairness toggle.

---

## Part M — Step-by-step: building this with Claude Code + Cursor from scratch

**Step 0 — Install the tools.**
- Install **Cursor** (the editor). Install **Node.js** (for the frontend) and a C++ toolchain (`clang`/`gcc`, `cmake`, `ninja`). Install **vcpkg**. Have **Docker** and the **AWS CLI** ready.
- In Cursor, open Claude Code (the agentic coding panel) and make sure it's using a capable model.

**Step 1 — Create the repo and drop in this plan.**
- `mkdir meeting-point-finder && cd it`, `git init`.
- Put **this file** in the repo root as `PLAN.md`. This is the single source of truth Claude Code will refer back to.

**Step 2 — Kick off with a scoping prompt (don't ask for everything at once).**
Give Claude Code something like:
> "Read `PLAN.md`. We are building the Fair Meeting-Point Finder. Start with **Milestone M0 only**: scaffold the exact repository structure from Part D, set up CMake + vcpkg with the dependencies listed in Part C, and a GitHub Actions CI that builds and runs an empty test. Do not implement any algorithms yet. When done, tell me how to build and run it."

**Step 3 — Work milestone by milestone.** For each M0→M9, use the same loop:
- **Prompt:** "Now implement Milestone **Mx** as specified in `PLAN.md` (Part J and the relevant spec section). Write the code, add the acceptance test, and run it."
- **Review:** actually read the diff in Cursor. Don't blindly accept.
- **Test:** make Claude Code run the acceptance test and show output.
- **Commit:** `git commit` after each green milestone. Small commits = easy rollback.
- **Never** let it jump ahead two milestones — one at a time keeps it honest and keeps *you* understanding.

**Step 4 — Enforce the correctness oracle early (M3).** Do not let the project reach the API stage before the RapidCheck fuzz-vs-brute-force suite is green. This is what makes an AI-built engine trustworthy.

**Step 5 — Turn on the sanitizers.** Ask: "Add a CMake build type `ASan` with `-fsanitize=address,undefined` and run the full test suite under it in CI." Fix anything it flags. In C++ this is your credibility signal.

**Step 6 — Build the frontend (M7).** Prompt: "Scaffold the React + Vite + MapLibre frontend per Part D. Draggable friend pins, a fairness toggle, a results panel, and a `/rank` fetch to the backend. Use the PMTiles basemap." Run it locally against the local API.

**Step 7 — Dockerise and deploy (M9).** Prompt: "Write a multi-stage Dockerfile that builds the C++ engine and serves the FastAPI app. Then give me the exact AWS App Runner + S3 steps to deploy, and the Vercel steps for the frontend." Do the AWS/Vercel clicks yourself (you know these).

**Step 8 — The interview-defense pass (the real deliverable).** After it works, run these prompts on *yourself*, not the code:
> "Quiz me on this codebase like a senior engineer. Ask me: why CSR over an adjacency list? Why integer seconds not floats? Why the `d > dist[u]` guard in Dijkstra? What's the difference between the utilitarian and egalitarian scores in the code, and where exactly is it? Why don't we need Contraction Hierarchies here, and what would change if we added it? What's a Pareto-dominated candidate?"
> Answer out loud. Any question you can't answer cold → have Claude Code explain that part until you own it. **The repo is evidence; your explanation is the deliverable.**

**Step 9 — Polish the README.** Benchmark table, an architecture diagram (reuse Part B), a "how it works" paragraph, a live demo link, and one honest line about the fuzz oracle and sanitizers. That README is what a recruiter skims first.

---

## Part N — The one-line resume entry this produces

> *Built a Fair Meeting-Point Finder: a C++20 routing engine (CSR graph from OpenStreetMap via libosmium, one-to-many Dijkstra) that computes fairness-optimal group meeting spots under utilitarian vs egalitarian objectives with a Pareto trade-off, verified by a RapidCheck fuzz oracle against a brute-force baseline and ASan/UBSan in CI, served via FastAPI + pybind11 and a React/MapLibre frontend, deployed on AWS.*

---

### Quick reference — the mental model to keep

> `friends[] → k × dijkstra() → distFrom[k][n]`, then for each candidate venue **sum vs max** across friends → best spot. Everything else (OSM loading, snapping, API, map) is plumbing around that one idea.
