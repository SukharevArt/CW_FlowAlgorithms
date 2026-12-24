#include "../max_flow_algorithms/parallel_push_relabel.h"
#include "../max_flow_algorithms/push_relabel.h"
#include "../max_flow_algorithms/graph_generator.h"
#include <iostream>
#include <iomanip>
#include <set>

using namespace max_flow;

// Four layers of controlled width. Each vertex has a direct lane and cyclic alternatives.
GraphData lanes(int width, int degree, int seed, bool lateral) {
    GraphData data{4 * width + 2, 4 * width, 4 * width + 1, {}};
    std::mt19937 random(seed);
    for (int j = 0; j < width; ++j) {
        data.edges.emplace_back(data.source, j, 4);
        data.edges.emplace_back(3 * width + j, data.sink, 4);
        for (int layer = 0; layer < 3; ++layer) {
            for (int offset = 0; offset < degree; ++offset) {
                int target = (j + offset) % width;
                int nextLayer = lateral && offset ? layer : layer + 1;
                int capacity = offset == 0 ? 4 : 1 + random() % 3;
                data.edges.emplace_back(layer * width + j, nextLayer * width + target, capacity);
            }
        }
    }
    // Vary the adjacency order, so the parallel and FIFO schedulers encounter different workloads.
    std::shuffle(data.edges.begin(), data.edges.end(), random);
    return data;
}

template<class Solver>
double measure(Solver& solver, const GraphData& data) {
    for (auto [u,v,c] : data.edges) solver.addEdge(u,v,c);
    auto start = std::chrono::steady_clock::now();
    int value = solver.computeMaxFlow(data.source,data.sink);
    auto elapsed = std::chrono::steady_clock::now() - start;
    solver.verifyMaxFlow(data.source,data.sink,value);
    return std::chrono::duration<double,std::milli>(elapsed).count();
}

int main(int argc, char** argv) {
    int cores = argc == 2 ? std::stoi(argv[1]) : std::max(1u, std::thread::hardware_concurrency());
    if (cores < 1) return 1;
    std::set<int> counts{1,cores};
    for (int n : {2,4,8}) if (n <= cores) counts.insert(n);
    std::cout << "topology,width,degree,seed,method,threads,ms,rounds,mean_active,peak_active,dispatch_ms\n";
    std::cout << std::fixed << std::setprecision(6);
    for (int width : {1,8,32,128,512}) {
        std::set<int> degrees{1,std::min(width,16)};
        if (width >= 128) degrees.insert(64);
        for (int degree : degrees) {
            bool lateral = degree == 64;
            for (int seed = 1; seed <= 5; ++seed) {
                auto data = lanes(width,degree,seed,lateral);
                auto prefix = [&] { std::cout << (lateral ? "lateral" : "forward") << ',' << width << ',' << degree << ',' << seed << ','; };
                // Rotate all configurations, including sequential baselines.
                std::vector<int> modes{-1,-2,-3,-4,-5,-6};
                modes.insert(modes.end(),counts.begin(),counts.end());
                std::rotate(modes.begin(),modes.begin()+seed%modes.size(),modes.end());
                for (int mode : modes) {
                    if (mode > 0) {
                        ParallelPushRelabel solver(data.numVertices,mode);
                        double ms = measure(solver,data);
                        const auto& s = solver.stats;
                        prefix();
                        std::cout << "sync," << mode << ',' << ms << ',' << s.rounds << ','
                                  << static_cast<double>(s.activeTotal)/s.rounds << ',' << s.peakActive
                                  << ',' << 1000*s.dispatchSeconds << '\n';
                    } else {
                        int variant = -mode - 1;
                        PushRelabel solver(data.numVertices,{variant >= 2, bool(variant%2), variant >= 4});
                        double ms = measure(solver,data);
                        const char* names[] = {"fifo","gap","initial","initial+gap","periodic","periodic+gap"};
                        prefix();
                        std::cout << names[variant] << ",1," << ms << ",,,,\n";
                    }
                }
            }
        }
    }
}
