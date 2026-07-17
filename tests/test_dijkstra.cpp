#include "mpf/dijkstra.hpp"

#include <gtest/gtest.h>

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

}  // namespace
