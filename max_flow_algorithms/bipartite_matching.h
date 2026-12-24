#pragma once

#include "dinic.h"

namespace max_flow {

using Matching = std::vector<std::pair<int, int>>;

// Left and right vertices have independent, zero-based indices.
class BipartiteGraph {
public:
    BipartiteGraph(int left, int right) : rightCount(right) {
        if (left < 0 || right < 0 || 2LL + left + right > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Invalid partition sizes");
        }
        neighbors.resize(left);
    }

    void addPair(int left, int right) {
        if (right < 0 || right >= rightCount) throw std::out_of_range("Unknown right vertex");
        neighbors.at(left).push_back(right);
    }

    Matching hopcroftKarp() const {
        int leftCount = neighbors.size();
        // The extra left-side index represents an unmatched endpoint.
        const int nil = leftCount;
        const int infinity = std::numeric_limits<int>::max();
        std::vector<int> mateLeft(leftCount, -1), mateRight(rightCount, nil);
        std::vector<int> distance(leftCount + 1);
        for (;;) {
            std::fill(distance.begin(), distance.end(), infinity);
            std::queue<int> queue;
            for (int u = 0; u < leftCount; ++u) {
                if (mateLeft[u] < 0) {
                    queue.push(u);
                    distance[u] = 0;
                }
            }
            while (!queue.empty()) {
                int u = queue.front();
                queue.pop();
                if (distance[u] >= distance[nil]) continue;
                for (int v : neighbors[u]) {
                    int next = mateRight[v];
                    if (distance[next] == infinity) {
                        distance[next] = distance[u] + 1;
                        if (next != nil) queue.push(next);
                    }
                }
            }
            if (distance[nil] == infinity) break;
            auto augmentPath = [&](auto& visit, int u) -> bool {
                if (u == nil) return true;
                for (int v : neighbors[u]) {
                    int next = mateRight[v];
                    if (distance[next] == distance[u] + 1 && visit(visit, next)) {
                        mateLeft[u] = v;
                        mateRight[v] = u;
                        return true;
                    }
                }
                distance[u] = infinity;
                return false;
            };
            for (int u = 0; u < leftCount; ++u) {
                if (mateLeft[u] < 0) augmentPath(augmentPath, u);
            }
        }
        Matching pairs;
        for (int u = 0; u < leftCount; ++u) {
            if (mateLeft[u] >= 0) pairs.emplace_back(u, mateLeft[u]);
        }
        return pairs;
    }

    Matching viaDinic() const {
        int leftCount = neighbors.size();
        int source = leftCount + rightCount, sink = source + 1;
        Dinic network(sink + 1);
        for (int u = 0; u < leftCount; ++u) {
            network.addEdge(source, u, 1);
            for (int v : neighbors[u]) network.addEdge(u, leftCount + v, 1);
        }
        for (int v = 0; v < rightCount; ++v) network.addEdge(leftCount + v, sink, 1);
        network.computeMaxFlow(source, sink);
        Matching pairs;
        for (int u = 0; u < leftCount; ++u) {
            for (const auto& edge : network.residualEdgesFrom(u)) {
                if (edge.flow == 1) {
                    pairs.emplace_back(u, edge.to - leftCount);
                    break;
                }
            }
        }
        return pairs;
    }

private:
    int rightCount;
    std::vector<std::vector<int>> neighbors;
};

} // namespace max_flow
