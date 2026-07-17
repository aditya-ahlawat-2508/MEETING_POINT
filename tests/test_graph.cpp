#include "mpf/graph.hpp"
#include "mpf/serialize.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>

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

// Serialization round-trip (Part J M5): saveGraph then loadGraph must
// reproduce every field exactly -- this is what "byte-identical routing"
// from a prebuilt blob depends on.
struct ScopedTempFile {
    std::filesystem::path path;
    ~ScopedTempFile() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

TEST(Serialize, RoundTripPreservesAllFields) {
    Graph g;
    g.head = {0, 2, 3, 3};
    g.target = {1, 2, 2};
    g.weight = {1, 5, 2};
    g.lat = {47.1f, 47.2f, 47.3f};
    g.lon = {9.5f, 9.6f, 9.7f};

    ScopedTempFile tmp{std::filesystem::temp_directory_path() / "mpf_test_serialize_roundtrip.bin"};
    mpf::saveGraph(g, tmp.path.string());
    const Graph loaded = mpf::loadGraph(tmp.path.string());

    EXPECT_EQ(loaded.head, g.head);
    EXPECT_EQ(loaded.target, g.target);
    EXPECT_EQ(loaded.weight, g.weight);
    EXPECT_EQ(loaded.lat, g.lat);
    EXPECT_EQ(loaded.lon, g.lon);
    EXPECT_EQ(loaded.numNodes(), g.numNodes());
    EXPECT_EQ(loaded.numEdges(), g.numEdges());
}

TEST(Serialize, LoadingMissingFileThrows) {
    EXPECT_THROW(mpf::loadGraph("/nonexistent/path/mpf_no_such_file.bin"), std::runtime_error);
}

TEST(Serialize, LoadingGarbageFileThrowsOnBadMagic) {
    ScopedTempFile tmp{std::filesystem::temp_directory_path() / "mpf_test_serialize_garbage.bin"};
    {
        std::ofstream out(tmp.path, std::ios::binary);
        out << "not a graph blob, just some text";
    }
    EXPECT_THROW(mpf::loadGraph(tmp.path.string()), std::runtime_error);
}

}  // namespace
