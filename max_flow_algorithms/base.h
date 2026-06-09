#ifndef MAX_FLOW_BASE_H
#define MAX_FLOW_BASE_H

#include <vector>
#include <string>
#include <memory>
#include <tuple>

namespace max_flow {

// Edge structure for graph representation
struct Edge {
    int to;        // Target vertex
    int capacity;  // Edge capacity
    int flow;      // Current flow
    int rev;       // Index of reverse edge in adjacency list
    
    Edge(int t, int c, int r) : to(t), capacity(c), flow(0), rev(r) {}
};

// Base class for all maximum flow algorithms
class MaxFlowAlgorithm {
public:
    MaxFlowAlgorithm(int n) : numVertices(n) {
        graph.resize(n);
    }
    
    virtual ~MaxFlowAlgorithm() = default;
    
    // Main method to compute maximum flow
    virtual int computeMaxFlow(int source, int sink) = 0;
    
    // Get the flow value through a specific edge
    virtual int getFlow(int from, int to) const = 0;
    
    // Get algorithm name
    virtual std::string getName() const = 0;
    
    // Check if algorithm supports parallelization
    virtual bool isParallelizable() const = 0;
    
    // Get parallelization description
    virtual std::string getParallelizationInfo() const = 0;
    
protected:
    std::vector<std::vector<Edge>> graph;
    int numVertices;
    
    // Helper method to add edge to graph
    void addEdge(int from, int to, int capacity) {
        graph[from].emplace_back(to, capacity, graph[to].size());
        graph[to].emplace_back(from, 0, graph[from].size() - 1);
    }
    
    // Reset all flows to zero
    void resetFlows() {
        for (auto& edges : graph) {
            for (auto& edge : edges) {
                edge.flow = 0;
            }
        }
    }
};

} // namespace max_flow

#endif // MAX_FLOW_BASE_H
