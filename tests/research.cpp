#include "../max_flow_algorithms/incremental_dinic.h"
#include "../max_flow_algorithms/parallel_push_relabel.h"
#include "../max_flow_algorithms/weighted_assignment.h"
#include <climits>
#include <iostream>

using namespace max_flow;

void check(bool valid) {
    if (!valid) throw std::logic_error("Research regression failed");
}

int fresh(const GraphData& data) {
    Dinic d(data.numVertices);
    for (auto [u,v,c] : data.edges) d.addEdge(u,v,c);
    return d.computeMaxFlow(data.source, data.sink);
}

int main() {
    using Strategy = IncrementalDinic::Strategy;
    GraphData reroute{4, 0, 3, {{0,1,2},{1,3,2},{1,2,2},{2,3,2}}};
    IncrementalDinic live(reroute);
    check(live.changeCapacity(1,-2) == Strategy::Repair && live.maxFlow() == 2);
    live.verify();
    try {
        live.setCapacities({{0,0},{9,-1}});
        check(false);
    } catch (const std::invalid_argument&) {}
    live.verify();
    check(live.setCapacities({{0,2},{0,1}}) == Strategy::Rebuild && live.maxFlow() == 1);
    live.verify();

    std::mt19937 random(23);
    for (int seed = 0; seed < 100; ++seed) {
        int n = 2 + random() % 15;
        int source = random() % n, sink = (source + 1 + random() % (n-1)) % n;
        GraphData data{n, source, sink, {}};
        for (int i = 0; i < 50; ++i) {
            int u = random() % n, v = random() % n, c = random() % 10;
            data.edges.emplace_back(u,v,c);
        }
        for (int threads : {1,2,4}) {
            ParallelPushRelabel solver(n, threads);
            for (auto [u,v,c] : data.edges) solver.addEdge(u,v,c);
            for (int k = 0; k < 2; ++k) {
                int got = solver.computeMaxFlow(source,sink);
                check(got == fresh(data));
                solver.verifyMaxFlow(source,sink,got);
            }
        }
        IncrementalDinic updates(data);
        for (int t = 0; t < 40; ++t) {
            std::vector<IncrementalDinic::Change> changes;
            for (int k = 0; k < t % 8; ++k) {
                int id = random() % data.edges.size(), cap = random() % 12;
                changes.emplace_back(id,cap);
                std::get<2>(data.edges[id]) = cap;
            }
            updates.setCapacities(changes, t % 4);
            check(updates.maxFlow() == fresh(data));
            updates.verify();
        }
    }
    auto assignment = assignWithCosts({2,1}, 3, {{0,0,9},{0,0,0},{0,1,INT_MAX},{1,0,INT_MIN},{0,2,2}});
    check(assignment.pairs.size() == 3 && assignment.cost == 1);
    check(assignWithCosts({}, 0, {}).pairs.empty());
    std::cout << "600 parallel solves, 4000 mixed batches and assignment regressions passed\n";
}
