#include "max_flow_algorithms/test_framework.h"
#include "max_flow_algorithms/graph_io.h"
#include "max_flow_algorithms/incremental_dinic.h"
#include "max_flow_algorithms/bipartite_matching.h"
#include "max_flow_algorithms/parallel_push_relabel.h"
#include "max_flow_algorithms/weighted_assignment.h"
#include "max_flow_algorithms/min_cut.h"
#include <iostream>
#include <string>
#include <vector>
#include <tuple>

using namespace max_flow;

void printUsage() {
    std::cout << "Usage: max_flow_program [options]\n\n";
    std::cout << "  --updates                 Read a network and signed capacity changes from stdin\n";
    std::cout << "  --matching                Read allowed pairs and print maximum matching from stdin\n";
    std::cout << "  --batch-updates           Read batches of absolute capacities from stdin\n";
    std::cout << "  --parallel THREADS        Solve a network using synchronous Push-Relabel\n";
    std::cout << "  --assign-cost             Read worker quotas and priced offers from stdin\n";
    std::cout << "  --min-cut                 Directed s-t cut: N M S T, then M arcs (u v capacity)\n";
    std::cout << "  --global-min-cut          Undirected global cut: N M, then M edges (u v weight)\n";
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

int runApplication(const std::string& mode, int threads) {
    if (mode == "--assign-cost") {
        int workers, jobs, count;
        if (!(std::cin >> workers >> jobs >> count) || workers < 0 || jobs < 0 || count < 0)
            throw std::invalid_argument("Expected worker, job and offer counts");
        std::vector<int> quotas(workers);
        for (auto& quota : quotas) if (!(std::cin >> quota)) throw std::invalid_argument("Expected quotas");
        std::vector<std::tuple<int, int, int>> offers;
        for (int i = 0; i < count; ++i) {
            int u, j, cost;
            if (!(std::cin >> u >> j >> cost)) throw std::invalid_argument("Expected worker job cost");
            offers.emplace_back(u, j, cost);
        }
        auto start = std::chrono::steady_clock::now();
        auto result = assignWithCosts(quotas, jobs, offers);
        auto elapsed = std::chrono::steady_clock::now() - start;
        std::cout << "Matched " << result.pairs.size() << " cost " << result.cost << '\n';
        for (auto [u, j] : result.pairs) std::cout << u << ' ' << j << '\n';
        std::cout << "Solver_us " << std::chrono::duration<double,std::micro>(elapsed).count() << '\n';
        return 0;
    }
    if (mode == "--matching") {
        int left, right, count;
        if (!(std::cin >> left >> right >> count) || count < 0) throw std::invalid_argument("Expected L R M");
        BipartiteGraph graph(left, right);
        for (int i = 0; i < count; ++i) {
            int u, v;
            if (!(std::cin >> u >> v)) throw std::invalid_argument("Expected an allowed pair");
            graph.addPair(u, v);
        }
        auto matching = graph.hopcroftKarp();
        std::cout << "Matched " << matching.size() << "\n";
        for (auto [u, v] : matching) std::cout << u << ' ' << v << '\n';
        return 0;
    }

    GraphData graph{};
    int count;
    if (!(std::cin >> graph.numVertices >> count) || graph.numVertices < 2 || count < 0)
        throw std::invalid_argument("Expected vertex count >= 2 and edge count >= 0");
    if (mode != "--global-min-cut" && !(std::cin >> graph.source >> graph.sink))
        throw std::invalid_argument("Expected source and sink");
    for (int i = 0; i < count; ++i) {
        int u, v, capacity;
        if (!(std::cin >> u >> v >> capacity)) throw std::invalid_argument("Expected an edge");
        graph.edges.emplace_back(u, v, capacity);
    }
    if (mode == "--min-cut" || mode == "--global-min-cut") {
        const auto cut = mode == "--min-cut" ? minimumSTCut(graph) : globalMinimumCut(graph.numVertices, graph.edges);
        std::cout << "Cut capacity " << cut.capacity << '\n';
        for (bool first : {true, false}) {
            std::cout << (first ? "Side A:" : "Side B:");
            for (int u = 0; u < graph.numVertices; ++u) if (cut.side[u] == first) std::cout << ' ' << u;
            std::cout << '\n';
        }
        std::cout << "Crossing edges (id u v weight):\n";
        for (auto id : cut.crossing) {
            auto [u, v, weight] = graph.edges[id];
            std::cout << id << ' ' << u << ' ' << v << ' ' << weight << '\n';
        }
        return 0;
    }
    if (mode == "--parallel") {
        ParallelPushRelabel solver(graph.numVertices, threads);
        for (auto [u, v, capacity] : graph.edges) solver.addEdge(u, v, capacity);
        int value = solver.computeMaxFlow(graph.source, graph.sink);
        solver.verifyMaxFlow(graph.source, graph.sink, value);
        std::cout << "Flow " << value << ", rounds " << solver.stats.rounds
                  << ", peak active " << solver.stats.peakActive << '\n';
        return 0;
    }
    IncrementalDinic solver(graph);
    std::cout << "Initial flow " << solver.maxFlow() << '\n';
    while (std::cin >> std::ws && !std::cin.eof()) {
        IncrementalDinic::Strategy strategy;
        if (mode == "--batch-updates") {
            int size;
            if (!(std::cin >> size) || size < 0) throw std::invalid_argument("Expected batch size");
            std::vector<IncrementalDinic::Change> changes;
            for (int i = 0; i < size; ++i) {
                int id, capacity;
                if (!(std::cin >> id >> capacity)) throw std::invalid_argument("Expected ID and capacity");
                changes.emplace_back(id, capacity);
            }
            strategy = solver.setCapacities(changes);
        } else {
            int id, delta;
            if (!(std::cin >> id >> delta)) throw std::invalid_argument("Expected ID and signed change");
            strategy = solver.changeCapacity(id, delta);
        }
        const char* names[] = {"cut unchanged", "searched", "repaired", "rebuilt"};
        std::cout << "Flow " << solver.maxFlow() << " (" << names[static_cast<int>(strategy)] << ")\n";
    }
    solver.verify();
    std::cout << "Source side of minimum cut:";
    for (int u = 0; u < graph.numVertices; ++u) {
        if (solver.minCutSourceSide()[u]) std::cout << ' ' << u;
    }
    std::cout << '\n';
    return 0;
}

int main(int argc, char* argv[]) {
    std::cout << "╔═══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║           MAXIMUM FLOW ALGORITHMS IMPLEMENTATION              ║\n";
    std::cout << "╚═══════════════════════════════════════════════════════════════╝\n\n";
    
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--updates" || mode == "--matching" || mode == "--batch-updates" ||
        mode == "--assign-cost" || mode == "--parallel" || mode == "--min-cut" || mode == "--global-min-cut") {
        try {
            if (argc != (mode == "--parallel" ? 3 : 2)) throw std::invalid_argument("Unexpected arguments");
            int threads = 1;
            if (mode == "--parallel") {
                std::size_t parsed;
                threads = std::stoi(argv[2], &parsed);
                if (parsed != std::string(argv[2]).size() || threads < 1) throw std::invalid_argument("Invalid thread count");
            }
            return runApplication(mode, threads);
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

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
