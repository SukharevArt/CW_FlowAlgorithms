#include "max_flow_algorithms/test_framework.h"
#include "max_flow_algorithms/graph_generator.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <map>
#include <algorithm>
#include <numeric>
#include <random>

using namespace max_flow;

// CSV Result structure
struct CSVResult {
    std::string testType;
    int testNum;
    int numVertices;
    int numEdges;
    std::string algorithmName;
    int maxFlow;
    double executionTimeMs;
    bool success;
    std::string errorMessage;
};

// Custom graph generator for specific test cases
class CustomGraphGenerator {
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
    
public:
    CustomGraphGenerator(int seed = 42) : gen(seed) {}
    
    // Generate graph with small number of adjacent edges (sparse graph)
    GraphData generateSparseGraph(int numVertices, int avgDegree, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = numVertices;
        data.source = 0;
        data.sink = numVertices - 1;
        
        std::uniform_int_distribution<int> vertexDist(0, numVertices - 1);
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Create a simple path from source to sink
        int current = data.source;
        while (current != data.sink) {
            int next = std::min(current + 1, data.sink);
            data.edges.emplace_back(current, next, capacityDist(gen));
            current = next;
        }
        
        // Add some sparse random edges
        int targetEdges = numVertices * avgDegree / 2;
        while (data.edges.size() < targetEdges) {
            int from = vertexDist(gen);
            int to = vertexDist(gen);
            
            if (from != to && !edgeExists(data.edges, from, to)) {
                int capacity = capacityDist(gen);
                data.edges.emplace_back(from, to, capacity);
            }
        }
        
        return data;
    }
    
    // Generate graph with random number and placement of edges
    GraphData generateRandomPlacementGraph(int numVertices, int numEdges, int maxCapacity = 100) {
        GraphData data;
        data.numVertices = numVertices;
        data.source = 0;
        data.sink = numVertices - 1;
        
        std::uniform_int_distribution<int> vertexDist(0, numVertices - 1);
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Ensure source and sink are connected
        data.edges.emplace_back(data.source, data.sink, capacityDist(gen));
        
        // Generate completely random edges
        for (int i = 0; i < numEdges - 1; i++) {
            int from = vertexDist(gen);
            int to = vertexDist(gen);
            
            if (from != to && !edgeExists(data.edges, from, to)) {
                int capacity = capacityDist(gen);
                data.edges.emplace_back(from, to, capacity);
            }
        }
        
        return data;
    }
    
    // Generate graph with small edge capacities
    GraphData generateSmallCapacityGraph(int numVertices, int numEdges, int maxCapacity = 10) {
        GraphData data;
        data.numVertices = numVertices;
        data.source = 0;
        data.sink = numVertices - 1;
        
        std::uniform_int_distribution<int> vertexDist(0, numVertices - 1);
        std::uniform_int_distribution<int> capacityDist(1, maxCapacity);
        
        // Ensure source and sink are connected
        data.edges.emplace_back(data.source, data.sink, capacityDist(gen));
        
        // Generate edges with small capacities
        for (int i = 0; i < numEdges - 1; i++) {
            int from = vertexDist(gen);
            int to = vertexDist(gen);
            
            if (from != to && !edgeExists(data.edges, from, to)) {
                int capacity = capacityDist(gen);
                data.edges.emplace_back(from, to, capacity);
            }
        }
        
        return data;
    }
};

// Test runner class
class ComprehensiveTestRunner {
private:
    TestFramework framework;
    CustomGraphGenerator generator;
    std::vector<CSVResult> allResults;
    
public:
    ComprehensiveTestRunner() : generator(12345) {}
    
    // Run single test and collect results
    void runSingleTest(const std::string& testType, int testNum, const GraphData& graphData) {
        auto results = framework.runAllAlgorithms(graphData);
        
        for (const auto& result : results) {
            CSVResult csvResult;
            csvResult.testType = testType;
            csvResult.testNum = testNum;
            csvResult.numVertices = graphData.numVertices;
            csvResult.numEdges = graphData.edges.size();
            csvResult.algorithmName = result.algorithmName;
            csvResult.maxFlow = result.maxFlow;
            csvResult.executionTimeMs = result.executionTimeMs;
            csvResult.success = result.success;
            csvResult.errorMessage = result.errorMessage;
            
            allResults.push_back(csvResult);
        }
    }
    
