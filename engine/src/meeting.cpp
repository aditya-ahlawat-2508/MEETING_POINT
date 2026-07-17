#include "mpf/meeting.hpp"

#include "mpf/dijkstra.hpp"

#include <algorithm>
#include <optional>

namespace mpf {
namespace {

// Runs one Dijkstra per friend and, for each candidate, gathers the
// per-friend travel times -- std::nullopt for candidates unreachable
// from at least one friend. Shared by rankMeetingPoints and paretoFront
// so the k-Dijkstra sweep only happens once per call.
std::vector<std::optional<std::vector<Weight>>> perCandidateDistances(
    const Graph& g, const std::vector<NodeId>& friends, const std::vector<Candidate>& candidates) {
    std::vector<std::vector<Weight>> distFrom(friends.size());
    for (std::size_t i = 0; i < friends.size(); ++i) {
        dijkstra(g, friends[i], distFrom[i]);
    }

    std::vector<std::optional<std::vector<Weight>>> result(candidates.size());
    for (std::size_t c = 0; c < candidates.size(); ++c) {
        const NodeId v = candidates[c].node;
        std::vector<Weight> perFriend(friends.size());
        bool reachable = true;
        for (std::size_t i = 0; i < friends.size(); ++i) {
            const Weight d = (v < distFrom[i].size()) ? distFrom[i][v] : kInfWeight;
            if (d == kInfWeight) {
                reachable = false;
                break;
            }
            perFriend[i] = d;
        }
        if (reachable) result[c] = std::move(perFriend);
    }
    return result;
}

Weight aggregate(const std::vector<Weight>& perFriend, Fairness mode) {
    if (mode == Fairness::Utilitarian) {
        Weight sum = 0;
        for (Weight w : perFriend) sum += w;
        return sum;
    }
    return *std::max_element(perFriend.begin(), perFriend.end());
}

}  // namespace

std::vector<ScoredCandidate> rankMeetingPoints(const Graph& g, const std::vector<NodeId>& friends,
                                                const std::vector<Candidate>& candidates, Fairness mode) {
    const auto distances = perCandidateDistances(g, friends, candidates);

    std::vector<ScoredCandidate> results;
    results.reserve(candidates.size());
    for (std::size_t c = 0; c < candidates.size(); ++c) {
        if (!distances[c]) continue;
        results.push_back({candidates[c], aggregate(*distances[c], mode), *distances[c]});
    }

    std::sort(results.begin(), results.end(),
              [](const ScoredCandidate& a, const ScoredCandidate& b) { return a.score < b.score; });
    return results;
}

std::vector<ParetoCandidate> paretoFront(const Graph& g, const std::vector<NodeId>& friends,
                                          const std::vector<Candidate>& candidates) {
    const auto distances = perCandidateDistances(g, friends, candidates);

    std::vector<ParetoCandidate> reachable;
    for (std::size_t c = 0; c < candidates.size(); ++c) {
        if (!distances[c]) continue;
        reachable.push_back({candidates[c], aggregate(*distances[c], Fairness::Utilitarian),
                              aggregate(*distances[c], Fairness::Egalitarian), *distances[c]});
    }

    std::vector<ParetoCandidate> front;
    for (std::size_t i = 0; i < reachable.size(); ++i) {
        bool dominated = false;
        for (std::size_t j = 0; j < reachable.size(); ++j) {
            if (i == j) continue;
            const auto& a = reachable[i];
            const auto& b = reachable[j];
            const bool bLessEqualBoth = b.sumScore <= a.sumScore && b.maxScore <= a.maxScore;
            const bool bStrictlyBetter = b.sumScore < a.sumScore || b.maxScore < a.maxScore;
            if (bLessEqualBoth && bStrictlyBetter) {
                dominated = true;
                break;
            }
        }
        if (!dominated) front.push_back(reachable[i]);
    }
    return front;
}

}  // namespace mpf
