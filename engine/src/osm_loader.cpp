#include "mpf/osm_loader.hpp"

#include <osmium/handler.hpp>
#include <osmium/io/pbf_input.hpp>
#include <osmium/osm/entity_bits.hpp>
#include <osmium/osm/node.hpp>
#include <osmium/osm/way.hpp>
#include <osmium/visitor.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mpf {
namespace {

// Sentinel for "this raw node id was never a member of the largest
// connected component" -- distinct from Weight's kInfWeight even though
// they share a bit pattern, to keep the two concepts textually separate.
constexpr NodeId kUnmapped = std::numeric_limits<NodeId>::max();

struct WayInfo {
    std::vector<NodeId> nodes;  // dense internal ids, in way order
    double speedKmh = 0.0;
    bool forward = true;   // traversable node[i] -> node[i+1]
    bool backward = true;  // traversable node[i+1] -> node[i]
};

// Assumed free-flow speed per highway class, km/h -- PLAN.md Part F1's
// whitelist. footway/path/pedestrian are walking-speed and only kept when
// LoadOptions::includeFootways is set.
const std::unordered_map<std::string, double>& highwaySpeedsKmh() {
    static const std::unordered_map<std::string, double> table{
        {"motorway", 100.0},     {"trunk", 80.0},     {"primary", 65.0},
        {"secondary", 55.0},     {"tertiary", 45.0},  {"unclassified", 40.0},
        {"residential", 30.0},   {"living_street", 15.0}, {"service", 20.0},
        {"road", 30.0},          {"footway", 5.0},    {"path", 5.0},
        {"pedestrian", 5.0},
    };
    return table;
}

bool isFootwayClass(const std::string& highway) {
    return highway == "footway" || highway == "path" || highway == "pedestrian";
}

// Pass 1 (ways only): decides which ways are routable and assigns every
// node OSM id they touch a dense internal NodeId, in first-seen order.
class WayCollector : public osmium::handler::Handler {
public:
    explicit WayCollector(const LoadOptions& opts) : opts_(opts) {}

    void way(const osmium::Way& way) {
        const char* highway = way.tags().get_value_by_key("highway");
        if (!highway) return;
        const std::string highwayClass(highway);

        const auto& speeds = highwaySpeedsKmh();
        const auto speedIt = speeds.find(highwayClass);
        if (speedIt == speeds.end()) return;
        if (isFootwayClass(highwayClass) && !opts_.includeFootways) return;
        if (way.nodes().size() < 2) return;

        bool forward = true;
        bool backward = true;
        if (const char* onewayTag = way.tags().get_value_by_key("oneway")) {
            const std::string ow(onewayTag);
            if (ow == "yes" || ow == "true" || ow == "1") {
                backward = false;
            } else if (ow == "-1") {
                forward = false;
            }
        }

        WayInfo info;
        info.speedKmh = speedIt->second;
        info.forward = forward;
        info.backward = backward;
        info.nodes.reserve(way.nodes().size());
        for (const auto& wayNode : way.nodes()) {
            info.nodes.push_back(denseId(wayNode.ref()));
        }
        ways_.push_back(std::move(info));
    }

    const std::unordered_map<std::int64_t, NodeId>& osmToDense() const { return osmToDense_; }
    const std::vector<WayInfo>& ways() const { return ways_; }
    NodeId numRawNodes() const { return static_cast<NodeId>(osmToDense_.size()); }

private:
    NodeId denseId(std::int64_t osmId) {
        const auto [it, inserted] =
            osmToDense_.try_emplace(osmId, static_cast<NodeId>(osmToDense_.size()));
        return it->second;
    }

    const LoadOptions& opts_;
    std::unordered_map<std::int64_t, NodeId> osmToDense_;
    std::vector<WayInfo> ways_;
};

// Pass 2 (nodes only): fills in lat/lon for every node touched by a
// routable way, at the dense id WayCollector already assigned it.
class NodeCollector : public osmium::handler::Handler {
public:
    NodeCollector(const std::unordered_map<std::int64_t, NodeId>& osmToDense,
                  std::vector<float>& lat, std::vector<float>& lon)
        : osmToDense_(osmToDense), lat_(lat), lon_(lon) {}

    void node(const osmium::Node& node) {
        const auto it = osmToDense_.find(node.id());
        if (it == osmToDense_.end()) return;
        const auto loc = node.location();
        lat_[it->second] = static_cast<float>(loc.lat());
        lon_[it->second] = static_cast<float>(loc.lon());
    }

private:
    const std::unordered_map<std::int64_t, NodeId>& osmToDense_;
    std::vector<float>& lat_;
    std::vector<float>& lon_;
};

// Union-find for the largest-connected-component filter (Part F1): islands
// (nodes unreachable from the rest of the graph) break routing.
class DisjointSet {
public:
    explicit DisjointSet(NodeId n) : parent_(n), rank_(n, 0) {
        std::iota(parent_.begin(), parent_.end(), NodeId{0});
    }

