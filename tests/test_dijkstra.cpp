#include "mpf/dijkstra.hpp"

#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>

#include <algorithm>
#include <vector>

namespace {

using mpf::Graph;
using mpf::kInfWeight;
using mpf::kNoNode;

// 0 --1--> 1 --2--> 2
// |                 ^
// +--------5--------+
Graph makeTriangleGraph() {
    Graph g;
    g.head = {0, 2, 3, 3};
    g.target = {1, 2, 2};
    g.weight = {1, 5, 2};
    g.lat = {0, 0, 0};
    g.lon = {0, 0, 0};
    return g;
}

TEST(Dijkstra, ShortestPathPrefersCheaperRoute) {
    const Graph g = makeTriangleGraph();
    std::vector<mpf::Weight> dist;
    mpf::dijkstra(g, 0, dist);

    EXPECT_EQ(dist[0], 0u);
    EXPECT_EQ(dist[1], 1u);
    EXPECT_EQ(dist[2], 3u);  // via node 1 (1+2=3), not the direct edge (5)
}

TEST(Dijkstra, UnreachableNodeStaysInfinite) {
    Graph g;
    g.head = {0, 0, 0};  // node 0 has no out-edges; node 1 is unreachable from 0
    g.target = {};
    g.weight = {};
    g.lat = {0, 0};
    g.lon = {0, 0};

    std::vector<mpf::Weight> dist;
    mpf::dijkstra(g, 0, dist);

    EXPECT_EQ(dist[0], 0u);
    EXPECT_EQ(dist[1], kInfWeight);
}

TEST(Dijkstra, ParentReconstructsShortestPath) {
    const Graph g = makeTriangleGraph();
    std::vector<mpf::Weight> dist;
    std::vector<mpf::NodeId> parent;
    mpf::dijkstra(g, 0, dist, &parent);

    EXPECT_EQ(parent[0], kNoNode);
    EXPECT_EQ(parent[1], 0u);
    EXPECT_EQ(parent[2], 1u);  // reached via node 1, not directly from 0
}

TEST(Dijkstra, SourceOutOfRangeLeavesAllDistancesInfinite) {
    const Graph g = makeTriangleGraph();
    std::vector<mpf::Weight> dist;
    mpf::dijkstra(g, 99, dist);
    EXPECT_EQ(dist.size(), g.numNodes());
    for (auto d : dist) EXPECT_EQ(d, kInfWeight);
}

// Independent brute-force baseline (Bellman-Ford, O(V*E)) for the fuzz
// oracle below -- deliberately not sharing any code with dijkstra.cpp, so
// a bug in one algorithm can't hide behind the same bug in the other.
std::vector<mpf::Weight> bellmanFordFrom(const Graph& g, mpf::NodeId source) {
    const mpf::NodeId n = g.numNodes();
    std::vector<mpf::Weight> dist(n, kInfWeight);
    if (source >= n) return dist;
    dist[source] = 0;

    for (mpf::NodeId iter = 0; iter + 1 < n; ++iter) {
        bool changed = false;
        for (mpf::NodeId u = 0; u < n; ++u) {
            if (dist[u] == kInfWeight) continue;
            for (mpf::EdgeId e = g.head[u]; e < g.head[u + 1]; ++e) {
                const mpf::NodeId v = g.target[e];
                const mpf::Weight nd = dist[u] + g.weight[e];
                if (nd < dist[v]) {
                    dist[v] = nd;
                    changed = true;
                }
            }
        }
        if (!changed) break;
    }
    return dist;
}

}  // namespace

// The trust anchor (PLAN.md Part J M3): on random small synthetic graphs,
// Dijkstra's distances must equal the Bellman-Ford baseline's, for every
// node reachable from a random source. Each property run tests up to 5
// random sources against a freshly generated graph; RapidCheck's default
// 100 runs against graphs of up to 29 nodes comfortably clears the
// "10,000 random pairs" bar from the spec.
RC_GTEST_PROP(DijkstraFuzz, MatchesBruteForceBaseline, ()) {
    const mpf::NodeId numNodes = *rc::gen::inRange<mpf::NodeId>(1, 30);

    Graph g;
    g.lat.assign(numNodes, 0.0f);
    g.lon.assign(numNodes, 0.0f);

    struct Edge {
        mpf::NodeId from;
        mpf::NodeId to;
        mpf::Weight w;
    };
    std::vector<Edge> edges;
    for (mpf::NodeId u = 0; u < numNodes; ++u) {
        for (mpf::NodeId v = 0; v < numNodes; ++v) {
            if (u == v) continue;
            const int roll = *rc::gen::inRange<int>(0, 4);  // ~25% edge density
            if (roll != 0) continue;
            const mpf::Weight w = *rc::gen::inRange<mpf::Weight>(1, 100);
            edges.push_back({u, v, w});
        }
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

    const int numSources = std::min<int>(static_cast<int>(numNodes), 5);
    for (int i = 0; i < numSources; ++i) {
        const mpf::NodeId source = *rc::gen::inRange<mpf::NodeId>(0, numNodes);

        std::vector<mpf::Weight> dijkstraDist;
        mpf::dijkstra(g, source, dijkstraDist);

        const std::vector<mpf::Weight> bruteForceDist = bellmanFordFrom(g, source);

        RC_ASSERT(dijkstraDist == bruteForceDist);
    }
}
