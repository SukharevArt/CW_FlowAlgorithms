#include "max_flow_algorithms/bipartite_matching.h"
#include "max_flow_algorithms/graph_generator.h"
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace max_flow;

int main() {
    std::cout << "Left,Right,Pairs,Seed,Method,Matched,Ms\n" << std::fixed << std::setprecision(6);
    for (auto [left, right] : {std::pair{64, 64}, {32, 96}, {96, 32}}) {
        for (int attempts : {128, 1024}) {
            for (int seed = 1; seed <= 15; ++seed) {
                GraphGenerator generator(seed);
                auto data = generator.generateBipartiteGraph(left, right, attempts, 1);
                BipartiteGraph graph(left, right);
                int pairCount = 0;
                for (auto [u, v, capacity] : data.edges) {
                    if (u == data.source || v == data.sink) continue;
                    graph.addPair(u - 1, v - left - 1);
                    ++pairCount;
                }
                std::size_t sizes[2]{};
                for (int run = 0; run < 2; ++run) {
                    bool hk = (run + seed) % 2;
                    auto start = std::chrono::steady_clock::now();
                    Matching pairs = hk ? graph.hopcroftKarp() : graph.viaDinic();
                    auto elapsed = std::chrono::steady_clock::now() - start;
                    sizes[run] = pairs.size();
                    std::cout << left << ',' << right << ',' << pairCount << ',' << seed << ','
                              << (hk ? "Hopcroft-Karp" : "Dinic") << ',' << pairs.size() << ','
                              << std::chrono::duration<double, std::milli>(elapsed).count() << '\n';
                }
                if (sizes[0] != sizes[1]) throw std::logic_error("Matching sizes differ");
            }
        }
    }
}