    // Run test series for sparse graphs with different sizes
    void runSparseGraphTests() {
        std::cout << "=== SPARSE GRAPH TESTS (Small number of adjacent edges) ===\n\n";
        
        // Extended range of graph sizes including 2000, 5000, 10000, 50000
        std::vector<int> graphSizes = {10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 50000};
        int testsPerSize = 15; // 15 tests per size as requested
        
        for (int numVertices : graphSizes) {
            int avgDegree = 2;
            
            std::cout << "Testing sparse graphs: " << numVertices << " vertices, avg degree " << avgDegree << "\n";
            
            for (int i = 0; i < testsPerSize; i++) {
                auto graph = generator.generateSparseGraph(numVertices, avgDegree);
                runSingleTest("Sparse", i + 1, graph);
                
                if ((i + 1) % 5 == 0) {
                    std::cout << "  Test " << (i + 1) << "/" << testsPerSize << " completed\n";
                }
            }
            std::cout << "  All " << testsPerSize << " tests completed for " << numVertices << " vertices\n\n";
        }
    }
    
    // Run test series for random placement graphs with different sizes
    void runRandomPlacementTests() {
        std::cout << "=== RANDOM PLACEMENT GRAPH TESTS (Random number and placement of edges) ===\n\n";
        
        // Extended range of graph sizes with appropriate edge counts including 2000, 5000, 10000
        std::vector<std::pair<int, int>> testConfigs = {
            {10, 30},      // 10 vertices, 30 edges
            {20, 50},      // 20 vertices, 50 edges
            {50, 200},     // 50 vertices, 200 edges
            {100, 500},    // 100 vertices, 500 edges
            {200, 1500},   // 200 vertices, 1500 edges
            {500, 3000},   // 500 vertices, 3000 edges
            {1000, 6000},  // 1000 vertices, 6000 edges
            {2000, 12000}, // 2000 vertices, 12000 edges
            {5000, 30000}, // 5000 vertices, 30000 edges
            {10000, 60000} // 10000 vertices, 60000 edges
        };
        int testsPerSize = 15; // 15 tests per size as requested
        
        for (const auto& config : testConfigs) {
            int numVertices = config.first;
            int numEdges = config.second;
            
            std::cout << "Testing random placement graphs: " << numVertices << " vertices, " << numEdges << " edges\n";
            
            for (int i = 0; i < testsPerSize; i++) {
                auto graph = generator.generateRandomPlacementGraph(numVertices, numEdges);
                runSingleTest("RandomPlacement", i + 1, graph);
                
                if ((i + 1) % 5 == 0) {
                    std::cout << "  Test " << (i + 1) << "/" << testsPerSize << " completed\n";
                }
            }
            std::cout << "  All " << testsPerSize << " tests completed for " << numVertices << " vertices\n\n";
        }
    }
    
    // Run test series for small capacity graphs with different sizes
    void runSmallCapacityTests() {
        std::cout << "=== SMALL CAPACITY GRAPH TESTS (Small edge capacities) ===\n\n";
        
        // Extended range of graph sizes with appropriate edge counts including 2000, 5000, 10000
        std::vector<std::pair<int, int>> testConfigs = {
            {10, 30},      // 10 vertices, 30 edges
            {20, 50},      // 20 vertices, 50 edges
            {50, 200},     // 50 vertices, 200 edges
            {100, 500},    // 100 vertices, 500 edges
            {200, 1500},   // 200 vertices, 1500 edges
            {500, 3000},   // 500 vertices, 3000 edges
            {1000, 6000},  // 1000 vertices, 6000 edges
            {2000, 12000}, // 2000 vertices, 12000 edges
            {5000, 30000}, // 5000 vertices, 30000 edges
            {10000, 60000} // 10000 vertices, 60000 edges
        };
        int testsPerSize = 15; // 15 tests per size as requested
        
        for (const auto& config : testConfigs) {
            int numVertices = config.first;
            int numEdges = config.second;
            
            std::cout << "Testing small capacity graphs: " << numVertices << " vertices, " << numEdges << " edges\n";
            
            for (int i = 0; i < testsPerSize; i++) {
                auto graph = generator.generateSmallCapacityGraph(numVertices, numEdges, 10);
                runSingleTest("SmallCapacity", i + 1, graph);
                
                if ((i + 1) % 5 == 0) {
                    std::cout << "  Test " << (i + 1) << "/" << testsPerSize << " completed\n";
                }
            }
            std::cout << "  All " << testsPerSize << " tests completed for " << numVertices << " vertices\n\n";
        }
    }
    
