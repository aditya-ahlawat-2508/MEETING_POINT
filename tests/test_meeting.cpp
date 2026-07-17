#include "mpf/meeting.hpp"

#include <gtest/gtest.h>

namespace {

using mpf::Candidate;
using mpf::Fairness;
using mpf::Graph;

// 5 nodes: two candidate venues (0 = "Uneven", 4 = "Balanced") and three
// friends (1, 2, 3), built so utilitarian and egalitarian genuinely
// disagree on which venue is "best". Both candidates connect to all
// three friends, so the true shortest path for friend3 -> Uneven is NOT
// the direct edge (100) but the shortcut 3->4->1->0 (40+40+5 = 85) --
// verified against mpf::dijkstra itself, since hand-tracing a 5-node
// graph's shortest paths is exactly the kind of thing that's easy to get
// subtly wrong.
//
//   friend1(1) --5--  \                    / --40-- friend1(1)
//   friend2(2) --5--   0 "Uneven"     "Balanced" 4 --40-- friend2(2)
//   friend3(3) --100-- /                    \ --40-- friend3(3)
//
// Uneven:   perFriend = [5, 5, 85]    sum = 95    max = 85   (mostly great, one so-so)
// Balanced: perFriend = [40, 40, 40]  sum = 120   max = 40   (fine for everyone)
Graph makeUnevenVsBalancedGraph() {
    Graph g;
    g.head = {0, 3, 5, 7, 9, 12};
    g.target = {
        1, 2, 3,  // from 0: Uneven -> friends
        0, 4,     // from 1
        0, 4,     // from 2
        0, 4,     // from 3
        1, 2, 3,  // from 4: Balanced -> friends
    };
    g.weight = {
        5, 5, 100,  // 0 -> 1,2,3
        5, 40,      // 1 -> 0,4
        5, 40,      // 2 -> 0,4
        100, 40,    // 3 -> 0,4
        40, 40, 40, // 4 -> 1,2,3
    };
    g.lat.assign(5, 0.0f);
    g.lon.assign(5, 0.0f);
    return g;
}

std::vector<Candidate> makeCandidates() {
    return {
        Candidate{0, 0.0f, 0.0f, "Uneven"},
        Candidate{4, 0.0f, 0.0f, "Balanced"},
    };
}

TEST(Meeting, UtilitarianPrefersLowerTotalEvenIfUnfair) {
    const Graph g = makeUnevenVsBalancedGraph();
    const std::vector<mpf::NodeId> friends = {1, 2, 3};
    const auto results = mpf::rankMeetingPoints(g, friends, makeCandidates(), Fairness::Utilitarian);

    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].c.name, "Uneven");
    EXPECT_EQ(results[0].score, 95u);
    EXPECT_EQ(results[1].c.name, "Balanced");
    EXPECT_EQ(results[1].score, 120u);
}

TEST(Meeting, EgalitarianPrefersLowerWorstCase) {
    const Graph g = makeUnevenVsBalancedGraph();
    const std::vector<mpf::NodeId> friends = {1, 2, 3};
    const auto results = mpf::rankMeetingPoints(g, friends, makeCandidates(), Fairness::Egalitarian);

    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].c.name, "Balanced");
    EXPECT_EQ(results[0].score, 40u);
    EXPECT_EQ(results[1].c.name, "Uneven");
    EXPECT_EQ(results[1].score, 85u);
}

TEST(Meeting, PerFriendTimesMatchIndividualDijkstraDistances) {
    const Graph g = makeUnevenVsBalancedGraph();
    const std::vector<mpf::NodeId> friends = {1, 2, 3};
    const auto results = mpf::rankMeetingPoints(g, friends, makeCandidates(), Fairness::Utilitarian);

    const auto& uneven = results[0];
    ASSERT_EQ(uneven.perFriend.size(), 3u);
    EXPECT_EQ(uneven.perFriend[0], 5u);   // friend 1 -> Uneven, direct edge
    EXPECT_EQ(uneven.perFriend[1], 5u);   // friend 2 -> Uneven, direct edge
    EXPECT_EQ(uneven.perFriend[2], 85u);  // friend 3 -> Uneven, via the 3->4->1->0 shortcut
}

TEST(Meeting, UnreachableCandidateIsDropped) {
    Graph g;
    g.head = {0, 0, 0};  // two isolated nodes, no edges
    g.target = {};
    g.weight = {};
    g.lat = {0, 0};
    g.lon = {0, 0};

    const std::vector<mpf::NodeId> friends = {0};
    const std::vector<Candidate> candidates = {{1, 0.0f, 0.0f, "Unreachable"}};
    const auto results = mpf::rankMeetingPoints(g, friends, candidates, Fairness::Utilitarian);

    EXPECT_TRUE(results.empty());
}

TEST(Meeting, ParetoFrontKeepsBothWhenNeitherDominates) {
    const Graph g = makeUnevenVsBalancedGraph();
    const std::vector<mpf::NodeId> friends = {1, 2, 3};
    const auto front = mpf::paretoFront(g, friends, makeCandidates());

    // Uneven has the better sum (95 < 120) but the worse max (85 > 40):
    // neither candidate dominates the other, so both survive.
    ASSERT_EQ(front.size(), 2u);
}

}  // namespace
