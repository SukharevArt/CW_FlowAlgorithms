// Feed one corpus graph to every compatible C++ solver. Output uses tab-separated fields.
#include "../../max_flow_algorithms/test_framework.h"
#include "../../max_flow_algorithms/parallel_push_relabel.h"
#include "../../max_flow_algorithms/bipartite_matching.h"
#include <iostream>

using namespace max_flow;

template<class Solver>
void solve(const GraphData& data, Solver& solver, const std::string& label) {
    std::cerr << label << '\n';
    for (auto [u, v, capacity] : data.edges) solver.addEdge(u, v, capacity);
    try {
        auto start = std::chrono::steady_clock::now();
        int value = solver.computeMaxFlow(data.source, data.sink);
        auto elapsed = std::chrono::steady_clock::now() - start;
        solver.verifyMaxFlow(data.source, data.sink, value);
        std::cout << label << '\t' << value << '\t'
                  << std::chrono::duration<double, std::micro>(elapsed).count() << '\n';
    } catch (const std::overflow_error&) {
        std::cout << label << "\toverflow\t\n";
    }
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "matching") {
        int left, right, count;
        if (!(std::cin >> left >> right >> count)) return 1;
        BipartiteGraph graph(left, right);
        for (int i = 0; i < count; ++i) {
            int u, v;
            if (!(std::cin >> u >> v)) return 1;
            graph.addPair(u, v);
        }
        auto pairs = graph.viaDinic();
        std::cout << "Matched " << pairs.size() << '\n';
        for (auto [u, v] : pairs) std::cout << u << ' ' << v << '\n';
        return 0;
    }
    GraphData data;
    int count;
    if (!(std::cin >> data.numVertices >> count >> data.source >> data.sink)) return 1;
    for (int i = 0; i < count; ++i) {
        int u, v, capacity;
        if (!(std::cin >> u >> v >> capacity)) return 1;
        data.edges.emplace_back(u, v, capacity);
    }
    const int n = data.numVertices;
    FordFulkerson ford(n);
    EdmondsKarp edmonds(n);
    Dinic dinic(n);
    CapacityScaling scaling(n);
    PushRelabelFixed fixed(n);
    solve(data, ford, "ford-fulkerson");
    solve(data, edmonds, "edmonds-karp");
    solve(data, dinic, "dinic");
    solve(data, scaling, "capacity-scaling");
    solve(data, fixed, "fifo-fixed");
    for (int global = 0; global < 3; ++global) {
        const std::string names[] = {"fifo", "initial-global", "periodic-global"};
        for (bool gap : {false, true}) {
            PushRelabel solver(n, {global > 0, gap, global == 2});
            solve(data, solver, names[global] + (gap ? "+gap" : ""));
        }
    }
    for (int threads : {1, 2, 4, 8, 12}) {
        ParallelPushRelabel solver(n, threads);
        solve(data, solver, "sync-" + std::to_string(threads));
    }
}
