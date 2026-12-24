#ifndef EDMONDS_KARP_H
#define EDMONDS_KARP_H

#include "base.h"
#include <limits>
#include <queue>

namespace max_flow {

class EdmondsKarp : public MaxFlowAlgorithm {
public:
    EdmondsKarp(int n) : MaxFlowAlgorithm(n) {
    }
    
    void addEdge(int from, int to, int capacity) {
        MaxFlowAlgorithm::addEdge(from, to, capacity);
    }
    
    int computeMaxFlow(int source, int sink) override {
        resetFlows(source, sink);
        long long maxFlow = 0;
        
        while (true) {
            // Find augmenting path using BFS
            std::vector<int> parent(numVertices, -1);
            std::vector<int> minCapacity(numVertices, std::numeric_limits<int>::max());
            
            if (!bfs(source, sink, parent, minCapacity)) {
                break;
            }
            
            // Update residual capacities along the path
            int pathFlow = minCapacity[sink];
            for (int v = sink; v != source; v = parent[v]) {
                int u = parent[v];
                for (auto& edge : graph[u]) {
                    if (edge.to == v && edge.capacity - edge.flow >= pathFlow) {
                        edge.flow += pathFlow;
                        graph[v][edge.rev].flow -= pathFlow;
                        break;
                    }
                }
            }
            
            maxFlow += pathFlow;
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
        return "Edmonds-Karp";
    }
    
    bool isParallelizable() const override {
        return false;
    }
    
    std::string getParallelizationInfo() const override {
        return "Edmonds-Karp uses BFS which is inherently sequential. "
               "While BFS can be parallelized to some extent, the algorithm's "
               "iterative nature and dependency on previous augmenting paths "
               "make effective parallelization challenging. "
               "Consider using parallel BFS implementations for large graphs.";
    }

private:
    bool bfs(int source, int sink, std::vector<int>& parent, std::vector<int>& minCapacity) {
        std::vector<bool> visited(numVertices, false);
        std::queue<int> q;
        
        q.push(source);
        visited[source] = true;
        parent[source] = -1;
        
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            
            for (auto& edge : graph[u]) {
                if (!visited[edge.to] && edge.capacity - edge.flow > 0) {
                    visited[edge.to] = true;
                    parent[edge.to] = u;
                    minCapacity[edge.to] = std::min(minCapacity[u], edge.capacity - edge.flow);
                    
                    if (edge.to == sink) {
                        return true;
                    }
                    
                    q.push(edge.to);
                }
            }
        }
        
        return false;
    }
};

} // namespace max_flow

#endif // EDMONDS_KARP_H
