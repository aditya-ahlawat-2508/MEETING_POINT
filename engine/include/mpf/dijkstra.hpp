#pragma once

#include <vector>

#include "mpf/graph.hpp"

namespace mpf {

// One-to-many Dijkstra: fills dist[v] = shortest travel time (seconds)
// from source to v for every reachable v; unreachable nodes are left at
// kInfWeight. dist is assign-reset (not reallocated) so callers running k
// searches -- one per friend, see meeting.hpp -- can reuse the same
// buffer across calls. parent[v], if requested, is the predecessor of v
// on its shortest path from source (kNoNode for source itself and for
// unreached nodes); needed only for path reconstruction/drawing.
void dijkstra(const Graph& g, NodeId source, std::vector<Weight>& dist,
              std::vector<NodeId>* parent = nullptr);

}  // namespace mpf
