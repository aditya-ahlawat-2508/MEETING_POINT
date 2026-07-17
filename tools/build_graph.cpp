// build_graph: loads a graph (from a .osm.pbf, or from a prebuilt
// .graph.bin -- picked by file extension), prints node/edge counts, and
// optionally writes a serialized city.graph.bin (M5) and/or spot-checks
// the loader by finding the nearest graph node to a given lat/lon (M1
// acceptance test). Loading the same city from both formats and diffing
// their --nearest output is the M5 "byte-identical routing" check.

#include "mpf/graph.hpp"
#include "mpf/osm_loader.hpp"
#include "mpf/serialize.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <limits>
#include <string>

namespace {

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr,
                      "usage: %s <city.osm.pbf | city.graph.bin> [--out <city.graph.bin>] "
                      "[--nearest <lat> <lon>]\n",
                      argv[0]);
        return 1;
    }

    try {
        const std::string inputPath = argv[1];
        const mpf::Graph g =
            endsWith(inputPath, ".bin") ? mpf::loadGraph(inputPath) : mpf::load_from_pbf(inputPath);

        std::printf("nodes: %u\n", g.numNodes());
        std::printf("edges: %u\n", g.numEdges());

        for (int i = 2; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--out" && i + 1 < argc) {
                mpf::saveGraph(g, argv[i + 1]);
                std::printf("wrote: %s\n", argv[i + 1]);
                ++i;
            } else if (arg == "--nearest" && i + 2 < argc) {
                const float lat = std::strtof(argv[i + 1], nullptr);
                const float lon = std::strtof(argv[i + 2], nullptr);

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
                i += 2;
            }
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }

    return 0;
}
