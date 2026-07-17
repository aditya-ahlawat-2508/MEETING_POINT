#pragma once

#include <string>

#include "mpf/graph.hpp"

namespace mpf {

// Binary save/load for a prebuilt Graph, so the server can skip
// re-parsing the OSM extract on every start (Part J M5). Format is a
// flat magic+version+counts header followed by raw CSR/geometry arrays
// -- no external serialization library, just contiguous reads/writes of
// the same POD vectors Graph already stores.
void saveGraph(const Graph& g, const std::string& path);

// Throws std::runtime_error on a missing file, bad magic, version
// mismatch, or truncated data.
Graph loadGraph(const std::string& path);

}  // namespace mpf
