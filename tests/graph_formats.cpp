#include "../max_flow_algorithms/graph_io.h"
#include <iostream>

using namespace max_flow;

int main(int argc, char** argv) {
    if (argc != 2) throw std::invalid_argument("Expected temporary directory");
    using Edges = std::vector<std::tuple<int, int, int>>;
    Edges edges{{3,1,7}, {1,2,4}, {3,1,2}, {1,3,5}, {2,2,1}, {3,0,0}};
    auto expected = edges;
    std::sort(expected.begin(), expected.end());
    auto roundTrip = [&](const char* format, auto save, auto load) {
        std::string filename = std::string(argv[1]) + "/roundtrip." + format;
        if (!save(filename, 8, edges, 3, 2)) throw std::runtime_error("Write failed");
        // Output parameters may contain a previous graph's metadata.
        int vertices = 20, source = 19, sink = 0;
        Edges restored{{1, 0, 100}};
        if (!load(filename, vertices, restored, source, sink)) throw std::runtime_error("Read failed");
        std::sort(restored.begin(), restored.end());
        if (vertices != 8 || source != 3 || sink != 2 || restored != expected) {
            throw std::runtime_error(std::string("Round-trip mismatch: ") + format);
        }
    };
    roundTrip("simple", GraphIO::saveGraph, GraphIO::loadGraph);
    roundTrip("dimacs", GraphIO::saveDIMACS, GraphIO::loadDIMACS);
    roundTrip("adjlist", GraphIO::saveAdjacencyList, GraphIO::loadAdjacencyList);
    std::cout << "All three graph formats round-tripped\n";
}
