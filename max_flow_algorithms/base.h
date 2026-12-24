#ifndef MAX_FLOW_BASE_H
#define MAX_FLOW_BASE_H

#include <vector>
#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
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
    
    const std::vector<Edge>& residualEdgesFrom(int u) const { return graph.at(u); }

    // Source side of the minimum cut after a maximum flow has been found.
    std::vector<bool> residualReachable(int source) const {
        std::vector<bool> seen(numVertices, false);
        std::queue<int> pending;
        seen.at(source) = true;
        pending.push(source);
        while (!pending.empty()) {
            int u = pending.front();
            pending.pop();
            for (const auto& edge : graph[u]) {
                if (!seen[edge.to] && edge.flow < edge.capacity) {
                    seen[edge.to] = true;
                    pending.push(edge.to);
                }
            }
        }
        return seen;
    }

    void verifyMaxFlow(int source, int sink, long long value) const {
        const auto sourceSide = residualReachable(source);
        long long cutCapacity = 0;
        for (int u = 0; u < numVertices; ++u) {
            long long netOutflow = 0;
            for (const auto& edge : graph[u]) {
                const auto& reverse = graph[edge.to][edge.rev];
                if (edge.flow > edge.capacity || edge.flow != -static_cast<long long>(reverse.flow)) {
                    throw std::logic_error("Invalid flow on a residual edge pair");
                }
                netOutflow += edge.flow;
                if (sourceSide[u] && !sourceSide[edge.to]) {
                    cutCapacity += edge.capacity;
                }
            }
            long long expected = 0;
            if (u == source) expected = value;
            if (u == sink) expected = -static_cast<long long>(value);
            if (netOutflow != expected) throw std::logic_error("Flow balance mismatch");
        }
        if (sourceSide[sink] || cutCapacity != value) {
            throw std::logic_error("Maximum flow does not match an s-t cut");
        }
    }

protected:
    static int checkedFlowValue(long long value) {
        if (value > std::numeric_limits<int>::max()) {
            throw std::overflow_error("Maximum flow exceeds the int return range");
        }
        return static_cast<int>(value);
    }

    std::vector<std::vector<Edge>> graph;
    int numVertices;
    
    // Helper method to add edge to graph
    void addEdge(int from, int to, int capacity) {
        if (from < 0 || from >= numVertices || to < 0 || to >= numVertices || capacity < 0) {
            throw std::invalid_argument("Invalid edge endpoint or capacity");
        }
        int reverseIndex = static_cast<int>(graph[to].size()) + (from == to);
        graph[from].emplace_back(to, capacity, reverseIndex);
        graph[to].emplace_back(from, 0, graph[from].size() - 1);
    }
    
    // Reset all flows to zero
    void resetFlows(int source, int sink) {
        if (source < 0 || source >= numVertices || sink < 0 || sink >= numVertices || source == sink) {
            throw std::invalid_argument("Expected distinct source and sink within graph");
        }
        for (auto& edges : graph) {
            for (auto& edge : edges) {
                edge.flow = 0;
            }
        }
    }
};

} // namespace max_flow

#endif // MAX_FLOW_BASE_H
