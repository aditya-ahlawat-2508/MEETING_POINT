#include "mpf/dijkstra.hpp"

#include <functional>
#include <queue>
#include <utility>

namespace mpf {

void dijkstra(const Graph& g, NodeId source, std::vector<Weight>& dist, std::vector<NodeId>* parent) {
    const NodeId n = g.numNodes();
    dist.assign(n, kInfWeight);
    if (parent) parent->assign(n, kNoNode);

    if (source >= n) return;

    using QueueEntry = std::pair<Weight, NodeId>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> pq;

    dist[source] = 0;
    pq.push({0, source});

    while (!pq.empty()) {
        const auto [d, u] = pq.top();
        pq.pop();
        if (d > dist[u]) continue;  // stale entry from before dist[u] improved -- lazy deletion

        for (EdgeId e = g.head[u]; e < g.head[u + 1]; ++e) {
            const NodeId v = g.target[e];
            const Weight nd = d + g.weight[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                if (parent) (*parent)[v] = u;
                pq.push({nd, v});
            }
        }
    }
}

}  // namespace mpf
