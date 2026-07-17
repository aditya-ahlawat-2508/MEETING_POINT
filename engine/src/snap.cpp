#include "mpf/snap.hpp"

#include <cmath>
#include <limits>

namespace mpf {

std::size_t GridIndex::CellKeyHash::operator()(const CellKey& k) const {
    std::size_t h = std::hash<std::int32_t>{}(k.row);
    h ^= std::hash<std::int32_t>{}(k.col) + 0x9e3779b9U + (h << 6) + (h >> 2);
    return h;
}

GridIndex::CellKey GridIndex::cellFor(float lat, float lon) const {
    return CellKey{
        static_cast<std::int32_t>(std::floor(static_cast<double>(lat) / cellSizeDegrees_)),
        static_cast<std::int32_t>(std::floor(static_cast<double>(lon) / cellSizeDegrees_)),
    };
}

GridIndex::GridIndex(const Graph& g, double cellSizeDegrees) : graph_(g), cellSizeDegrees_(cellSizeDegrees) {
    for (NodeId n = 0; n < g.numNodes(); ++n) {
        cells_[cellFor(g.lat[n], g.lon[n])].push_back(n);
    }
}

NodeId GridIndex::snap(float lat, float lon, double maxRadiusMeters) const {
    const CellKey center = cellFor(lat, lon);

    NodeId best = kNoNode;
    double bestDist = std::numeric_limits<double>::infinity();

    for (std::int32_t dRow = -1; dRow <= 1; ++dRow) {
        for (std::int32_t dCol = -1; dCol <= 1; ++dCol) {
            const CellKey key{center.row + dRow, center.col + dCol};
            const auto it = cells_.find(key);
            if (it == cells_.end()) continue;
            for (NodeId candidate : it->second) {
                const double d = haversineMeters(lat, lon, graph_.lat[candidate], graph_.lon[candidate]);
                if (d < bestDist) {
                    bestDist = d;
                    best = candidate;
                }
            }
        }
    }

    if (best == kNoNode || bestDist > maxRadiusMeters) return kNoNode;
    return best;
}

}  // namespace mpf
