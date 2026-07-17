#include "mpf/serialize.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace mpf {
namespace {

constexpr char kMagic[4] = {'M', 'P', 'F', 'G'};
constexpr std::uint32_t kVersion = 1;

template <typename T>
void writeVector(std::ofstream& out, const std::vector<T>& v) {
    out.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(T)));
}

template <typename T>
void readVector(std::ifstream& in, std::vector<T>& v, std::size_t count) {
    v.resize(count);
    in.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(count * sizeof(T)));
}

}  // namespace

void saveGraph(const Graph& g, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("saveGraph: cannot open " + path + " for writing");

    out.write(kMagic, sizeof(kMagic));
    out.write(reinterpret_cast<const char*>(&kVersion), sizeof(kVersion));

    const std::uint32_t numNodes = g.numNodes();
    const std::uint32_t numEdges = g.numEdges();
    out.write(reinterpret_cast<const char*>(&numNodes), sizeof(numNodes));
    out.write(reinterpret_cast<const char*>(&numEdges), sizeof(numEdges));

    writeVector(out, g.head);
    writeVector(out, g.target);
    writeVector(out, g.weight);
    writeVector(out, g.lat);
    writeVector(out, g.lon);

    if (!out) throw std::runtime_error("saveGraph: write failed for " + path);
}

Graph loadGraph(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("loadGraph: cannot open " + path + " for reading");

    char magic[4];
    in.read(magic, sizeof(magic));
    if (!in || std::memcmp(magic, kMagic, sizeof(kMagic)) != 0) {
        throw std::runtime_error("loadGraph: bad magic in " + path + " -- not a graph blob");
    }

    std::uint32_t version = 0;
    in.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!in || version != kVersion) {
        throw std::runtime_error("loadGraph: unsupported version in " + path);
    }

    std::uint32_t numNodes = 0;
    std::uint32_t numEdges = 0;
    in.read(reinterpret_cast<char*>(&numNodes), sizeof(numNodes));
    in.read(reinterpret_cast<char*>(&numEdges), sizeof(numEdges));

    Graph g;
    readVector(in, g.head, static_cast<std::size_t>(numNodes) + 1);
    readVector(in, g.target, numEdges);
    readVector(in, g.weight, numEdges);
    readVector(in, g.lat, numNodes);
    readVector(in, g.lon, numNodes);

    if (!in) throw std::runtime_error("loadGraph: truncated/corrupt file " + path);

    return g;
}

}  // namespace mpf
