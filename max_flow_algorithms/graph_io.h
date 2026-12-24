#ifndef GRAPH_IO_H
#define GRAPH_IO_H

#include "base.h"
#include <fstream>
#include <string>
#include <vector>
#include <tuple>
#include <sstream>
#include <iostream>

namespace max_flow {

class GraphIO {
public:
    // Save graph to file in simple format
    static bool saveGraph(const std::string& filename, int numVertices, 
                         const std::vector<std::tuple<int, int, int>>& edges,
                         int source, int sink) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file << numVertices << " " << source << " " << sink << "\n";
        file << edges.size() << "\n";
        
        for (const auto& edge : edges) {
            file << std::get<0>(edge) << " " << std::get<1>(edge) << " " 
                 << std::get<2>(edge) << "\n";
        }
        
        file.close();
        return true;
    }
    
    // Load graph from file
    static bool loadGraph(const std::string& filename, int& numVertices,
                         std::vector<std::tuple<int, int, int>>& edges,
                         int& source, int& sink) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file >> numVertices >> source >> sink;
        
        int numEdges;
        file >> numEdges;
        
        edges.clear();
        for (int i = 0; i < numEdges; i++) {
            int from, to, capacity;
            file >> from >> to >> capacity;
            edges.emplace_back(from, to, capacity);
        }
        
        file.close();
        return true;
    }
    
    // Save graph in adjacency list format
    static bool saveAdjacencyList(const std::string& filename, int numVertices,
                                  const std::vector<std::tuple<int, int, int>>& edges,
                                  int source, int sink) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file << "# Adjacency List Format\n";
        file << "# Vertices: " << numVertices << "\n";
        file << "# Source: " << source << ", Sink: " << sink << "\n";
        file << "# Format: vertex -> neighbor1(capacity1) neighbor2(capacity2) ...\n\n";
        
        // Build adjacency list
        std::vector<std::vector<std::pair<int, int>>> adjList(numVertices);
        for (const auto& edge : edges) {
            int from = std::get<0>(edge);
            int to = std::get<1>(edge);
            int capacity = std::get<2>(edge);
            adjList[from].emplace_back(to, capacity);
        }
        
        // Write adjacency list
        for (int v = 0; v < numVertices; v++) {
            file << v << " -> ";
            for (size_t i = 0; i < adjList[v].size(); i++) {
                file << adjList[v][i].first << "(" << adjList[v][i].second << ")";
                if (i < adjList[v].size() - 1) {
                    file << " ";
                }
            }
            file << "\n";
        }
        
        file.close();
        return true;
    }
    
    // Load graph from adjacency list format
    static bool loadAdjacencyList(const std::string& filename, int& numVertices,
                                   std::vector<std::tuple<int, int, int>>& edges,
                                   int& source, int& sink) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        std::string line;
        numVertices = 0;
        source = 0;
        sink = -1;
        edges.clear();
        
        while (std::getline(file, line)) {
            // Skip comments and empty lines
            if (line.empty() || line[0] == '#') {
                if (line.rfind("# Vertices:", 0) == 0) {
                    int declared;
                    std::istringstream count(line.substr(11));
                    if (!(count >> declared) || declared < 0) return false;
                    numVertices = std::max(numVertices, declared);
                }
                // Parse source and sink from comments
                if (line.find("Source:") != std::string::npos) {
                    size_t pos = line.find("Source:");
                    source = std::stoi(line.substr(pos + 7));
                }
                if (line.find("Sink:") != std::string::npos) {
                    size_t pos = line.find("Sink:");
                    sink = std::stoi(line.substr(pos + 5));
                }
                continue;
            }
            
            // Parse adjacency list line: vertex -> neighbor1(capacity1) neighbor2(capacity2) ...
            std::istringstream iss(line);
            int vertex;
            std::string arrow;
            if (!(iss >> vertex >> arrow) || arrow != "->" || vertex < 0 ||
                vertex == std::numeric_limits<int>::max()) return false;
            
            if (vertex >= numVertices) {
                numVertices = vertex + 1;
            }
            
            std::string neighbor;
            while (iss >> neighbor) {
                // Parse neighbor(capacity)
                size_t paren_pos = neighbor.find('(');
                if (paren_pos != std::string::npos) {
                    int to = std::stoi(neighbor.substr(0, paren_pos));
                    size_t end_paren = neighbor.find(')');
                    int capacity = std::stoi(neighbor.substr(paren_pos + 1, end_paren - paren_pos - 1));
                    if (to < 0 || to == std::numeric_limits<int>::max()) return false;
                    numVertices = std::max(numVertices, to + 1);
                    edges.emplace_back(vertex, to, capacity);
                }
            }
        }
        
        file.close();
        return true;
    }
    
    // Save graph in DIMACS format
    static bool saveDIMACS(const std::string& filename, int numVertices,
                          const std::vector<std::tuple<int, int, int>>& edges,
                          int source, int sink) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file << "c Max Flow Problem in DIMACS format\n";
        file << "c Problem: max flow\n";
        file << "p max " << numVertices << " " << edges.size() << "\n";
        file << "n " << (source + 1) << " s\n";  // DIMACS uses 1-based indexing
        file << "n " << (sink + 1) << " t\n";
        
        for (const auto& edge : edges) {
            int from = std::get<0>(edge);
            int to = std::get<1>(edge);
            int capacity = std::get<2>(edge);
            file << "a " << (from + 1) << " " << (to + 1) << " " << capacity << "\n";
        }
        
        file.close();
        return true;
    }
    
    // Load graph from DIMACS format
    static bool loadDIMACS(const std::string& filename, int& numVertices,
                          std::vector<std::tuple<int, int, int>>& edges,
                          int& source, int& sink) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        std::string line;
        source = -1;
        sink = -1;
        edges.clear();
        
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == 'c') {
                continue;
            }
            
            std::istringstream iss(line);
            char type;
            iss >> type;
            
            if (type == 'p') {
                std::string problem;
                iss >> problem >> numVertices;
                int numEdges;
                iss >> numEdges;
                edges.reserve(numEdges);
            } else if (type == 'n') {
                int node;
                std::string nodeType;
                iss >> node >> nodeType;
                if (nodeType == "s") {
                    source = node - 1;  // Convert to 0-based
                } else if (nodeType == "t") {
                    sink = node - 1;    // Convert to 0-based
                }
            } else if (type == 'a') {
                int from, to, capacity;
                iss >> from >> to >> capacity;
                edges.emplace_back(from - 1, to - 1, capacity);  // Convert to 0-based
            }
        }
        
        file.close();
        return source != -1 && sink != -1;
    }
    
    // Save test results to CSV
    static bool saveResultsCSV(const std::string& filename,
                               const std::vector<std::string>& algorithmNames,
                               const std::vector<int>& maxFlows,
                               const std::vector<double>& times) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }
        
        file << "Algorithm,Max Flow,Time (ms)\n";
        
        for (size_t i = 0; i < algorithmNames.size(); i++) {
            file << algorithmNames[i] << "," << maxFlows[i] << "," << times[i] << "\n";
        }
        
        file.close();
        return true;
    }
};

} // namespace max_flow

#endif // GRAPH_IO_H
