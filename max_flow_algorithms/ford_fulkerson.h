#ifndef FORD_FULKERSON_H
#define FORD_FULKERSON_H

#include "base.h"
#include <limits>
#include <queue>

namespace max_flow {

class FordFulkerson : public MaxFlowAlgorithm {
public:
    FordFulkerson(int n) : MaxFlowAlgorithm(n) {
    }
    
    void addEdge(int from, int to, int capacity) {
        MaxFlowAlgorithm::addEdge(from, to, capacity);
    }
    
    int computeMaxFlow(int source, int sink) override {
        resetFlows(source, sink);
        long long maxFlow = 0;
        
        while (true) {
            // Find augmenting path using DFS
            std::vector<int> parent(numVertices, -1);
            std::vector<bool> visited(numVertices, false);
            
            if (findAugmentingPath(source, sink, parent, visited)) {
                // Find minimum residual capacity along the path
                int pathFlow = std::numeric_limits<int>::max();
                for (int v = sink; v != source; v = parent[v]) {
                    int u = parent[v];
                    for (const auto& edge : graph[u]) {
                        if (edge.to == v && edge.capacity - edge.flow > 0) {
                            pathFlow = std::min(pathFlow, edge.capacity - edge.flow);
                            break;
                        }
                    }
                }
                
                // Update residual capacities
                for (int v = sink; v != source; v = parent[v]) {
                    int u = parent[v];
                    for (auto& edge : graph[u]) {
                        if (edge.to == v && edge.capacity - edge.flow > 0) {
                            edge.flow += pathFlow;
                            graph[v][edge.rev].flow -= pathFlow;
                            break;
                        }
                    }
                }
                
                maxFlow += pathFlow;
            } else {
                break;
            }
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
        return "Ford-Fulkerson";
    }
    
    bool isParallelizable() const override {
        return false;
    }
    
    std::string getParallelizationInfo() const override {
        return "Ford-Fulkerson is inherently sequential due to its DFS-based path finding. "
               "Each augmenting path depends on the previous one's flow updates. "
               "Parallelization is not practical for this algorithm.";
    }

private:
    bool findAugmentingPath(int u, int sink, std::vector<int>& parent, std::vector<bool>& visited) {
        visited[u] = true;
        
        if (u == sink) {
            return true;
        }
        
        for (auto& edge : graph[u]) {
            if (!visited[edge.to] && edge.capacity - edge.flow > 0) {
                parent[edge.to] = u;
                if (findAugmentingPath(edge.to, sink, parent, visited)) {
                    return true;
                }
            }
        }
        
        return false;
    }
};

} // namespace max_flow

#endif // FORD_FULKERSON_H
