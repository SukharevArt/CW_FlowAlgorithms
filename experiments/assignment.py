"""Compare the C++ assignment solver with NetworkX max-flow/min-cost."""
import csv
import random
import subprocess
import sys
import networkx as nx


def compare(binary, workers, jobs, quota, density, seed):
    rng = random.Random(seed)
    quotas = [quota] * workers
    offers = {(u, j): rng.randrange(-10, 51)
              for u in range(workers) for j in range(jobs) if rng.randrange(100) < density}
    network = nx.DiGraph()
    for u in range(workers):
        network.add_edge("s", u, capacity=quota, weight=0)
    for j in range(jobs):
        network.add_edge(workers + j, "t", capacity=1, weight=0)
    for (u, j), price in offers.items():
        network.add_edge(u, workers + j, capacity=1, weight=price)
    flow = nx.max_flow_min_cost(network, "s", "t")
    expected = sum(flow["s"].values()), nx.cost_of_flow(network, flow)
    lines = [f"{workers} {jobs} {len(offers)}", " ".join(map(str, quotas))]
    lines.extend(f"{u} {j} {price}" for (u, j), price in offers.items())
    output = subprocess.run([binary, "--assign-cost"], input="\n".join(lines), text=True,
                            capture_output=True, check=True).stdout.splitlines()
    start = next(i for i, line in enumerate(output) if line.startswith("Matched "))
    _, count, _, cost = output[start].split()
    count, cost = int(count), int(cost)
    pairs = [tuple(map(int, row.split())) for row in output[start + 1:start + 1 + count]]
    assert (count, cost) == expected
    assert len({j for _, j in pairs}) == count
    assert all(sum(a == u for a, _ in pairs) <= quotas[u] for u in range(workers))
    assert sum(offers[pair] for pair in pairs) == cost
    return workers, jobs, quota, density, seed, len(offers), count, cost, float(output[-1].split()[1])


if __name__ == "__main__":
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow("workers jobs quota density_pct seed offers matched cost solver_us".split())
    for workers in (8, 24):
        for quota in (1, 2):
            for density in (10, 50):
                for seed in range(1, 16):
                    writer.writerow(compare(sys.argv[1], workers, 24, quota, density, seed))