    // Export results to CSV
    void exportToCSV(const std::string& filename) {
        std::ofstream file(filename);
        
        if (!file.is_open()) {
            std::cerr << "Error: Could not open file " << filename << " for writing\n";
            return;
        }
        
        // Write CSV header
        file << "TestType,TestNum,NumVertices,NumEdges,AlgorithmName,MaxFlow,ExecutionTimeMs,Success,ErrorMessage\n";
        
        // Write data rows
        for (const auto& result : allResults) {
            file << result.testType << ","
                 << result.testNum << ","
                 << result.numVertices << ","
                 << result.numEdges << ","
                 << result.algorithmName << ","
                 << result.maxFlow << ","
                 << std::fixed << std::setprecision(6) << result.executionTimeMs << ","
                 << (result.success ? "true" : "false") << ","
                 << "\"" << result.errorMessage << "\"\n";
        }
        
        file.close();
        std::cout << "Results exported to " << filename << "\n";
    }
    
    // Run all test series
    void runAllTestSeries() {
        std::cout << "=== COMPREHENSIVE MAX FLOW ALGORITHM TESTING ===\n";
        std::cout << "Testing different graph sizes with 15 tests per size\n\n";
        
        auto startTime = std::chrono::high_resolution_clock::now();
        
        // Run different test types
        runSparseGraphTests();
        runRandomPlacementTests();
        runSmallCapacityTests();
        
        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);
        
        std::cout << "=== ALL TESTS COMPLETED ===\n";
        std::cout << "Total tests run: " << allResults.size() << "\n";
        std::cout << "Total time: " << duration.count() << " seconds\n";
        
        // Export results
        exportToCSV("comprehensive_test_results_extended.csv");
    }
    
    // Generate summary statistics
    void generateSummaryStatistics() {
        std::cout << "\n=== SUMMARY STATISTICS ===\n\n";
        
        // Group results by algorithm, test type, and graph size
        std::map<std::string, std::map<std::string, std::map<int, std::vector<double>>>> timingData;
        
        for (const auto& result : allResults) {
            if (result.success) {
                timingData[result.algorithmName][result.testType][result.numVertices].push_back(result.executionTimeMs);
            }
        }
        
        // Calculate and display statistics for each algorithm
        for (const auto& algoData : timingData) {
            std::cout << "Algorithm: " << algoData.first << "\n";
            
            for (const auto& typeData : algoData.second) {
                std::cout << "  " << typeData.first << ":\n";
                
                for (const auto& sizeData : typeData.second) {
                    const auto& times = sizeData.second;
                    if (times.empty()) continue;
                    
                    double sum = std::accumulate(times.begin(), times.end(), 0.0);
                    double mean = sum / times.size();
                    
                    std::vector<double> sortedTimes = times;
                    std::sort(sortedTimes.begin(), sortedTimes.end());
                    double median = sortedTimes[sortedTimes.size() / 2];
                    
                    double minTime = *std::min_element(times.begin(), times.end());
                    double maxTime = *std::max_element(times.begin(), times.end());
                    
                    std::cout << "    " << sizeData.first << " vertices:\n";
                    std::cout << "      Tests: " << times.size() << "\n";
                    std::cout << "      Mean: " << std::fixed << std::setprecision(4) << mean << " ms\n";
                    std::cout << "      Median: " << median << " ms\n";
                    std::cout << "      Min: " << minTime << " ms\n";
                    std::cout << "      Max: " << maxTime << " ms\n";
                }
            }
            std::cout << "\n";
        }
    }
};

int main() {
    std::cout << "Max Flow Algorithm Comprehensive Testing\n";
    std::cout << "========================================\n\n";
    
    ComprehensiveTestRunner runner;
    
    // Run all test series
    runner.runAllTestSeries();
    
    // Generate summary statistics
    runner.generateSummaryStatistics();
    
    std::cout << "\nTesting completed successfully!\n";
    
    return 0;
}