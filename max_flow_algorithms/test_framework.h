#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include "base.h"
#include "ford_fulkerson.h"
#include "edmonds_karp.h"
#include "dinic.h"
#include "push_relabel.h"
#include "push_relabel_fixed.h"
#include "capacity_scaling.h"
#include "graph_generator.h"
#include "graph_io.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <string>
#include <tuple>
#include <memory>
#include <fstream>
#include <limits>
#include <utility>

namespace max_flow {

struct TestResult {
    std::string algorithmName;
    int maxFlow;
    double executionTimeMs;
    bool success;
    std::string errorMessage;
};

class TestFramework {
public:
    TestFramework() = default;
    
    // Run all algorithms on a given graph
    std::vector<TestResult> runAllAlgorithms(const GraphData& graphData) {
        std::vector<TestResult> results;
        
        // Test Ford-Fulkerson
        results.push_back(testAlgorithm<FordFulkerson>(graphData, "Ford-Fulkerson"));
        
        // Test Edmonds-Karp
        results.push_back(testAlgorithm<EdmondsKarp>(graphData, "Edmonds-Karp"));
        
        // Test Dinic
        results.push_back(testAlgorithm<Dinic>(graphData, "Dinic"));
        
        // Test Push-Relabel
        results.push_back(testAlgorithm<PushRelabel>(graphData, "Push-Relabel"));
        
        // Test Push-Relabel Fixed
        results.push_back(testAlgorithm<PushRelabelFixed>(graphData, "Push-Relabel (Fixed)"));
        
        // Test Capacity Scaling
        results.push_back(testAlgorithm<CapacityScaling>(graphData, "Capacity Scaling"));
        
        return results;
    }
    
    // Run comprehensive test suite
    void runComprehensiveTests() {
        std::cout << "=== COMPREHENSIVE MAX FLOW ALGORITHM TEST SUITE ===\n\n";
        
        GraphGenerator generator;
        
        // Test 1: Small random graph
        std::cout << "Test 1: Small Random Graph (10 vertices, 20 edges)\n";
        auto graph1 = generator.generateRandomGraph(10, 20, 50);
        runAndDisplayResults(graph1);
        
        // Test 2: Medium random graph
        std::cout << "\nTest 2: Medium Random Graph (50 vertices, 200 edges)\n";
        auto graph2 = generator.generateRandomGraph(50, 200, 100);
        runAndDisplayResults(graph2);
        
        // Test 3: Large random graph
        std::cout << "\nTest 3: Large Random Graph (100 vertices, 500 edges)\n";
        auto graph3 = generator.generateRandomGraph(100, 500, 200);
        runAndDisplayResults(graph3);
        
        // Test 4: Bipartite graph
        std::cout << "\nTest 4: Bipartite Graph (10x10, 50 edges)\n";
        auto graph4 = generator.generateBipartiteGraph(10, 10, 50, 100);
        runAndDisplayResults(graph4);
        
        // Test 5: Layered network
        std::cout << "\nTest 5: Layered Network (5 layers, 10 vertices per layer)\n";
        auto graph5 = generator.generateLayeredGraph(5, 10, 100);
        runAndDisplayResults(graph5);
        
        // Test 6: Grid graph
        std::cout << "\nTest 6: Grid Graph (10x10)\n";
        auto graph6 = generator.generateGridGraph(10, 10, 50);
        runAndDisplayResults(graph6);
        
        // Test 7: Complete graph (small)
        std::cout << "\nTest 7: Complete Graph (8 vertices)\n";
        auto graph7 = generator.generateCompleteGraph(8, 50);
        runAndDisplayResults(graph7);
        
        std::cout << "\n=== TEST SUITE COMPLETED ===\n";
    }
    
    // Run performance benchmark
    void runPerformanceBenchmark() {
        std::cout << "=== PERFORMANCE BENCHMARK ===\n\n";
        
        GraphGenerator generator;
        
        std::vector<std::pair<int, int>> testCases = {
            {20, 100},   // Small
            {50, 300},   // Medium
            {100, 800},  // Large
            {200, 2000}  // Very Large
        };
        
        for (const auto& testCase : testCases) {
            int vertices = testCase.first;
            int edges = testCase.second;
            
            std::cout << "Benchmark: " << vertices << " vertices, " << edges << " edges\n";
            
            auto graph = generator.generateRandomGraph(vertices, edges, 100);
            auto results = runAllAlgorithms(graph);
            
            displayBenchmarkResults(results);
            std::cout << "\n";
        }
        
        std::cout << "=== BENCHMARK COMPLETED ===\n";
    }
    
    // Display parallelization information
    void displayParallelizationInfo() {
        std::cout << "=== PARALLELIZATION OPPORTUNITIES ===\n\n";
        
        std::vector<std::unique_ptr<MaxFlowAlgorithm>> algorithms;
        algorithms.push_back(std::make_unique<FordFulkerson>(10));
        algorithms.push_back(std::make_unique<EdmondsKarp>(10));
        algorithms.push_back(std::make_unique<Dinic>(10));
        algorithms.push_back(std::make_unique<PushRelabel>(10));
        algorithms.push_back(std::make_unique<PushRelabelFixed>(10));
        algorithms.push_back(std::make_unique<CapacityScaling>(10));
        
        for (const auto& algorithm : algorithms) {
            std::cout << "Algorithm: " << algorithm->getName() << "\n";
            std::cout << "Parallelizable: " << (algorithm->isParallelizable() ? "Yes" : "No") << "\n";
            std::cout << "Details: " << algorithm->getParallelizationInfo() << "\n\n";
        }
    }
    
