#pragma once

#include <cstdint>
#include <limits>
#include <vector>

namespace mpf {

using NodeId = std::uint32_t;  // up to ~4B nodes; a city is well under 5M
using EdgeId = std::uint32_t;
using Weight = std::uint32_t;  // travel time in SECONDS (integer -- avoids float drift)

// Distance-array sentinel for "unreachable" (Part E2).
inline constexpr Weight kInfWeight = std::numeric_limits<Weight>::max();

// Sentinel for "no predecessor" in Dijkstra's optional parent[] array, and
// for "no node found" in the grid snap index (M2). Kept as its own named
// constant (rather than reusing kInfWeight) even though NodeId and Weight
// share a representation, so the two concepts stay textually distinct.
inline constexpr NodeId kNoNode = std::numeric_limits<NodeId>::max();

// CSR (compressed sparse row) graph. The out-edges of node u live in the
// half-open range [head[u], head[u+1]) into target/weight. This beats
// unordered_map<int, vector<Edge>> for routing workloads: contiguous
// memory gives cache locality, there's zero per-node heap allocation, and
// edge lookup is index arithmetic instead of pointer chasing.
struct Graph {
    std::vector<EdgeId> head;    // size = numNodes + 1
    std::vector<NodeId> target;  // size = numEdges
    std::vector<Weight> weight;  // size = numEdges

    // Geometry, needed for snapping + drawing.
    std::vector<float> lat;  // size = numNodes
    std::vector<float> lon;  // size = numNodes

    NodeId numNodes() const {
        return head.empty() ? 0 : static_cast<NodeId>(head.size() - 1);
    }
    EdgeId numEdges() const { return static_cast<EdgeId>(target.size()); }
};

// Great-circle distance between two lat/lon points, in meters. Shared by
// the OSM loader (edge weights, M1) and the grid snap index (M2).
double haversineMeters(float lat1, float lon1, float lat2, float lon2);

}  // namespace mpf
