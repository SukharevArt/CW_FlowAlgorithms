#include "max_flow_algorithms/push_relabel.h"
#include "max_flow_algorithms/graph_generator.h"
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace max_flow;

void compare(const char* family, int seed, const GraphData& graph) {
    struct Variant {
        const char* name;
        PushRelabel::Options options;
    };
    const std::array<Variant, 6> variants{{
        {"fifo", {}}, {"initial-global", {true, false}},
        {"gap", {false, true}}, {"initial-global+gap", {true, true}},
        {"periodic-global", {true, false, true}}, {"periodic-global+gap", {true, true, true}}
    }};
    for (std::size_t i = 0; i < variants.size(); ++i) {
        // Rotate the timing order between instances.
        const auto& variant = variants[(i + seed) % variants.size()];
        PushRelabel solver(graph.numVertices, variant.options);
        for (auto [from, to, capacity] : graph.edges) solver.addEdge(from, to, capacity);
        auto start = std::chrono::steady_clock::now();
        int value = solver.computeMaxFlow(graph.source, graph.sink);
        auto elapsed = std::chrono::steady_clock::now() - start;
        solver.verifyMaxFlow(graph.source, graph.sink, value);
        const auto& stats = solver.statistics();
        std::cout << family << ',' << seed << ',' << graph.numVertices << ',' << graph.edges.size()
                  << ',' << variant.name << ',' << value << ',' << stats.pushes << ',' << stats.relabels
                  << ',' << stats.gaps << ',' << stats.globalRelabels << ',' << std::chrono::duration<double, std::milli>(elapsed).count() << '\n';
    }
}

int main() {
    std::cout << "Family,Seed,Vertices,Edges,Variant,MaxFlow,Pushes,LocalRelabels,Gaps,GlobalRelabels,Ms\n";
    std::cout << std::fixed << std::setprecision(6);
    for (int seed = 1; seed <= 15; ++seed) {
        GraphGenerator generator(seed);
        compare("grid", seed, generator.generateGridGraph(16, 16));
        compare("layered", seed, generator.generateLayeredGraph(16, 16));
        compare("random", seed, generator.generateRandomGraph(258, 1536));
        std::mt19937 random(seed);
        std::uniform_int_distribution<int> capacity(1, 100);
        GraphData chain{258, 0, 257, {}};
        for (int u = 0; u < chain.sink; ++u) chain.edges.emplace_back(u, u + 1, capacity(random));
        compare("chain", seed, chain);
    }
}
