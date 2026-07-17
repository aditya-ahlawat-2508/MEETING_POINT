#include "mpf/snap.hpp"

#include <gtest/gtest.h>

namespace {

using mpf::Graph;
using mpf::kNoNode;

// Three nodes roughly 1km apart along a line of latitude near Vaduz.
Graph makeThreeNodeGraph() {
    Graph g;
    g.head = {0, 0, 0, 0};
    g.target = {};
    g.weight = {};
    g.lat = {47.1400f, 47.1400f, 47.1400f};
    g.lon = {9.5200f, 9.5300f, 9.5400f};
    return g;
}

TEST(GridIndex, SnapsToExactNodeLocation) {
    const Graph g = makeThreeNodeGraph();
    const mpf::GridIndex grid(g);
    EXPECT_EQ(grid.snap(47.1400f, 9.5300f), 1u);
}

TEST(GridIndex, SnapsToNearestNodeNotJustFirst) {
    const Graph g = makeThreeNodeGraph();
    const mpf::GridIndex grid(g);
    // Closer to node 2 (9.5400) than to node 1 (9.5300).
    EXPECT_EQ(grid.snap(47.1400f, 9.5395f), 2u);
}

TEST(GridIndex, ReturnsNoNodeBeyondMaxRadius) {
    const Graph g = makeThreeNodeGraph();
    const mpf::GridIndex grid(g);
    // Antarctica: nowhere near any of the three test nodes.
    EXPECT_EQ(grid.snap(-75.0f, 0.0f, 2000.0), kNoNode);
}

TEST(GridIndex, EmptyGraphAlwaysReturnsNoNode) {
    Graph g;
    g.head = {0};
    const mpf::GridIndex grid(g);
    EXPECT_EQ(grid.snap(47.14f, 9.52f), kNoNode);
}

}  // namespace
