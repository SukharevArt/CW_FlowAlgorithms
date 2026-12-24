#include <climits>
#include "../max_flow_algorithms/test_framework.h"
#include <random>
#include <stdexcept>

using namespace max_flow;

// Independent oracle for small directed multigraphs.
int minimumCut(const GraphData& graph) {
    int best = std::numeric_limits<int>::max();
    for (int side = 0; side < (1 << graph.numVertices); ++side) {
        if (!(side & (1 << graph.source)) || (side & (1 << graph.sink))) continue;
        int capacity = 0;
        for (auto [u, v, c] : graph.edges) {
            if ((side & (1 << u)) && !(side & (1 << v))) capacity += c;
        }
        best = std::min(best, capacity);
    }
    return best;
}

void check(const GraphData& graph, int expected) {
    for (const auto& result : TestFramework().runAllAlgorithms(graph)) {
        if (!result.success || result.maxFlow != expected) {
            throw std::logic_error(result.algorithmName + " failed: " + result.errorMessage);
        }
    }
    for (int mode : {0, 1, 2}) {
        for (bool gap : {false, true}) {
            PushRelabel solver(graph.numVertices, {mode > 0, gap, mode == 2});
            for (auto [u, v, c] : graph.edges) solver.addEdge(u, v, c);
            for (int repeat = 0; repeat < 2; ++repeat) {
                int value = solver.computeMaxFlow(graph.source, graph.sink);
                if (value != expected) throw std::logic_error("Incorrect Push-Relabel result");
                solver.verifyMaxFlow(graph.source, graph.sink, value);
            }
        }
    }
}

int main() {
    check({4, 0, 3, {{0, 1, 5}, {0, 2, 1}, {1, 2, 5}, {1, 3, 1}, {2, 3, 6}}}, 6);
    check({4, 0, 3, {{0, 1, INT_MAX}, {0, 1, INT_MAX}, {1, 3, 7}}}, 7);
    std::mt19937 random(42);
    for (int i = 0; i < 500; ++i) {
        int n = 2 + random() % 7;
        int s = random() % n;
        int t = (s + 1 + random() % (n - 1)) % n;
        GraphData graph{n, s, t, {}};
        int m = random() % (2 * n * n);
        for (int j = 0; j < m; ++j) {
            int u = random() % n;
            int v = random() % n;
            int c = random() % 12;
            graph.edges.emplace_back(u, v, c);
        }
        check(graph, minimumCut(graph));
    }

    GraphData outOfRange{2, 0, 1, {{0, 1, INT_MAX}, {0, 1, 1}}};
    for (const auto& result : TestFramework().runAllAlgorithms(outOfRange)) {
        if (result.success || result.errorMessage.empty()) throw std::logic_error("Accepted overflow");
    }

    Dinic unsolved(2);
    unsolved.addEdge(0, 1, 1);
    try {
        unsolved.verifyMaxFlow(0, 1, 0);
    } catch (const std::logic_error&) {
        std::cout << "All maximum-flow checks passed\n";
        return 0;
    }
    throw std::logic_error("Accepted a non-maximal flow");
}
