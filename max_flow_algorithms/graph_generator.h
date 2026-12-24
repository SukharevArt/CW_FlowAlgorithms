#ifndef GRAPH_GENERATOR_H
#define GRAPH_GENERATOR_H

#include <vector>
#include <random>
#include <tuple>
#include <algorithm>
#include <iostream>

namespace max_flow {

struct GraphData {
    int numVertices;
    int source;
    int sink;
    std::vector<std::tuple<int, int, int>> edges; // (from, to, capacity)
};

class GraphGenerator {
public:
    GraphGenerator(int seed = 42) : gen(seed) {}
    
    // Generate a random directed graph
    GraphData generateRandomGraph(int numVertices, int numEdges, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = numVertices;
        data.source = 0;
        data.sink = numVertices - 1;
        
        std::uniform_int_distribution<int> vertexDist(0, numVertices - 1);
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Ensure source and sink are connected
        data.edges.emplace_back(data.source, data.sink, capacityDist(gen));
        
        // Generate random edges
        for (int i = 0; i < numEdges - 1; i++) {
            int from = vertexDist(gen);
            int to = vertexDist(gen);
            
            // Avoid self-loops and duplicate edges
            if (from != to && !edgeExists(data.edges, from, to)) {
                int capacity = capacityDist(gen);
                data.edges.emplace_back(from, to, capacity);
            }
        }
        
        return data;
    }
    
    // Generate a bipartite graph
    GraphData generateBipartiteGraph(int leftSize, int rightSize, int numEdges, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = leftSize + rightSize + 2; // +2 for source and sink
        data.source = 0;
        data.sink = data.numVertices - 1;
        
        std::uniform_int_distribution<int> leftDist(1, leftSize);
        std::uniform_int_distribution<int> rightDist(leftSize + 1, leftSize + rightSize);
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Connect source to left side
        for (int i = 1; i <= leftSize; i++) {
            data.edges.emplace_back(data.source, i, capacityDist(gen));
        }
        
        // Connect right side to sink
        for (int i = leftSize + 1; i <= leftSize + rightSize; i++) {
            data.edges.emplace_back(i, data.sink, capacityDist(gen));
        }
        
        // Generate random edges between left and right sides
        for (int i = 0; i < numEdges; i++) {
            int from = leftDist(gen);
            int to = rightDist(gen);
            
            if (!edgeExists(data.edges, from, to)) {
                int capacity = capacityDist(gen);
                data.edges.emplace_back(from, to, capacity);
            }
        }
        
        return data;
    }
    
    // Generate a layered network graph
    GraphData generateLayeredGraph(int layers, int verticesPerLayer, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = layers * verticesPerLayer + 2;
        data.source = 0;
        data.sink = data.numVertices - 1;
        
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Connect source to first layer
        for (int i = 1; i <= verticesPerLayer; i++) {
            data.edges.emplace_back(data.source, i, capacityDist(gen));
        }
        
        // Connect layers
        for (int layer = 0; layer < layers - 1; layer++) {
            for (int i = 0; i < verticesPerLayer; i++) {
                int from = layer * verticesPerLayer + i + 1;
                for (int j = 0; j < verticesPerLayer; j++) {
                    int to = (layer + 1) * verticesPerLayer + j + 1;
                    data.edges.emplace_back(from, to, capacityDist(gen));
                }
            }
        }
        
        // Connect last layer to sink
        for (int i = (layers - 1) * verticesPerLayer + 1; i <= layers * verticesPerLayer; i++) {
            data.edges.emplace_back(i, data.sink, capacityDist(gen));
        }
        
        return data;
    }
    
    // Generate a grid graph
    GraphData generateGridGraph(int rows, int cols, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = rows * cols + 2;
        data.source = 0;
        data.sink = data.numVertices - 1;
        
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Connect source to top row
        for (int j = 0; j < cols; j++) {
            data.edges.emplace_back(data.source, j + 1, capacityDist(gen));
        }
        
        // Connect grid cells
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                int current = i * cols + j + 1;
                
                // Right neighbor
                if (j < cols - 1) {
                    int right = i * cols + j + 2;
                    data.edges.emplace_back(current, right, capacityDist(gen));
                }
                
                // Bottom neighbor
                if (i < rows - 1) {
                    int bottom = (i + 1) * cols + j + 1;
                    data.edges.emplace_back(current, bottom, capacityDist(gen));
                }
            }
        }
        
        // Connect bottom row to sink
        for (int j = 0; j < cols; j++) {
            int bottomRow = (rows - 1) * cols + j + 1;
            data.edges.emplace_back(bottomRow, data.sink, capacityDist(gen));
        }
        
        return data;
    }
    
    // Generate a complete graph
    GraphData generateCompleteGraph(int numVertices, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = numVertices;
        data.source = 0;
        data.sink = numVertices - 1;
        
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        for (int i = 0; i < numVertices; i++) {
            for (int j = 0; j < numVertices; j++) {
                if (i != j) {
                    data.edges.emplace_back(i, j, capacityDist(gen));
                }
            }
        }
        
        return data;
    }
    
    // Print graph information
    void printGraphInfo(const GraphData& data) const {
        std::cout << "Graph Information:\n";
        std::cout << "  Vertices: " << data.numVertices << "\n";
        std::cout << "  Edges: " << data.edges.size() << "\n";
        std::cout << "  Source: " << data.source << "\n";
        std::cout << "  Sink: " << data.sink << "\n";
    }

private:
    std::mt19937 gen;
    
    bool edgeExists(const std::vector<std::tuple<int, int, int>>& edges, int from, int to) {
        for (const auto& edge : edges) {
            if (std::get<0>(edge) == from && std::get<1>(edge) == to) {
                return true;
            }
        }
        return false;
    }
};

} // namespace max_flow

#endif // GRAPH_GENERATOR_H
