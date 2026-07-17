#include "mpf/graph.hpp"

#include <gtest/gtest.h>

namespace {

using mpf::Graph;

TEST(Graph, EmptyGraphHasZeroNodesAndEdges) {
    Graph g;
    EXPECT_EQ(g.numNodes(), 0u);
    EXPECT_EQ(g.numEdges(), 0u);
}

TEST(Graph, NumNodesMatchesHeadSizeMinusOne) {
    Graph g;
    g.head = {0, 2, 3, 3};  // 3 nodes: node 0 has 2 out-edges, node 1 has 1, node 2 has 0
    g.target = {1, 2, 0};
    g.weight = {5, 7, 3};
    EXPECT_EQ(g.numNodes(), 3u);
    EXPECT_EQ(g.numEdges(), 3u);
}

TEST(Haversine, ZeroDistanceForIdenticalPoints) {
    EXPECT_NEAR(mpf::haversineMeters(47.14f, 9.52f, 47.14f, 9.52f), 0.0, 1e-6);
}

TEST(Haversine, KnownDistanceParisToLondonIsPlausible) {
    // Paris (48.8566, 2.3522) to London (51.5074, -0.1278): ~344 km great-circle.
    const double d = mpf::haversineMeters(48.8566f, 2.3522f, 51.5074f, -0.1278f);
    EXPECT_GT(d, 330000.0);
    EXPECT_LT(d, 360000.0);
}

TEST(Haversine, IsSymmetric) {
    const double ab = mpf::haversineMeters(47.14f, 9.52f, 47.20f, 9.60f);
    const double ba = mpf::haversineMeters(47.20f, 9.60f, 47.14f, 9.52f);
    EXPECT_NEAR(ab, ba, 1e-6);
}

}  // namespace
