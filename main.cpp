#include "max_flow_algorithms/test_framework.h"
#include "max_flow_algorithms/graph_io.h"
#include <iostream>
#include <string>
#include <vector>
#include <tuple>

using namespace max_flow;

void printUsage() {
    std::cout << "Usage: max_flow_program [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --help                    Show this help message\n";
    std::cout << "  --load <filename>          Load graph from file and run algorithms\n";
    std::cout << "  --save <filename>          Save generated test graphs to file\n";
    std::cout << "  --format <format>          Specify file format: simple, adjlist, dimacs (default: simple)\n";
    std::cout << "  --test                    Run comprehensive test suite\n";
    std::cout << "  --benchmark               Run performance benchmark\n";
    std::cout << "  --parallel-info           Display parallelization information\n";
    std::cout << "  --large                   Run large graph tests\n";
    std::cout << "\nExamples:\n";
    std::cout << "  max_flow_program --test\n";
    std::cout << "  max_flow_program --load graph.adjlist --format adjlist\n";
    std::cout << "  max_flow_program --save test_graph --format dimacs\n";
    std::cout << "  max_flow_program --large --save large_graph --format adjlist\n";
}

void runLoadedGraph(const std::string& filename, const std::string& format) {
    int numVertices, source, sink;
    std::vector<std::tuple<int, int, int>> edges;
    
    std::cout << "Loading graph from: " << filename << "\n";
    std::cout << "Format: " << format << "\n\n";
    
    bool success = false;
    if (format == "adjlist") {
        success = GraphIO::loadAdjacencyList(filename, numVertices, edges, source, sink);
    } else if (format == "dimacs") {
        success = GraphIO::loadDIMACS(filename, numVertices, edges, source, sink);
    } else {
        success = GraphIO::loadGraph(filename, numVertices, edges, source, sink);
    }
    
    if (!success) {
        std::cerr << "Failed to load graph from file: " << filename << "\n";
        return;
    }
    
    std::cout << "Graph loaded successfully!\n";
    std::cout << "Vertices: " << numVertices << "\n";
    std::cout << "Edges: " << edges.size() << "\n";
    std::cout << "Source: " << source << ", Sink: " << sink << "\n\n";
    
    // Create test framework and run algorithms on loaded graph
    TestFramework framework;
    framework.runSingleGraphTest(numVertices, edges, source, sink);
}

void runWithSave(const std::string& filename, const std::string& format, bool largeGraphs) {
    std::cout << "Generating test graphs and saving to: " << filename << "\n";
    std::cout << "Format: " << format << "\n\n";
    
    TestFramework framework;
    
    if (largeGraphs) {
        std::cout << "Running large graph tests...\n\n";
        framework.runLargeGraphTests(filename, format);
    } else {
        std::cout << "Running standard graph generation...\n\n";
        framework.runComprehensiveTestsWithSave(filename, format);
    }
    
    std::cout << "\nGraphs saved successfully!\n";
}

int main(int argc, char* argv[]) {
    std::cout << "╔═══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║           MAXIMUM FLOW ALGORITHMS IMPLEMENTATION              ║\n";
    std::cout << "╚═══════════════════════════════════════════════════════════════╝\n\n";
    
    // Parse command-line arguments
    std::string loadFile, saveFile, format = "simple";
    bool runTest = false, runBenchmark = false, showParallelInfo = false, runLarge = false;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else if (arg == "--load" && i + 1 < argc) {
            loadFile = argv[++i];
        } else if (arg == "--save" && i + 1 < argc) {
            saveFile = argv[++i];
        } else if (arg == "--format" && i + 1 < argc) {
            format = argv[++i];
            if (format != "simple" && format != "adjlist" && format != "dimacs") {
                std::cerr << "Invalid format. Using 'simple' as default.\n";
                format = "simple";
            }
        } else if (arg == "--test") {
            runTest = true;
        } else if (arg == "--benchmark") {
            runBenchmark = true;
        } else if (arg == "--parallel-info") {
            showParallelInfo = true;
        } else if (arg == "--large") {
            runLarge = true;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            std::cerr << "Use --help for usage information.\n";
            return 1;
        }
    }
    
    TestFramework framework;
    
    // Execute based on flags
    if (!loadFile.empty()) {
        runLoadedGraph(loadFile, format);
    } else if (!saveFile.empty()) {
        runWithSave(saveFile, format, runLarge);
    } else {
        // Default behavior: run all tests
        if (showParallelInfo || argc == 1) {
            std::cout << "Displaying parallelization opportunities for all algorithms...\n\n";
            framework.displayParallelizationInfo();
            std::cout << "\n" << std::string(70, '=') << "\n\n";
        }
        
        if (runTest || argc == 1) {
            std::cout << "Running comprehensive test suite...\n\n";
            framework.runComprehensiveTests();
            std::cout << "\n" << std::string(70, '=') << "\n\n";
        }
        
        if (runBenchmark || argc == 1) {
            std::cout << "Running performance benchmark...\n\n";
            framework.runPerformanceBenchmark();
            std::cout << "\n" << std::string(70, '=') << "\n\n";
        }
        
        if (runLarge) {
            std::cout << "Running large graph tests...\n\n";
            framework.runLargeGraphTests();
            std::cout << "\n" << std::string(70, '=') << "\n\n";
        }
    }
    
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "Program completed successfully!\n";
    std::cout << "Generated files can be found in the current directory:\n";
    std::cout << "- *.graph files (simple format)\n";
    std::cout << "- *.adjlist files (adjacency list format)\n";
    std::cout << "- *.dimacs files (DIMACS format)\n";
    std::cout << "- *_results.csv files (CSV results)\n";
    
    return 0;
}
