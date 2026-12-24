#include "../max_flow_algorithms/incremental_dinic.h"
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>

using namespace max_flow;

int main() {
    std::cout << "batch,decrease_pct,target,seed,policy,p50_us,p95_us,cut,augment,repair,rebuild\n";
    std::cout << std::fixed << std::setprecision(3);
    for (int batch : {1,8,32}) for (int decreases : {20,80}) for (bool targetCut : {false,true}) {
        for (int seed = 1; seed <= 10; ++seed) {
            GraphGenerator generator(seed);
            auto data = generator.generateGridGraph(12,12);
            const auto initial = data;
            std::mt19937 random(seed);
            std::vector<std::vector<IncrementalDinic::Change>> events;
            std::vector<long long> expected;
            for (int event = 0; event < 60; ++event) {
                std::vector<int> candidates;
                IncrementalDinic reference(data);
                const auto& side = reference.minCutSourceSide();
                for (int id = 0; id < static_cast<int>(data.edges.size()); ++id) {
                    auto [u,v,c] = data.edges[id];
                    if (!targetCut || (side[u] && !side[v])) candidates.push_back(id);
                }
                std::vector<IncrementalDinic::Change> changes;
                for (int k = 0; k < batch; ++k) {
                    int id = candidates[random()%candidates.size()];
                    int& c = std::get<2>(data.edges[id]);
                    int step = 1 + random()%20;
                    c = static_cast<int>(random()%100) < decreases ? std::max(0,c-step) : c+step;
                    changes.emplace_back(id,c);
                }
                events.push_back(changes);
                expected.push_back(IncrementalDinic(data).maxFlow());
            }
            // Policy -1 always recomputes; other values bound the number of damaged arcs to repair.
            std::array<int,6> policies{-2,-1,0,1,4,std::numeric_limits<int>::max()};
            std::rotate(policies.begin(), policies.begin() + seed%policies.size(), policies.end());
            for (int limit : policies) {
                IncrementalDinic live(initial);
                std::array<int,4> count{};
                std::vector<double> times;
                for (std::size_t i = 0; i < events.size(); ++i) {
                    auto start = std::chrono::steady_clock::now();
                    auto strategy = limit == -2 ? live.setCapacities(events[i])
                                                : live.setCapacities(events[i], std::max(limit,0), limit == -1);
                    auto elapsed = std::chrono::steady_clock::now() - start;
                    times.push_back(std::chrono::duration<double,std::micro>(elapsed).count());
                    live.verify();
                    if (live.maxFlow() != expected[i]) throw std::logic_error("Dynamic flow mismatch");
                    ++count[static_cast<int>(strategy)];
                }
                std::sort(times.begin(),times.end());
                std::cout << batch << ',' << decreases << ',' << (targetCut?"cut":"uniform") << ','
                          << seed << ',' << limit << ',' << (times[29]+times[30])/2 << ',' << times[56];
                for (int n : count) std::cout << ',' << n;
                std::cout << '\n';
            }
        }
    }
}
