#include "../max_flow_algorithms/min_cut.h"
#include <cassert>
#include <climits>
#include <iostream>
#include <random>

using namespace max_flow;

long long exhaustiveCut(const GraphData& g, bool directed) {
    long long best = LLONG_MAX;
    for (int mask = 1; mask < (1 << g.numVertices) - 1; ++mask) {
        auto inside = [mask](int u) { return ((mask >> u) & 1) != 0; };
        if (directed && (!inside(g.source) || inside(g.sink))) continue;
        long long weight = 0;
        for (auto [u, v, w] : g.edges) {
            if (inside(u) != inside(v) && (!directed || inside(u))) weight += w;
        }
        best = std::min(best, weight);
    }
    return best;
}

void check(const GraphData& g, bool directed) {
    const auto cut = directed ? minimumSTCut(g) : globalMinimumCut(g.numVertices, g.edges);
    assert(cut.side.size() == static_cast<std::size_t>(g.numVertices));
    const auto size = std::count(cut.side.begin(), cut.side.end(), true);
    assert(size > 0 && size < g.numVertices);
    if (directed) assert(cut.side[g.source] && !cut.side[g.sink]);
    std::vector<std::size_t> crossing;
    long long sum = 0;
    for (std::size_t i = 0; i < g.edges.size(); ++i) {
        auto [u, v, w] = g.edges[i];
        if (cut.side[u] == cut.side[v] || (directed && !cut.side[u])) continue;
        crossing.push_back(i);
        sum += w;
    }
    assert(crossing == cut.crossing && sum == cut.capacity);
    assert(sum == exhaustiveCut(g, directed));
}

template <typename F>
void expectInvalid(F solve) {
    try {
        solve();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::logic_error("Invalid graph accepted");
}

int main() {
    for (int mask = 0; mask < 1024; ++mask) {
        GraphData g{5, 0, 4, {}};
        int bit = 0;
        for (int u = 0; u < 5; ++u) {
            for (int v = u + 1; v < 5; ++v, ++bit) {
                if (mask & (1 << bit)) g.edges.emplace_back(u, v, 1);
            }
        }
        check(g, false);
    }

    std::mt19937 rng(4815);
    for (int test = 0; test < 300; ++test) {
        int n = 2 + rng() % 7;
        int source = rng() % n;
        int sink = (source + 1 + rng() % (n - 1)) % n;
        GraphData g{n, source, sink, {}};
        int count = rng() % (2 * n * n);
        for (int i = 0; i < count; ++i) {
            int u = rng() % n;
            int v = rng() % n;
            g.edges.emplace_back(u, v, rng() % 11);
        }
        check(g, true);
        check(g, false);
    }

    GraphData large{2, 1, 0, {{1, 0, INT_MAX}, {1, 0, INT_MAX}, {0, 1, 7}, {1, 0, 0}, {0, 0, INT_MAX}}};
    check(large, true);
    check(large, false);
    for (const GraphData& bad : std::vector<GraphData>{{1, 0, 0, {}}, {2, 0, 1, {{2, 0, 1}}},
                                                        {2, 0, 1, {{1, 0, -1}}}}) {
        expectInvalid([&] { minimumSTCut(bad); });
        expectInvalid([&] { globalMinimumCut(bad.numVertices, bad.edges); });
    }
    expectInvalid([] { minimumSTCut({3, 0, 0, {}}); });
    expectInvalid([] { minimumSTCut({3, -1, 2, {}}); });
    std::cout << "Minimum cuts passed: 1024 simple graphs, 300 weighted multigraphs in both modes, boundary cases\n";
}
