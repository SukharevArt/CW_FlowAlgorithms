#ifndef PUSH_RELABEL_FIXED_H
#define PUSH_RELABEL_FIXED_H

#include "base.h"
#include <limits>
#include <queue>

namespace max_flow {

class PushRelabelFixed : public MaxFlowAlgorithm {
public:
    PushRelabelFixed(int n) : MaxFlowAlgorithm(n) {
        height.resize(n, 0);
        excess.resize(n, 0);
    }
    
    void addEdge(int from, int to, int capacity) {
        MaxFlowAlgorithm::addEdge(from, to, capacity);
    }
    
    int computeMaxFlow(int source, int sink) override {
        resetFlows();
        std::fill(height.begin(), height.end(), 0);
        std::fill(excess.begin(), excess.end(), 0);
        
        // Initialize: set source height to number of vertices
        height[source] = numVertices;
        
        // Push initial flow from source
        for (auto& edge : graph[source]) {
            if (edge.capacity > 0) {
                int flow = edge.capacity;
                edge.flow = flow;
                graph[edge.to][edge.rev].flow = -flow;
                excess[edge.to] += flow;
                excess[source] -= flow;
            }
        }
        
        // Main loop: process vertices with excess flow
        std::queue<int> q;
        for (int i = 0; i < numVertices; i++) {
            if (i != source && i != sink && excess[i] > 0) {
                q.push(i);
            }
        }
        
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            
            if (excess[u] == 0) continue;
            
            bool pushed = false;
            for (auto& edge : graph[u]) {
                if (excess[u] > 0 && edge.capacity - edge.flow > 0 && height[u] == height[edge.to] + 1) {
                    int pushAmount = std::min(excess[u], edge.capacity - edge.flow);
                    edge.flow += pushAmount;
                    graph[edge.to][edge.rev].flow -= pushAmount;
                    excess[u] -= pushAmount;
                    excess[edge.to] += pushAmount;
                    
                    if (edge.to != source && edge.to != sink && excess[edge.to] == pushAmount) {
                        q.push(edge.to);
                    }
                    
                    pushed = true;
                }
            }
            
            if (!pushed && excess[u] > 0) {
                // Relabel
                int minHeight = std::numeric_limits<int>::max();
                for (const auto& edge : graph[u]) {
                    if (edge.capacity - edge.flow > 0) {
                        minHeight = std::min(minHeight, height[edge.to]);
                    }
                }
                
                if (minHeight != std::numeric_limits<int>::max()) {
                    height[u] = minHeight + 1;
                    q.push(u);
                }
            }
        }
        
        // Calculate the max flow (sum of flow into sink)
        int maxFlow = 0;
        for (const auto& edge : graph[sink]) {
            if (edge.flow < 0) {  // Reverse edges have negative flow
                maxFlow -= edge.flow;
            }
        }
        
        return maxFlow;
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
        return "Push-Relabel (Fixed)";
    }
    
    bool isParallelizable() const override {
        return true;
    }
    
    std::string getParallelizationInfo() const override {
        return "Push-Relabel (Fixed) algorithm is highly parallelizable:\n"
               "1. Multiple push operations can be performed simultaneously\n"
               "2. Relabel operations can be parallelized across vertices\n"
               "3. Discharge operations can be executed in parallel\n"
               "4. Global relabeling can use parallel BFS\n"
               "5. Well-suited for GPU implementation due to local operations\n"
               "Consider using parallel priority queues for vertex selection.";
    }

private:
    std::vector<int> height;
    std::vector<int> excess;
};

} // namespace max_flow

#endif // PUSH_RELABEL_FIXED_H
