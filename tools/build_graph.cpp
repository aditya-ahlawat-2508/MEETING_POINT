// build_graph: reads data/city.osm.pbf -> writes data/city.graph.bin
// Real implementation lands in M1 (loader) + M5 (serialization).

#include "mpf/graph.hpp"
#include "mpf/osm_loader.hpp"
#include "mpf/serialize.hpp"

int main() {
    // TODO(M1): parse argv for input .pbf / output .bin paths, call
    // mpf::load_from_pbf(...) and mpf::saveGraph(...).
    return 0;
}
