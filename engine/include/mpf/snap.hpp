#pragma once

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "mpf/graph.hpp"

namespace mpf {

// Uniform spatial grid over a Graph's nodes, for near-O(1) "nearest node"
// lookups (Part E3): bucket nodes by rounded lat/lon, then at query time
// scan the query point's cell plus its 8 neighbours and take the closest
// node by haversine distance. Simpler than a k-d tree and enough here.
class GridIndex {
public:
    // cellSizeDegrees ~0.01 (~1.1km at the equator) by default -- big
    // enough that the 3x3 cell search reliably covers the default 2km
    // snap radius without bucketing so coarsely that cells get huge.
    explicit GridIndex(const Graph& g, double cellSizeDegrees = 0.01);

    // Nearest node to (lat, lon), or kNoNode if nothing lies within
    // maxRadiusMeters -- lets the caller report "no road nearby".
    NodeId snap(float lat, float lon, double maxRadiusMeters = 2000.0) const;

private:
    struct CellKey {
        std::int32_t row;
        std::int32_t col;
        bool operator==(const CellKey& other) const { return row == other.row && col == other.col; }
    };
    struct CellKeyHash {
        std::size_t operator()(const CellKey& k) const;
    };

    CellKey cellFor(float lat, float lon) const;

    const Graph& graph_;
    double cellSizeDegrees_;
    std::unordered_map<CellKey, std::vector<NodeId>, CellKeyHash> cells_;
};

}  // namespace mpf
