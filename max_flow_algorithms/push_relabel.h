#ifndef PUSH_RELABEL_H
#define PUSH_RELABEL_H

#include "base.h"
#include <limits>
#include <queue>

namespace max_flow {

class PushRelabel : public MaxFlowAlgorithm {
public:
    struct Options {
        bool initialGlobalRelabel = false;
        bool gapRelabel = false;
        bool periodicGlobalRelabel = false;
    };

    struct Statistics {
        long long pushes = 0;
        long long relabels = 0;
        long long gaps = 0;
        long long globalRelabels = 0;
    };

    explicit PushRelabel(int n) : PushRelabel(n, Options{}) {}
    PushRelabel(int n, Options options) : MaxFlowAlgorithm(n), options(options) {}

    using MaxFlowAlgorithm::addEdge;

    const Statistics& statistics() const { return stats; }

    int computeMaxFlow(int source, int sink) override {
        resetFlows(source, sink);
        stats = {};
        height.assign(numVertices, 0);
        current.assign(numVertices, 0);
        std::vector<long long> excess(numVertices, 0);
        height[source] = numVertices;
        for (auto& edge : graph[source]) {
            if (edge.to == source || edge.capacity == 0) continue;
            edge.flow = edge.capacity;
            graph[edge.to][edge.rev].flow = -edge.flow;
            excess[edge.to] += edge.flow;
            excess[source] -= edge.flow;
        }

        if (options.initialGlobalRelabel || options.periodicGlobalRelabel) initializeDistances(source, sink);
        if (options.gapRelabel) countHeights();
        long long lastGlobal = 0;
        std::queue<int> active;
        for (int u = 0; u < numVertices; ++u) {
            if (u != source && u != sink && excess[u] > 0) active.push(u);
        }

        while (!active.empty()) {
            int u = active.front();
            active.pop();
            // Finish discharging u, even if a partial push saturated its last admissible arc.
            while (excess[u] > 0) {
                if (current[u] == graph[u].size()) {
                    relabel(u);
                    continue;
                }
                auto& edge = graph[u][current[u]];
                int residual = edge.capacity - edge.flow;
                if (residual == 0 || height[u] != height[edge.to] + 1) {
                    ++current[u];
                    continue;
                }
                if (edge.to != source && edge.to != sink && excess[edge.to] == 0) {
                    active.push(edge.to);
                }
                int amount = static_cast<int>(std::min<long long>(excess[u], residual));
                edge.flow += amount;
                graph[edge.to][edge.rev].flow -= amount;
                excess[u] -= amount;
                excess[edge.to] += amount;
                ++stats.pushes;
            }
            if (options.periodicGlobalRelabel && !active.empty() && stats.relabels - lastGlobal >= numVertices) {
                initializeDistances(source, sink);
                std::fill(current.begin(), current.end(), 0);
                if (options.gapRelabel) countHeights();
                lastGlobal = stats.relabels;
            }
        }
        return checkedFlowValue(excess[sink]);
    }

    int getFlow(int from, int to) const override {
        for (const auto& edge : graph[from]) {
            if (edge.to == to) {
                return edge.flow;
            }
        }
        return 0;
    }
    
    std::string getName() const override {
        return "Push-Relabel";
    }
    
    bool isParallelizable() const override {
        return true;
    }
    
    std::string getParallelizationInfo() const override {
        return "Push-Relabel algorithm is highly parallelizable:\n"
               "1. Multiple push operations can be performed simultaneously\n"
               "2. Relabel operations can be parallelized across vertices\n"
               "3. Discharge operations can be executed in parallel\n"
               "4. Global relabeling can use parallel BFS\n"
               "5. Well-suited for GPU implementation due to local operations\n"
               "Consider using parallel priority queues for vertex selection.";
    }

private:
    Options options;
    Statistics stats;
    std::vector<int> height;
    std::vector<int> heightCount;
    std::vector<std::size_t> current;

    void initializeDistances(int source, int sink) {
        const int unreachable = numVertices + 1;
        auto previous = height;
        std::fill(height.begin(), height.end(), unreachable);
        ++stats.globalRelabels;
        height[source] = numVertices;
        height[sink] = 0;
        std::queue<int> pending;
        pending.push(sink);
        while (!pending.empty()) {
            int v = pending.front();
            pending.pop();
            for (const auto& edge : graph[v]) {
                const auto& incoming = graph[edge.to][edge.rev];
                if (height[edge.to] == unreachable && incoming.flow < incoming.capacity) {
                    height[edge.to] = height[v] + 1;
                    pending.push(edge.to);
                }
            }
        }
        // Keep progress on vertices that are returning excess to the source.
        for (int u = 0; u < numVertices; ++u) {
            if (height[u] == unreachable) height[u] = std::max(unreachable, previous[u]);
        }
    }

    void countHeights() {
        heightCount.assign(2 * numVertices + 1, 0);
        for (int h : height) ++heightCount[h];
    }

    void relabel(int u) {
        int lowest = std::numeric_limits<int>::max();
        for (const auto& edge : graph[u]) {
            if (edge.flow < edge.capacity) lowest = std::min(lowest, height[edge.to]);
        }
        int old = height[u];
        height[u] = lowest + 1;
        current[u] = 0;
        ++stats.relabels;
        if (!options.gapRelabel) return;
        ++heightCount[height[u]];
        if (--heightCount[old] != 0 || old >= numVertices) return;

        // No residual path to the sink can cross an empty height level.
        ++stats.gaps;
        for (int v = 0; v < numVertices; ++v) {
            if (old < height[v] && height[v] < numVertices) {
                --heightCount[height[v]];
                height[v] = numVertices + 1;
                ++heightCount[height[v]];
                current[v] = 0;
            }
        }
    }
};

} // namespace max_flow

#endif // PUSH_RELABEL_H
