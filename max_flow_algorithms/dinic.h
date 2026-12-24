#ifndef DINIC_H
#define DINIC_H

#include "base.h"
#include <limits>
#include <queue>

namespace max_flow {

class Dinic : public MaxFlowAlgorithm {
public:
    Dinic(int n) : MaxFlowAlgorithm(n) {
        level.resize(n);
        iter.resize(n);
    }
    
    void addEdge(int from, int to, int capacity) {
        MaxFlowAlgorithm::addEdge(from, to, capacity);
    }
    
    int computeMaxFlow(int source, int sink) override {
        return checkedFlowValue(computeMaxFlow64(source, sink));
    }

    long long computeMaxFlow64(int source, int sink) {
        resetFlows(source, sink);
        return augment(source, sink);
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
        return "Dinic";
    }
    
    bool isParallelizable() const override {
        return true;
    }
    
    std::string getParallelizationInfo() const override {
        return "Dinic's algorithm has several parallelization opportunities:\n"
               "1. BFS level graph construction can be parallelized\n"
               "2. Multiple DFS augmenting paths can be found in parallel\n"
               "3. Edge processing during DFS can be parallelized\n"
               "4. Blocking flow computation can use parallel techniques\n"
               "Best suited for shared-memory parallel systems with OpenMP.";
    }

protected:
    // Continue from the existing feasible flow. Return the additional flow sent.
    long long augment(int source, int sink, long long limit = std::numeric_limits<long long>::max()) {
        long long maxFlow = 0;

        while (maxFlow < limit && bfs(source, sink)) {
            std::fill(iter.begin(), iter.end(), 0);
            int flow;
            while (maxFlow < limit) {
                int bound = static_cast<int>(std::min<long long>(limit - maxFlow, std::numeric_limits<int>::max()));
                flow = dfs(source, sink, bound);
                if (flow == 0) break;
                maxFlow += flow;
            }
        }
        return maxFlow;
    }

private:
    std::vector<int> level;
    std::vector<int> iter;
    
    bool bfs(int source, int sink) {
        std::fill(level.begin(), level.end(), -1);
        level[source] = 0;
        
        std::queue<int> q;
        q.push(source);
        
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            
            for (const auto& edge : graph[v]) {
                if (edge.capacity - edge.flow > 0 && level[edge.to] < 0) {
                    level[edge.to] = level[v] + 1;
                    if (edge.to == sink) {
                        return true;
                    }
                    q.push(edge.to);
                }
            }
        }
        
        return level[sink] >= 0;
    }
    
    int dfs(int v, int sink, int f) {
        if (v == sink) {
            return f;
        }
        
        for (auto& i = iter[v]; i < int(graph[v].size()); i++) {
            auto& edge = graph[v][i];
            
            if (edge.capacity - edge.flow > 0 && level[v] < level[edge.to]) {
                int d = dfs(edge.to, sink, std::min(f, edge.capacity - edge.flow));
                
                if (d > 0) {
                    edge.flow += d;
                    graph[edge.to][edge.rev].flow -= d;
                    return d;
                }
            }
        }
        
        return 0;
    }
};

} // namespace max_flow

#endif // DINIC_H
