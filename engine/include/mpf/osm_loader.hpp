#pragma once

#include <string>

#include "mpf/graph.hpp"

namespace mpf {

struct LoadOptions {
    // Also route over footway/path/pedestrian ways (walking profile).
    // Off by default -- the driving whitelist from PLAN.md Part F1.
    bool includeFootways = false;
};

// Streams an OSM .pbf extract into a routable CSR graph:
//   - keeps only routable highway=* ways (Part F1 whitelist)
//   - adds edges in both directions unless oneway=yes/-1
//   - edge weight = haversine length / per-highway-class speed, in whole seconds
//   - restricts the result to the largest connected component (islands
//     break routing)
// Throws std::runtime_error if the file can't be read or contains no
// routable ways.
Graph load_from_pbf(const std::string& path, const LoadOptions& opts = {});

}  // namespace mpf
