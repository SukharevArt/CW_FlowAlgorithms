#include "../max_flow_algorithms/incremental_dinic.h"
#include "../max_flow_algorithms/bipartite_matching.h"
#include <iostream>
#include <random>
#include <set>

using namespace max_flow;

void require(bool condition) {
    if (!condition) throw std::logic_error("Application check failed");
}

void checkUpdates() {
    GraphData path{3, 0, 2, {{0, 1, 2}, {1, 2, 1}}};
    IncrementalDinic solver(path);
    require(solver.maxFlow() == 1);
    require(!solver.increaseCapacity(0, 5));
    require(solver.increaseCapacity(1, 4));
    require(solver.maxFlow() == 5);
    solver.verify();

    std::mt19937 random(17);
    for (int i = 0; i < 200; ++i) {
        GraphData data{8, 2, 5, {}};
        for (int j = 0; j < 30; ++j) {
            int u = random() % 8, v = random() % 8, c = random() % 8;
            data.edges.emplace_back(u, v, c);
        }
        IncrementalDinic live(data);
        for (int j = 0; j < 25; ++j) {
            int id = random() % data.edges.size(), amount = random() % 5;
            auto& [u, v, c] = data.edges[id];
            bool crosses = live.minCutSourceSide()[u] && !live.minCutSourceSide()[v];
            require(live.increaseCapacity(id, amount) == (amount > 0 && crosses));
            c += amount;
            Dinic reference(data.numVertices);
            for (auto [a, b, cap] : data.edges) reference.addEdge(a, b, cap);
            require(reference.computeMaxFlow(data.source, data.sink) == live.maxFlow());
            live.verify();
        }
    }
}

void checkMatchings() {
    // All bipartite graphs on 3+3 vertices; enumerate every assignment independently.
    for (int mask = 0; mask < 512; ++mask) {
        BipartiteGraph graph(3, 3);
        for (int u = 0; u < 3; ++u) {
            for (int v = 0; v < 3; ++v) {
                if (mask & (1 << (3 * u + v))) graph.addPair(u, v);
            }
        }
        int expected = 0;
        std::vector<int> permutation{0, 1, 2};
        do {
            int size = 0;
            for (int u = 0; u < 3; ++u) size += (mask >> (3 * u + permutation[u])) & 1;
            expected = std::max(expected, size);
        } while (std::next_permutation(permutation.begin(), permutation.end()));
        for (const auto& pairs : {graph.hopcroftKarp(), graph.viaDinic()}) {
            require(static_cast<int>(pairs.size()) == expected);
            std::set<int> left, right;
            for (auto [u, v] : pairs) {
                require(mask & (1 << (3 * u + v)));
                require(left.insert(u).second && right.insert(v).second);
            }
        }
    }
}

int main() {
    checkUpdates();
    checkMatchings();
    std::cout << "Verified 5000 capacity updates and all 512 bipartite graphs on 3+3 vertices\n";
}
