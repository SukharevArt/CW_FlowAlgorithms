#pragma once

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace max_flow {

struct Assignment {
    long long cost = 0;
    std::vector<std::pair<int, int>> pairs;
};

// Each job can be filled once. Worker quotas and all offered costs are integral.
inline Assignment assignWithCosts(const std::vector<int>& quotas, int jobs,
                                  const std::vector<std::tuple<int, int, int>>& offers) {
    if (jobs < 0 || quotas.size() + static_cast<long long>(jobs) + 2 > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Invalid partition sizes");
    }
    int workers = quotas.size(), source = workers + jobs, sink = source + 1;
    struct Arc { int to, reverse, remaining; long long cost; };
    std::vector<std::vector<Arc>> network(sink + 1);
    auto add = [&](int u, int v, int capacity, long long cost) {
        network[u].push_back({v, static_cast<int>(network[v].size()), capacity, cost});
        network[v].push_back({u, static_cast<int>(network[u].size()) - 1, 0, -cost});
    };
    for (int u = 0; u < workers; ++u) {
        if (quotas[u] < 0) throw std::invalid_argument("Negative worker quota");
        add(source, u, quotas[u], 0);
    }
    for (int j = 0; j < jobs; ++j) add(workers + j, sink, 1, 0);

    // Every assignment uses exactly one offer. This shift preserves the ranking
    // at fixed cardinality and gives Dijkstra nonnegative initial forward costs.
    long long lowestCost = 0;
    for (auto [u, j, cost] : offers) lowestCost = std::min<long long>(lowestCost, cost);
    for (auto [u, j, cost] : offers) {
        if (u < 0 || u >= workers || j < 0 || j >= jobs) throw std::invalid_argument("Unknown endpoint");
        add(u, workers + j, 1, cost - lowestCost);
    }

    std::vector<long long> potential(network.size(), 0);
    const long long infinity = std::numeric_limits<long long>::max();
    for (;;) {
        std::vector<long long> distance(network.size(), infinity);
        std::vector<int> parent(network.size()), arcIndex(network.size());
        using Entry = std::pair<long long, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
        distance[source] = 0;
        queue.emplace(0, source);
        while (!queue.empty()) {
            auto [d, u] = queue.top();
            queue.pop();
            if (d != distance[u]) continue;
            for (int i = 0; i < static_cast<int>(network[u].size()); ++i) {
                const auto& edge = network[u][i];
                if (!edge.remaining) continue;
                long long candidate = d + edge.cost + potential[u] - potential[edge.to];
                if (candidate < distance[edge.to]) {
                    parent[edge.to] = u;
                    arcIndex[edge.to] = i;
                    distance[edge.to] = candidate;
                    queue.emplace(candidate, edge.to);
                }
            }
        }
        if (distance[sink] == infinity) break;
        for (int v = 0; v <= sink; ++v) {
            if (distance[v] < infinity) potential[v] += distance[v];
        }
        for (int v = sink; v != source; v = parent[v]) {
            auto& edge = network[parent[v]][arcIndex[v]];
            --edge.remaining;
            ++network[v][edge.reverse].remaining;
        }
    }

    Assignment result;
    for (int u = 0; u < workers; ++u) {
        for (const auto& edge : network[u]) {
            if (edge.to != source && edge.remaining == 0) {
                result.pairs.emplace_back(u, edge.to - workers);
                result.cost += edge.cost + lowestCost;
            }
        }
    }
    return result;
}

} // namespace max_flow
