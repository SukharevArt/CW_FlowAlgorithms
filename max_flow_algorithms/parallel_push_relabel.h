#pragma once

#include "base.h"
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

namespace max_flow {

// Bulk-synchronous Push-Relabel. Each worker produces proposals for disjoint
// vertices from one immutable snapshot. The coordinator commits them in vertex order.
class ParallelPushRelabel : public MaxFlowAlgorithm {
    using Clock = std::chrono::steady_clock;
    using RangeJob = std::function<void(std::size_t, std::size_t)>;

    class Workers {
    public:
        explicit Workers(int count) : count(count), times(count) {
            try {
                for (int id = 1; id < count; ++id) threads.emplace_back([this, id] { loop(id); });
            } catch (...) {
                stop();
                throw;
            }
        }
        ~Workers() { stop(); }

        // Times exclude the serial commit. Each slot is written by only one worker.
        double run(std::size_t size, const RangeJob& job) {
            if (count == 1 || size == 1) {
                job(0, size);
                return 0;
            }
            auto start = Clock::now();
            {
                std::lock_guard<std::mutex> lock(mutex);
                task = &job;
                items = size;
                pending = count - 1;
                ++generation;
            }
            ready.notify_all();
            execute(0);
            std::unique_lock<std::mutex> lock(mutex);
            done.wait(lock, [&] { return pending == 0; });
            double duration = std::chrono::duration<double>(Clock::now() - start).count();
            return std::max(0.0, duration - *std::max_element(times.begin(), times.end()));
        }

    private:
        int count, pending = 0;
        std::size_t items = 0, generation = 0;
        bool stopping = false;
        const RangeJob* task = nullptr;
        std::vector<double> times;
        std::vector<std::thread> threads;
        std::mutex mutex;
        std::condition_variable ready, done;

        void execute(int id) {
            auto start = Clock::now();
            (*task)(items * id / count, items * (id + 1) / count);
            times[id] = std::chrono::duration<double>(Clock::now() - start).count();
        }
        void loop(int id) {
            std::size_t last = 0;
            for (;;) {
                std::unique_lock<std::mutex> lock(mutex);
                ready.wait(lock, [&] { return stopping || generation != last; });
                if (stopping) return;
                last = generation;
                lock.unlock();
                execute(id);
                lock.lock();
                if (--pending == 0) done.notify_one();
            }
        }
        void stop() {
            {
                std::lock_guard<std::mutex> lock(mutex);
                stopping = true;
            }
            ready.notify_all();
            for (auto& thread : threads) thread.join();
        }
    };

public:
    ParallelPushRelabel(int vertices, int threads) : MaxFlowAlgorithm(vertices), threadCount(threads) {
        if (threads < 1) throw std::invalid_argument("Expected positive thread count");
    }
    using MaxFlowAlgorithm::addEdge;
    struct Statistics {
        long long rounds = 0, activeTotal = 0, peakActive = 0;
        double dispatchSeconds = 0;
    };
    Statistics stats;

    int computeMaxFlow(int source, int sink) override {
        resetFlows(source, sink);
        stats = {};
        std::vector<long long> excess(numVertices, 0);
        std::vector<int> height(numVertices, numVertices + 1);
        for (auto& edge : graph[source]) {
            if (edge.to == source || !edge.capacity) continue;
            graph[edge.to][edge.rev].flow = -edge.capacity;
            edge.flow = edge.capacity;
            excess[edge.to] += edge.flow;
            excess[source] -= edge.flow;
        }
        height[source] = numVertices;
        height[sink] = 0;
        std::queue<int> queue;
        queue.push(sink);
        while (!queue.empty()) {
            int v = queue.front();
            queue.pop();
            for (const auto& edge : graph[v]) {
                const auto& back = graph[edge.to][edge.rev];
                if (height[edge.to] == numVertices + 1 && back.flow < back.capacity) {
                    height[edge.to] = height[v] + 1;
                    queue.push(edge.to);
                }
            }
        }

        struct Plan {
            std::vector<std::pair<int, int>> pushes;
            int newHeight = 0;
            long long startingExcess = 0;
        };
        std::vector<Plan> plans(numVertices);
        for (int u = 0; u < numVertices; ++u) plans[u].pushes.reserve(graph[u].size());
        std::vector<int> active;
        Workers workers(std::min(threadCount, numVertices));
        for (;;) {
            active.clear();
            for (int u = 0; u < numVertices; ++u) {
                if (u != source && u != sink && excess[u] > 0) active.push_back(u);
            }
            if (active.empty()) break;
            ++stats.rounds;
            stats.activeTotal += active.size();
            stats.peakActive = std::max<long long>(stats.peakActive, active.size());
            stats.dispatchSeconds += workers.run(active.size(), [&](std::size_t begin, std::size_t end) {
                for (auto pos = begin; pos < end; ++pos) {
                    int u = active[pos];
                    Plan& plan = plans[u];
                    plan.pushes.clear();
                    long long remaining = plan.startingExcess = excess[u];
                    int lowest = std::numeric_limits<int>::max();
                    for (int i = 0; i < static_cast<int>(graph[u].size()) && remaining; ++i) {
                        const auto& edge = graph[u][i];
                        if (edge.to == u || edge.flow == edge.capacity) continue;
                        lowest = std::min(lowest, height[edge.to]);
                        if (height[u] != height[edge.to] + 1) continue;
                        int amount = std::min<long long>(remaining, edge.capacity - edge.flow);
                        plan.pushes.emplace_back(i, amount);
                        remaining -= amount;
                    }
                    if (plan.pushes.empty()) plan.newHeight = lowest + 1;
                }
            });
            for (int u : active) {
                for (auto [i, amount] : plans[u].pushes) {
                    auto& edge = graph[u][i];
                    edge.flow += amount;
                    graph[edge.to][edge.rev].flow -= amount;
                    excess[u] -= amount;
                    excess[edge.to] += amount;
                }
            }
            // An incoming push may have opened a new residual arc since planning.
            for (int u : active) {
                if (plans[u].pushes.empty() && excess[u] == plans[u].startingExcess) {
                    height[u] = plans[u].newHeight;
                }
            }
        }
        return checkedFlowValue(excess[sink]);
    }

    int getFlow(int from, int to) const override {
        for (const auto& edge : graph.at(from)) if (edge.to == to) return edge.flow;
        return 0;
    }
    std::string getName() const override { return "Synchronous Push-Relabel"; }
    bool isParallelizable() const override { return true; }
    std::string getParallelizationInfo() const override { return "CPU workers plan pushes concurrently."; }

private:
    int threadCount;
};

} // namespace max_flow
