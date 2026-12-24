#pragma once

#include "dinic.h"
#include <map>
#include <optional>
#include "graph_generator.h"

namespace max_flow {

// Input edge IDs are their positions in GraphData::edges, including parallel arcs.
class IncrementalDinic : private Dinic {
public:
    explicit IncrementalDinic(const GraphData& data)
        : Dinic(data.numVertices), source(data.source), sink(data.sink) {
        for (auto [u, v, capacity] : data.edges) {
            addEdge(u, v, capacity);
            int index = graph[u].size() - (u == v ? 2 : 1);
            arcs.emplace_back(u, index);
        }
        resetFlows(source, sink);
        value = augment(source, sink);
        sourceSide = residualReachable(source);
    }

    // True if the updated arc required a new augmenting-path search.
    bool increaseCapacity(std::size_t edgeId, int increment) {
        if (increment < 0) throw std::invalid_argument("Negative increment");
        return changeCapacity(edgeId, increment) != Strategy::Cut;
    }

    enum class Strategy { Cut, Augment, Repair, Rebuild };
    using Change = std::pair<std::size_t, int>;

    Strategy changeCapacity(std::size_t edgeId, int delta) {
        auto [u, index] = arcs.at(edgeId);
        long long changed = static_cast<long long>(graph[u][index].capacity) + delta;
        if (changed < 0 || changed > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Capacity outside supported range");
        }
        return setCapacities({{edgeId, static_cast<int>(changed)}});
    }

    // Capacities are absolute. Validate the whole batch; the last write to an ID wins.
    Strategy setCapacities(const std::vector<Change>& changes,
                           std::optional<std::size_t> repairLimit = std::nullopt,
                           bool forceRebuild = false) {
        std::map<std::size_t, int> final;
        for (auto [id, capacity] : changes) {
            if (id >= arcs.size() || capacity < 0) throw std::invalid_argument("Invalid capacity update");
            final[id] = capacity;
        }
        struct Deficit { int from, to, amount; };
        std::vector<Deficit> deficits;
        deficits.reserve(final.size());
        long long cutDelta = 0;
        std::size_t cutDecreases = 0;
        for (auto [id, capacity] : final) {
            auto [u, index] = arcs[id];
            auto& edge = graph[u][index];
            if (sourceSide[u] && !sourceSide[edge.to]) {
                cutDelta += capacity - edge.capacity;
                if (capacity < edge.capacity) ++cutDecreases;
            }
            if (edge.flow > capacity) {
                deficits.push_back({u, edge.to, edge.flow - capacity});
                edge.flow = capacity;
                graph[edge.to][edge.rev].flow = -capacity;
            }
            edge.capacity = capacity;
        }

        // A smaller cut proves that rerouting the previous value is impossible.
        bool mostlyCutDecreases = final.size() > 1 && cutDecreases * 2 >= final.size();
        auto limit = repairLimit.value_or(mostlyCutDecreases ? 1 : std::numeric_limits<std::size_t>::max());
        bool rebuild = forceRebuild || cutDelta < 0 || deficits.size() > limit;
        if (!rebuild) {
            for (auto d : deficits) {
                if (augment(d.from, d.to, d.amount) != d.amount) {
                    rebuild = true;
                    break;
                }
            }
        }
        if (rebuild) {
            resetFlows(source, sink);
            value = 0;
        } else if (cutDelta == 0) {
            // A feasible flow and the old cut still have equal value.
            return deficits.empty() ? Strategy::Cut : Strategy::Repair;
        }
        value += augment(source, sink);
        sourceSide = residualReachable(source);
        if (rebuild) return Strategy::Rebuild;
        return deficits.empty() ? Strategy::Augment : Strategy::Repair;
    }

    long long maxFlow() const { return value; }
    const std::vector<bool>& minCutSourceSide() const { return sourceSide; }
    void verify() const { verifyMaxFlow(source, sink, value); }

private:
    int source;
    int sink;
    long long value;
    std::vector<std::pair<int, int>> arcs;
    std::vector<bool> sourceSide;
};

} // namespace max_flow
