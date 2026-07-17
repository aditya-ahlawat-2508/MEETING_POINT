// query_cli: command-line meeting-point query for testing.
// Takes two lat/lons and prints travel time (M2); grows into full
// rankMeetingPoints queries once the meeting engine lands (M4).

#include "mpf/graph.hpp"
#include "mpf/dijkstra.hpp"
#include "mpf/snap.hpp"

int main() {
    // TODO(M2): parse argv for --graph, --from lat,lon --to lat,lon;
    // snap both points, run dijkstra, print seconds.
    return 0;
}
