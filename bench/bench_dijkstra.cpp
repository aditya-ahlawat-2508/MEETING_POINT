// Google Benchmark on one-to-many Dijkstra (Part J M8). Two benchmarks:
// a synthetic sparse random graph swept across sizes (no external data
// needed), and the real Liechtenstein city graph (path via the
// MPF_BENCH_GRAPH env var, since data/ is gitignored).

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "mpf/dijkstra.hpp"
#include "mpf/osm_loader.hpp"
#include "mpf/serialize.hpp"

namespace {

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Sparse random directed graph (~4 out-edges/node average), built once
// per requested size and cached -- mirrors real road-network sparsity
// far better than a dense graph would.
const mpf::Graph& syntheticGraph(mpf::NodeId numNodes) {
    static std::vector<std::pair<mpf::NodeId, mpf::Graph>> cache;
    for (const auto& [n, g] : cache) {
        if (n == numNodes) return g;
    }

    mpf::Graph g;
    g.lat.assign(numNodes, 0.0f);
    g.lon.assign(numNodes, 0.0f);

    std::mt19937 rng(42);
    std::uniform_int_distribution<mpf::NodeId> nodeDist(0, numNodes - 1);
    std::uniform_int_distribution<mpf::Weight> weightDist(1, 200);

    struct Edge {
        mpf::NodeId from;
        mpf::NodeId to;
        mpf::Weight w;
    };
    std::vector<Edge> edges;
    const std::size_t targetEdges = static_cast<std::size_t>(numNodes) * 4;
    edges.reserve(targetEdges);
    for (std::size_t i = 0; i < targetEdges; ++i) {
        edges.push_back({nodeDist(rng), nodeDist(rng), weightDist(rng)});
    }
    std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) { return a.from < b.from; });

    g.head.assign(static_cast<std::size_t>(numNodes) + 1, 0);
    for (const auto& e : edges) ++g.head[e.from + 1];
    for (mpf::NodeId n = 0; n < numNodes; ++n) g.head[n + 1] += g.head[n];
    g.target.resize(edges.size());
    g.weight.resize(edges.size());
    std::vector<mpf::EdgeId> cursor(g.head.begin(), g.head.end() - 1);
    for (const auto& e : edges) {
        const mpf::EdgeId pos = cursor[e.from]++;
        g.target[pos] = e.to;
        g.weight[pos] = e.w;
    }

    cache.emplace_back(numNodes, std::move(g));
    return cache.back().second;
}

}  // namespace

static void BM_DijkstraSynthetic(benchmark::State& state) {
    const auto numNodes = static_cast<mpf::NodeId>(state.range(0));
    const mpf::Graph& g = syntheticGraph(numNodes);
    std::mt19937 rng(123);
    std::uniform_int_distribution<mpf::NodeId> dist(0, numNodes - 1);

    std::vector<mpf::Weight> distOut;
    for (auto _ : state) {
        const mpf::NodeId source = dist(rng);
        mpf::dijkstra(g, source, distOut);
        benchmark::DoNotOptimize(distOut.data());
    }
    state.counters["nodes"] = static_cast<double>(g.numNodes());
    state.counters["edges"] = static_cast<double>(g.numEdges());
}
BENCHMARK(BM_DijkstraSynthetic)->Arg(1000)->Arg(10000)->Arg(100000)->Unit(benchmark::kMicrosecond);

static void BM_DijkstraRealCity(benchmark::State& state) {
    const char* path = std::getenv("MPF_BENCH_GRAPH");
    if (!path) {
        state.SkipWithError(
            "set MPF_BENCH_GRAPH=data/city.graph.bin (or a .osm.pbf) to run this benchmark");
        return;
    }
    const std::string p(path);
    static const mpf::Graph g = endsWith(p, ".bin") ? mpf::loadGraph(p) : mpf::load_from_pbf(p);

    std::mt19937 rng(7);
    std::uniform_int_distribution<mpf::NodeId> dist(0, g.numNodes() - 1);

    std::vector<mpf::Weight> distOut;
    for (auto _ : state) {
        const mpf::NodeId source = dist(rng);
        mpf::dijkstra(g, source, distOut);
        benchmark::DoNotOptimize(distOut.data());
    }
    state.counters["nodes"] = static_cast<double>(g.numNodes());
    state.counters["edges"] = static_cast<double>(g.numEdges());
}
BENCHMARK(BM_DijkstraRealCity)->Unit(benchmark::kMicrosecond);
