// query_cli: command-line meeting-point query for testing. Snaps two
// lat/lons onto the road graph and prints the shortest travel time
// between them (M2 acceptance test). Grows into full rankMeetingPoints
// queries once the meeting engine lands (M4).

#include "mpf/dijkstra.hpp"
#include "mpf/graph.hpp"
#include "mpf/osm_loader.hpp"
#include "mpf/snap.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 6) {
        std::fprintf(stderr, "usage: %s <city.osm.pbf> <lat1> <lon1> <lat2> <lon2>\n", argv[0]);
        return 1;
    }

    try {
        const mpf::Graph g = mpf::load_from_pbf(argv[1]);
        const float lat1 = std::strtof(argv[2], nullptr);
        const float lon1 = std::strtof(argv[3], nullptr);
        const float lat2 = std::strtof(argv[4], nullptr);
        const float lon2 = std::strtof(argv[5], nullptr);

        const mpf::GridIndex grid(g);
        const mpf::NodeId src = grid.snap(lat1, lon1);
        const mpf::NodeId dst = grid.snap(lat2, lon2);

        if (src == mpf::kNoNode || dst == mpf::kNoNode) {
            std::fprintf(stderr, "error: no road within snap radius of one of the given points\n");
            return 1;
        }
        std::printf("snapped source: node %u (%.6f, %.6f)\n", src, g.lat[src], g.lon[src]);
        std::printf("snapped target: node %u (%.6f, %.6f)\n", dst, g.lat[dst], g.lon[dst]);

        std::vector<mpf::Weight> dist;
        mpf::dijkstra(g, src, dist);

        if (dist[dst] == mpf::kInfWeight) {
            std::printf("travel time: unreachable\n");
            return 1;
        }
        std::printf("travel time: %u seconds (%.1f minutes)\n", dist[dst], dist[dst] / 60.0);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }

    return 0;
}