    // Run single graph test (for loaded graphs)
    void runSingleGraphTest(int numVertices, const std::vector<std::tuple<int, int, int>>& edges, int source, int sink) {
        std::cout << "=== RUNNING ALGORITHMS ON LOADED GRAPH ===\n\n";
        
        GraphData graphData;
        graphData.numVertices = numVertices;
        graphData.edges = edges;
        graphData.source = source;
        graphData.sink = sink;
        
        GraphGenerator generator;
        generator.printGraphInfo(graphData);
        
        auto results = runAllAlgorithms(graphData);
        displayResults(results);
        
        std::cout << "\n=== SINGLE GRAPH TEST COMPLETED ===\n";
    }
    
    // Run comprehensive tests with save functionality
    void runComprehensiveTestsWithSave(const std::string& filename, const std::string& format) {
        std::cout << "=== COMPREHENSIVE TESTS WITH SAVE ===\n\n";
        
        GraphGenerator generator;
        
        // Generate and save various test graphs
        std::vector<std::pair<std::string, GraphData>> testGraphs;
        
        // Test 1: Small random graph
        auto graph1 = generator.generateRandomGraph(10, 20, 50);
        testGraphs.push_back({"small_random", graph1});
        
        // Test 2: Medium random graph
        auto graph2 = generator.generateRandomGraph(50, 200, 100);
        testGraphs.push_back({"medium_random", graph2});
        
        // Test 3: Bipartite graph
        auto graph3 = generator.generateBipartiteGraph(10, 10, 50, 100);
        testGraphs.push_back({"bipartite", graph3});
        
        // Test 4: Layered network
        auto graph4 = generator.generateLayeredGraph(5, 10, 100);
        testGraphs.push_back({"layered", graph4});
        
        // Save all graphs
        for (const auto& [name, graphData] : testGraphs) {
            std::string fullFilename = filename + "_" + name;
            bool success = false;
            
            if (format == "adjlist") {
                fullFilename += ".adjlist";
                success = GraphIO::saveAdjacencyList(fullFilename, graphData.numVertices,
                                                   graphData.edges, graphData.source, graphData.sink);
            } else if (format == "dimacs") {
                fullFilename += ".dimacs";
                success = GraphIO::saveDIMACS(fullFilename, graphData.numVertices,
                                            graphData.edges, graphData.source, graphData.sink);
            } else {
                fullFilename += ".graph";
                success = GraphIO::saveGraph(fullFilename, graphData.numVertices,
                                           graphData.edges, graphData.source, graphData.sink);
            }
            
            if (success) {
                std::cout << "Saved " << name << " graph to: " << fullFilename << "\n";
            } else {
                std::cerr << "Failed to save " << name << " graph\n";
            }
        }
        
        // Run tests on the graphs
        for (const auto& [name, graphData] : testGraphs) {
            std::cout << "\nTesting " << name << " graph:\n";
            runAndDisplayResults(graphData);
        }
        
        std::cout << "\n=== COMPREHENSIVE TESTS WITH SAVE COMPLETED ===\n";
    }
    
    // Run large graph tests
    void runLargeGraphTests() {
        runLargeGraphTests("", "");
    }
    