    NodeId find(NodeId x) {
        while (parent_[x] != x) {
            parent_[x] = parent_[parent_[x]];
            x = parent_[x];
        }
        return x;
    }

    void unite(NodeId a, NodeId b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (rank_[a] < rank_[b]) std::swap(a, b);
        parent_[b] = a;
        if (rank_[a] == rank_[b]) ++rank_[a];
    }

private:
    std::vector<NodeId> parent_;
    std::vector<std::uint8_t> rank_;
};

Weight edgeWeight(double lengthMeters, double speedKmh) {
    const double speedMetersPerSecond = speedKmh * 1000.0 / 3600.0;
    const double seconds = lengthMeters / speedMetersPerSecond;
    return static_cast<Weight>(std::max(1.0, std::round(seconds)));
}

struct RawEdge {
    NodeId from;
    NodeId to;
    Weight w;
};

}  // namespace

Graph load_from_pbf(const std::string& path, const LoadOptions& opts) {
    WayCollector wayCollector(opts);
    {
        osmium::io::Reader reader{path, osmium::osm_entity_bits::way};
        osmium::apply(reader, wayCollector);
        reader.close();
    }

    const NodeId numRawNodes = wayCollector.numRawNodes();
    if (numRawNodes == 0) {
        throw std::runtime_error("load_from_pbf: no routable ways found in " + path);
    }

    std::vector<float> rawLat(numRawNodes, 0.0f);
    std::vector<float> rawLon(numRawNodes, 0.0f);
    {
        NodeCollector nodeCollector(wayCollector.osmToDense(), rawLat, rawLon);
        osmium::io::Reader reader{path, osmium::osm_entity_bits::node};
        osmium::apply(reader, nodeCollector);
        reader.close();
    }

    // Expand ways into directed (u, v, weight) edges now that endpoint
    // coordinates are known.
    std::vector<RawEdge> rawEdges;
    for (const auto& way : wayCollector.ways()) {
        for (std::size_t i = 0; i + 1 < way.nodes.size(); ++i) {
            const NodeId u = way.nodes[i];
            const NodeId v = way.nodes[i + 1];
            const double length = haversineMeters(rawLat[u], rawLon[u], rawLat[v], rawLon[v]);
            const Weight w = edgeWeight(length, way.speedKmh);
            if (way.forward) rawEdges.push_back({u, v, w});
            if (way.backward) rawEdges.push_back({v, u, w});
        }
    }

    DisjointSet dsu(numRawNodes);
    for (const auto& e : rawEdges) dsu.unite(e.from, e.to);

    std::unordered_map<NodeId, std::size_t> componentSize;
    for (NodeId n = 0; n < numRawNodes; ++n) {
        ++componentSize[dsu.find(n)];
    }
    NodeId largestRoot = 0;
    std::size_t largestSize = 0;
    for (const auto& [root, size] : componentSize) {
        if (size > largestSize) {
            largestSize = size;
            largestRoot = root;
        }
    }

    std::vector<NodeId> remap(numRawNodes, kUnmapped);
    NodeId numNodes = 0;
    for (NodeId n = 0; n < numRawNodes; ++n) {
        if (dsu.find(n) == largestRoot) remap[n] = numNodes++;
    }

    Graph g;
    g.lat.resize(numNodes);
    g.lon.resize(numNodes);
    for (NodeId n = 0; n < numRawNodes; ++n) {
        if (remap[n] != kUnmapped) {
            g.lat[remap[n]] = rawLat[n];
            g.lon[remap[n]] = rawLon[n];
        }
    }

    std::vector<RawEdge> keptEdges;
    keptEdges.reserve(rawEdges.size());
    for (const auto& e : rawEdges) {
        if (remap[e.from] != kUnmapped && remap[e.to] != kUnmapped) {
            keptEdges.push_back({remap[e.from], remap[e.to], e.w});
        }
    }

    // Build CSR: count out-degree per node -> prefix-sum into head -> fill
    // target/weight via a per-node write cursor (Part F1).
    g.head.assign(static_cast<std::size_t>(numNodes) + 1, 0);
    for (const auto& e : keptEdges) ++g.head[e.from + 1];
    for (NodeId n = 0; n < numNodes; ++n) g.head[n + 1] += g.head[n];

    g.target.resize(keptEdges.size());
    g.weight.resize(keptEdges.size());
    std::vector<EdgeId> cursor(g.head.begin(), g.head.end() - 1);
    for (const auto& e : keptEdges) {
        const EdgeId pos = cursor[e.from]++;
        g.target[pos] = e.to;
        g.weight[pos] = e.w;
    }

    return g;
}

}  // namespace mpf
