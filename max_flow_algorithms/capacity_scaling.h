#ifndef CAPACITY_SCALING_H
#define CAPACITY_SCALING_H

#include "base.h"
#include <limits>
#include <queue>
#include <cmath>

namespace max_flow {

class CapacityScaling : public MaxFlowAlgorithm {
public:
    CapacityScaling(int n) : MaxFlowAlgorithm(n) {
    }
    
    void addEdge(int from, int to, int capacity) {
        MaxFlowAlgorithm::addEdge(from, to, capacity);
    }
    
    int computeMaxFlow(int source, int sink) override {
        resetFlows(source, sink);
        long long maxFlow = 0;
        
        // Find maximum capacity to determine scaling factor
        int maxCapacity = 0;
        for (const auto& edges : graph) {
            for (const auto& edge : edges) {
                maxCapacity = std::max(maxCapacity, edge.capacity);
            }
        }
        
        // Start with largest power of 2 <= maxCapacity
        int delta = 1;
        while (delta <= maxCapacity / 2) {
            delta *= 2;
        }
        
        // Main scaling loop
        while (delta >= 1) {
            // Find augmenting paths with capacity >= delta
            while (findAugmentingPath(source, sink, delta)) {
                // Find minimum residual capacity along the path
                int pathFlow = std::numeric_limits<int>::max();
                for (int v = sink; v != source; v = parent[v]) {
                    int u = parent[v];
                    for (const auto& edge : graph[u]) {
                        if (edge.to == v && edge.capacity - edge.flow >= delta) {
                            pathFlow = std::min(pathFlow, edge.capacity - edge.flow);
                            break;
                        }
                    }
                }
                
                // Update residual capacities
                for (int v = sink; v != source; v = parent[v]) {
                    int u = parent[v];
                    for (auto& edge : graph[u]) {
                        if (edge.to == v && edge.capacity - edge.flow >= delta) {
                            edge.flow += pathFlow;
                            graph[v][edge.rev].flow -= pathFlow;
                            break;
                        }
                    }
                }
                
                maxFlow += pathFlow;
            }
            
            // Reduce delta by factor of 2
            delta /= 2;
        }
        
        return checkedFlowValue(maxFlow);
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
        return "Capacity Scaling";
    }
    
    bool isParallelizable() const override {
        return true;
    }
    
    std::string getParallelizationInfo() const override {
        return "Capacity Scaling algorithm offers parallelization opportunities:\n"
               "1. Multiple augmenting paths at each scaling level can be found in parallel\n"
               "2. DFS/BFS for path finding can be parallelized\n"
               "3. Flow updates along different paths can be done simultaneously\n"
               "4. Different scaling levels can be partially overlapped\n"
               "Best suited for shared-memory systems with careful synchronization.";
    }

private:
    std::vector<int> parent;
    
    bool findAugmentingPath(int source, int sink, int delta) {
        parent.assign(numVertices, -1);
        std::vector<bool> visited(numVertices, false);
        
        return dfs(source, sink, delta, visited);
    }
    
    bool dfs(int u, int sink, int delta, std::vector<bool>& visited) {
        visited[u] = true;
        
        if (u == sink) {
            return true;
        }
        
        for (auto& edge : graph[u]) {
            if (!visited[edge.to] && edge.capacity - edge.flow >= delta) {
                parent[edge.to] = u;
                if (dfs(edge.to, sink, delta, visited)) {
                    return true;
                }
            }
        }
        
        return false;
    }
};

} // namespace max_flow

#endif // CAPACITY_SCALING_H
