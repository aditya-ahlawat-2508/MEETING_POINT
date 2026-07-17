#pragma once

#include <string>
#include <vector>

#include "mpf/graph.hpp"

namespace mpf {

enum class Fairness { Utilitarian, Egalitarian };

struct Candidate {
    NodeId node;
    float lat;
    float lon;
    std::string name;
};

struct ScoredCandidate {
    Candidate c;
    Weight score;                   // sum (Utilitarian) or max (Egalitarian) of perFriend
    std::vector<Weight> perFriend;  // one travel time per friend, same order as `friends`
};

// Runs one Dijkstra per friend, scores every candidate reachable from all
// of them, and returns them sorted best (lowest score) first. Candidates
// unreachable by at least one friend are dropped -- a fairness score is
// meaningless if someone literally can't get there.
std::vector<ScoredCandidate> rankMeetingPoints(const Graph& g, const std::vector<NodeId>& friends,
                                                const std::vector<Candidate>& candidates, Fairness mode);

struct ParetoCandidate {
    Candidate c;
    Weight sumScore;  // utilitarian objective
    Weight maxScore;  // egalitarian objective
    std::vector<Weight> perFriend;
};

// The genuine utilitarian/egalitarian trade-off menu (Part F5, optional):
// every reachable candidate not dominated by another (<= in both
// objectives, < in at least one) on the (sum, max) objective pair.
// O(candidates^2); fine for hundreds of venues.
std::vector<ParetoCandidate> paretoFront(const Graph& g, const std::vector<NodeId>& friends,
                                          const std::vector<Candidate>& candidates);

}  // namespace mpf