    // Run large graph tests with optional save functionality
    void runLargeGraphTests(const std::string& filename, const std::string& format) {
        std::cout << "=== LARGE GRAPH TESTING ===\n\n";
        
        GraphGenerator generator;
        
        std::vector<std::pair<std::string, GraphData>> largeGraphs;
        
        // Generate large graphs
        std::cout << "Generating large graphs...\n\n";
        
        auto graph1 = generator.generateRandomGraph(500, 2000, 1000);
        largeGraphs.push_back({"large_500", graph1});
        
        auto graph2 = generator.generateRandomGraph(1000, 5000, 2000);
        largeGraphs.push_back({"large_1000", graph2});
        
        auto graph3 = generator.generateBipartiteGraph(50, 50, 1000, 500);
        largeGraphs.push_back({"bipartite_large", graph3});
        
        auto graph4 = generator.generateLayeredGraph(10, 50, 500);
        largeGraphs.push_back({"layered_large", graph4});
        
        // Save graphs if filename is provided
        if (!filename.empty()) {
            for (const auto& [name, graphData] : largeGraphs) {
                std::string fullFilename = filename + "_" + name;
                bool success = false;
                
                if (format == "adjlist") {
                    fullFilename += ".adjlist";
                    success = GraphIO::saveAdjacencyList(fullFilename, graphData.numVertices,
                                                       graphData.edges, graphData.source, graphData.sink);
                } else if (format == "dimacs") {
                    fullFilename += ".dimacs";
                    success = GraphIO::saveDIMACS(fullFilename, graphData.numVertices,
                                                graphData.edges, graphData.source, graphData.sink);
                } else {
                    fullFilename += ".graph";
                    success = GraphIO::saveGraph(fullFilename, graphData.numVertices,
                                               graphData.edges, graphData.source, graphData.sink);
                }
                
                if (success) {
                    std::cout << "Saved " << name << " graph to: " << fullFilename << "\n";
                } else {
                    std::cerr << "Failed to save " << name << " graph\n";
                }
            }
            std::cout << "\n";
        }
        
        // Run tests on large graphs
        for (const auto& [name, graphData] : largeGraphs) {
            std::cout << "Testing " << name << " graph:\n";
            generator.printGraphInfo(graphData);
            
            auto results = runAllAlgorithms(graphData);
            displayResults(results);
            
            // Save results to CSV
            if (!filename.empty()) {
                std::string resultsFilename = filename + "_" + name + "_results.csv";
                
                // Extract data from results
                std::vector<std::string> algorithmNames;
                std::vector<int> maxFlows;
                std::vector<double> times;
                
                for (const auto& result : results) {
                    if (!result.success) continue;
                    algorithmNames.push_back(result.algorithmName);
                    maxFlows.push_back(result.maxFlow);
                    times.push_back(result.executionTimeMs);
                }
                
                GraphIO::saveResultsCSV(resultsFilename, algorithmNames, maxFlows, times);
                std::cout << "Results saved to: " << resultsFilename << "\n";
            }
            
            std::cout << "\n";
        }
        
        std::cout << "=== LARGE GRAPH TESTING COMPLETED ===\n";
    }

private:
    template<typename AlgorithmType>
    TestResult testAlgorithm(const GraphData& graphData, const std::string& name) {
        TestResult result{};
        result.algorithmName = name;
        result.success = false;
        
        try {
            AlgorithmType algorithm(graphData.numVertices);
            
            // Build graph
            for (const auto& edge : graphData.edges) {
                algorithm.addEdge(std::get<0>(edge), std::get<1>(edge), std::get<2>(edge));
            }
            
            // Measure execution time
            auto start = std::chrono::high_resolution_clock::now();
            result.maxFlow = algorithm.computeMaxFlow(graphData.source, graphData.sink);
            auto end = std::chrono::high_resolution_clock::now();
            
            result.executionTimeMs = std::chrono::duration<double, std::milli>(end - start).count();
            algorithm.verifyMaxFlow(graphData.source, graphData.sink, result.maxFlow);
            result.success = true;
            
        } catch (const std::exception& e) {
            result.errorMessage = e.what();
        }
        
        return result;
    }
    
    void runAndDisplayResults(const GraphData& graphData) {
        GraphGenerator generator;
        generator.printGraphInfo(graphData);
        
        auto results = runAllAlgorithms(graphData);
        displayResults(results);
    }
    
    void displayResults(const std::vector<TestResult>& results) {
        std::cout << "\n" << std::left << std::setw(20) << "Algorithm" 
                  << std::setw(15) << "Max Flow" 
                  << std::setw(20) << "Time (ms)" 
                  << "Status\n";
        std::cout << std::string(70, '-') << "\n";
        
        for (const auto& result : results) {
            std::cout << std::left << std::setw(20) << result.algorithmName
                      << std::setw(15) << (result.success ? std::to_string(result.maxFlow) : "N/A")
                      << std::setw(20) << (result.success ? std::to_string(result.executionTimeMs) : "N/A")
                      << (result.success ? "✓ Success" : "✗ Failed: " + result.errorMessage) << "\n";
        }
    }
    
    void displayBenchmarkResults(const std::vector<TestResult>& results) {
        std::cout << std::left << std::setw(20) << "Algorithm" 
                  << std::setw(15) << "Max Flow" 
                  << std::setw(20) << "Time (ms)" 
                  << "Performance\n";
        std::cout << std::string(70, '-') << "\n";
        
        // Find fastest algorithm
        double minTime = std::numeric_limits<double>::max();
        for (auto& result : results) {
            if (result.success) {
                minTime = std::min(minTime, result.executionTimeMs);
            }
        }
        
        for (auto& result : results) {
            std::string performance;
            if (result.success) {
                double speedup = minTime / result.executionTimeMs;
                if (speedup > 0.9) {
                    performance = "★★★★★ (Fastest)";
                } else if (speedup > 0.7) {
                    performance = "★★★★☆";
                } else if (speedup > 0.5) {
                    performance = "★★★☆☆";
                } else if (speedup > 0.3) {
                    performance = "★★☆☆☆";
                } else {
                    performance = "★☆☆☆☆ (Slowest)";
                }
            } else {
                performance = "Failed";
            }
            
            std::cout << std::left << std::setw(20) << result.algorithmName
                      << std::setw(15) << (result.success ? std::to_string(result.maxFlow) : "N/A")
                      << std::setw(20) << (result.success ? std::to_string(result.executionTimeMs) : "N/A")
                      << performance << "\n";
        }
    }
    
};

} // namespace max_flow

#endif // TEST_FRAMEWORK_H
