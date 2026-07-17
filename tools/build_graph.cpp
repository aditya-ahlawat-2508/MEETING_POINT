// build_graph: reads an .osm.pbf, prints node/edge counts, and optionally
// spot-checks the loader by finding the nearest graph node to a given
// lat/lon (M1 acceptance test). Serialization to city.graph.bin lands
// in M5.

#include "mpf/graph.hpp"
#include "mpf/osm_loader.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <limits>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <city.osm.pbf> [--nearest <lat> <lon>]\n", argv[0]);
        return 1;
    }

    try {
        const mpf::Graph g = mpf::load_from_pbf(argv[1]);
        std::printf("nodes: %u\n", g.numNodes());
        std::printf("edges: %u\n", g.numEdges());

        if (argc >= 5 && std::string(argv[2]) == "--nearest") {
            const float lat = std::strtof(argv[3], nullptr);
            const float lon = std::strtof(argv[4], nullptr);

            mpf::NodeId best = 0;
            double bestDist = std::numeric_limits<double>::infinity();
            for (mpf::NodeId n = 0; n < g.numNodes(); ++n) {
                const double d = mpf::haversineMeters(lat, lon, g.lat[n], g.lon[n]);
                if (d < bestDist) {
                    bestDist = d;
                    best = n;
                }
            }
            std::printf("nearest node: id=%u lat=%f lon=%f distance_m=%.1f\n", best, g.lat[best],
                        g.lon[best], bestDist);
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }

    return 0;
}
