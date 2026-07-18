// pybind11 -> exposes the engine to Python (M6). Zero algorithm code:
// this file only snaps lat/lons onto the graph via mpf::GridIndex,
// calls into engine/ for the actual pathfinding and scoring, and
// reshapes the result into plain Python types for FastAPI to serialize.

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "mpf/graph.hpp"
#include "mpf/meeting.hpp"
#include "mpf/osm_loader.hpp"
#include "mpf/serialize.hpp"
#include "mpf/snap.hpp"

namespace py = pybind11;

namespace {

bool endsWith(const std::string& s, const std::string& suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

mpf::Fairness parseFairness(const std::string& s) {
    if (s == "utilitarian") return mpf::Fairness::Utilitarian;
    if (s == "egalitarian") return mpf::Fairness::Egalitarian;
    throw std::invalid_argument("fairness must be \"utilitarian\" or \"egalitarian\", got: " + s);
}

// Owns the loaded Graph and a GridIndex over it. Deliberately
// non-copyable/movable: GridIndex holds a reference to graph_, so this
// object must never relocate after construction. pybind11 heap-allocates
// it once via std::make_unique (py::init<...>()) and only ever hands
// Python a pointer to that fixed address, so this invariant holds.
class EngineHandle {
public:
    explicit EngineHandle(const std::string& path)
        : graph_(endsWith(path, ".bin") ? mpf::loadGraph(path) : mpf::load_from_pbf(path)), grid_(graph_) {}

    EngineHandle(const EngineHandle&) = delete;
    EngineHandle& operator=(const EngineHandle&) = delete;
    EngineHandle(EngineHandle&&) = delete;
    EngineHandle& operator=(EngineHandle&&) = delete;

    py::dict health() const {
        py::dict d;
        d["status"] = "ok";
        d["nodes"] = graph_.numNodes();
        d["edges"] = graph_.numEdges();
        return d;
    }

    py::dict rank(const std::vector<std::pair<float, float>>& friendLatLons,
                  const std::vector<std::tuple<float, float, std::string>>& candidateLatLonNames,
                  const std::string& fairnessStr, int maxResults) const {
        const mpf::Fairness fairness = parseFairness(fairnessStr);

        std::vector<mpf::NodeId> friendNodes;
        py::list unreachableFriends;
        friendNodes.reserve(friendLatLons.size());
        for (std::size_t i = 0; i < friendLatLons.size(); ++i) {
            const auto [lat, lon] = friendLatLons[i];
            const mpf::NodeId n = grid_.snap(lat, lon);
            if (n == mpf::kNoNode) {
                py::dict entry;
                entry["index"] = i;
                entry["lat"] = lat;
                entry["lon"] = lon;
                unreachableFriends.append(entry);
                continue;
            }
            friendNodes.push_back(n);
        }

        std::vector<mpf::Candidate> candidates;
        candidates.reserve(candidateLatLonNames.size());
        for (const auto& [lat, lon, name] : candidateLatLonNames) {
            const mpf::NodeId n = grid_.snap(lat, lon);
            if (n == mpf::kNoNode) continue;  // candidate itself isn't near the road network
            candidates.push_back(mpf::Candidate{n, lat, lon, name});
        }

        py::list results;
        if (!friendNodes.empty() && !candidates.empty()) {
            auto scored = mpf::rankMeetingPoints(graph_, friendNodes, candidates, fairness);
            if (maxResults > 0 && static_cast<int>(scored.size()) > maxResults) {
                scored.resize(static_cast<std::size_t>(maxResults));
            }
            for (const auto& sc : scored) {
                py::dict entry;
                entry["name"] = sc.c.name;
                entry["lat"] = sc.c.lat;
                entry["lon"] = sc.c.lon;
                entry["score_seconds"] = sc.score;
                entry["per_friend_seconds"] = sc.perFriend;
                results.append(entry);
            }
        }

        py::dict response;
        response["results"] = results;
        response["unreachable_friends"] = unreachableFriends;
        return response;
    }

private:
    mpf::Graph graph_;
    mpf::GridIndex grid_;
};

}  // namespace

PYBIND11_MODULE(mpf_py, m) {
    m.doc() = "Fair Meeting-Point Finder engine bindings";

    py::class_<EngineHandle>(m, "EngineHandle")
        .def(py::init<const std::string&>(), py::arg("path"))
        .def("health", &EngineHandle::health)
        .def("rank", &EngineHandle::rank, py::arg("friends"), py::arg("candidates"), py::arg("fairness"),
             py::arg("max_results") = 10);
}
