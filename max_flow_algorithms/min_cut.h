#pragma once

#include "dinic.h"
#include "graph_generator.h"
#include <numeric>

namespace max_flow {

struct Cut {
    long long capacity;
    std::vector<bool> side;
    std::vector<std::size_t> crossing; // IDs in the original input, including zero-capacity edges
};

inline Cut makeCut(const std::vector<std::tuple<int, int, int>>& edges, std::vector<bool> side,
                   bool directed, long long expected) {
    Cut cut{0, std::move(side), {}};
    for (std::size_t id = 0; id < edges.size(); ++id) {
        auto [u, v, weight] = edges[id];
        bool crosses = directed ? cut.side[u] && !cut.side[v] : cut.side[u] != cut.side[v];
        if (crosses) {
            cut.capacity += weight;
            cut.crossing.push_back(id);
        }
    }
    if (cut.capacity != expected) throw std::logic_error("Cut capacity does not match optimum");
    return cut;
}

inline Cut minimumSTCut(const GraphData& data) {
    if (data.numVertices < 2) throw std::invalid_argument("A cut requires at least two vertices");
    Dinic solver(data.numVertices);
    for (auto [u, v, c] : data.edges) solver.addEdge(u, v, c);
    auto value = solver.computeMaxFlow64(data.source, data.sink);
    solver.verifyMaxFlow(data.source, data.sink, value);
    return makeCut(data.edges, solver.residualReachable(data.source), true, value);
}

// Stoer-Wagner for undirected edges of nonnegative weight. Each input record is one edge.
inline Cut globalMinimumCut(int n, const std::vector<std::tuple<int, int, int>>& edges) {
    if (n < 2) throw std::invalid_argument("A cut requires at least two vertices");
    std::vector<std::vector<long long>> weights(n, std::vector<long long>(n, 0));
    for (auto [u, v, w] : edges) {
        if (u < 0 || u >= n || v < 0 || v >= n || w < 0) throw std::invalid_argument("Invalid edge");
        if (u == v) continue;
        weights[u][v] += w;
        weights[v][u] += w;
    }
    std::vector<int> active(n);
    std::iota(active.begin(), active.end(), 0);
    std::vector<std::vector<int>> members(n);
    for (int u : active) members[u].push_back(u);
    long long best = std::numeric_limits<long long>::max();
    std::vector<bool> bestSide(n, false);

    while (active.size() > 1) {
        std::vector<bool> chosen(n, false);
        std::vector<long long> connection(n, 0);
        int previous = -1;
        for (std::size_t step = 0; step < active.size(); ++step) {
            int v = -1;
            for (int u : active) {
                if (!chosen[u] && (v == -1 || connection[u] > connection[v])) v = u;
            }
            if (step + 1 == active.size()) {
                // The last vertex represents one side of the phase cut.
                if (connection[v] < best) {
                    best = connection[v];
                    std::fill(bestSide.begin(), bestSide.end(), false);
                    for (int u : members[v]) bestSide[u] = true;
                }
                if (best == 0) return makeCut(edges, std::move(bestSide), false, best);
                for (int u : active) {
                    if (u == previous || u == v) continue;
                    weights[previous][u] += weights[v][u];
                    weights[u][previous] = weights[previous][u];
                }
                members[previous].insert(members[previous].end(), members[v].begin(), members[v].end());
                active.erase(std::find(active.begin(), active.end(), v));
                break;
            }
            chosen[v] = true;
            previous = v;
            for (int u : active) if (!chosen[u]) connection[u] += weights[u][v];
        }
    }
    return makeCut(edges, std::move(bestSide), false, best);
}

} // namespace max_flow
