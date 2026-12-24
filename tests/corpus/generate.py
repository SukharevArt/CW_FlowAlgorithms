"""Rebuild the frozen inputs and answers with NetworkX 3.2.1 (only needed to regenerate)."""
import argparse
import gzip
import json
import random
from pathlib import Path

import networkx as nx

LIMIT = 2**31 - 1
HERE = Path(__file__).resolve().parent


def flow_value(n, edges, source, sink):
    graph = nx.DiGraph()
    graph.add_nodes_from(range(n))
    for u, v, capacity in edges:
        if u != v:
            old = graph.get_edge_data(u, v, {}).get("capacity", 0)
            graph.add_edge(u, v, capacity=old + capacity)
    return nx.maximum_flow_value(graph, source, sink, flow_func=nx.algorithms.flow.preflow_push)


def flow_case(name, family, n, edges, seed=None, source=0, sink=None, known=None):
    if sink is None:
        sink = n - 1
    edges = list(edges)
    value = flow_value(n, edges, source, sink)
    if known is not None and value != known:
        raise ValueError(f"{name}: analytical answer {known}, NetworkX {value}")
    return dict(id=name, kind="flow", family=family, seed=seed, n=n, source=source,
                sink=sink, edges=edges, value=value)


def flow_cases():
    # Short, hand-checkable examples are also useful as teaching fixtures.
    yield flow_case("no-arcs", "empty", 2, [], known=0)
    yield flow_case("zero-cut", "zero-capacity", 4, [(0, 1, 5), (1, 2, 0), (2, 3, 5)], known=0)
    yield flow_case("partial-push", "regression", 4,
                    [(0, 1, 5), (0, 2, 1), (1, 2, 5), (1, 3, 1), (2, 3, 6)], known=6)
    yield flow_case("cancel-first-path", "residual-backtracking", 6,
                    [(0, 1, 1), (0, 2, 1), (1, 3, 1), (1, 4, 1), (2, 3, 1),
                     (3, 5, 1), (4, 5, 1)], known=2)
    yield flow_case("named-terminals", "multigraph", 5,
                    [(3, 3, 10), (3, 1, 2), (3, 1, 3), (1, 3, 9), (1, 2, 4),
                     (2, 1, 7), (3, 2, 1), (2, 2, 8)], source=3, sink=2, known=5)
    for name, edges, value in [
        ("int-boundary", [(0, 1, LIMIT)], LIMIT),
        ("wide-total", [(0, 1, LIMIT), (0, 1, LIMIT)], 2 * LIMIT),
    ]:
        yield flow_case(name, "integer-range", 2, edges, known=value)
    for n in (16, 256, 4096):
        yield flow_case(f"chain-{n}", "chain", n, [(u, u + 1, 7) for u in range(n-1)], known=7)

    for seed in (17, 43, 101):
        for size in (8, 24, 72):
            rng = random.Random(seed * 1000 + size)
            cap = lambda: rng.randint(1, 100)
            def case(family, vertices, arcs, known=None):
                return flow_case(f"{family}-{size}-{seed}", family, vertices, arcs, seed, known=known)

            block = [(a, b, cap()) for a in range(size) for b in range(size)
                     if a != b and (a < size//2) == (b < size//2) and rng.random() < 0.35]
            yield case("disconnected", size, block, 0)
            bridge = (size//2-1, size//2, 3)
            yield case("barbell", size, block + [(0, bridge[0], 10), bridge, (bridge[1], size-1, 10)], 3)
            yield case("parallel-paths", size+2,
                       [(u, v, 3) for j in range(1, size+1) for u, v in [(0, j), (j, size+1)]], 3*size)
            yield case("random-sparse", size, [(u, u+1, cap()) for u in range(size-1)] +
                       [(rng.randrange(size), rng.randrange(size), cap()) for _ in range(2*size)])
            yield case("random-dense", size, [(u, v, cap()) for u in range(size) for v in range(size)
                                              if u != v and rng.random() < 0.55])
            # Unit capacity, complete forward layers with multiple competing s-t paths.
            width = size // 4
            sink = width*4+1
            layers = [[0]] + [list(range(1+i*width, 1+(i+1)*width)) for i in range(4)] + [[sink]]
            yield case("layered-unit", sink+1, [(u, v, 1) for a, b in zip(layers, layers[1:])
                                                for u in a for v in b], width)
            side = {8: 3, 24: 7, 72: 18}[size]
            grid = [(u, u+d, cap()) for u in range(side*side)
                    for d in ([1] if u%side+1 < side else []) + ([side] if u//side+1 < side else [])]
            yield case("grid", side*side, grid)
            # Pairs of opposite arcs, parallel copies, zero and widely separated capacities.
            choices = (0, 1, 7, 64, 4096, 65536)
            arcs = []
            for u in range(size-1):
                arcs.extend([(u, u+1, rng.choice(choices)), (u, u+1, 1), (u+1, u, cap())])
            yield case("mixed-capacities", size, arcs)
            # Rooted tree, random acyclic shortcuts and bidirectional local connections.
            tree = [(rng.randrange(v), v, cap()) for v in range(1, size)]
            yield case("tree", size, tree)
            shortcuts = [(u, v, cap()) for u in range(size) for v in range(u+2, size)
                         if rng.random() < 3/size]
            yield case("dag", size, tree + shortcuts)
            points = [(rng.randrange(1000), rng.randrange(1000)) for _ in range(size)]
            roads = set()
            for u, (x, y) in enumerate(points):
                nearby = sorted(((x-a)**2 + (y-b)**2, v) for v, (a, b) in enumerate(points) if u != v)
                for _, v in nearby[:3]:
                    roads.add((min(u, v), max(u, v)))
            links = []
            for u, v in sorted(roads):
                capacity = cap()
                links.extend([(u, v, capacity), (v, u, capacity)])
            yield case("geometric-local", size, links)
    # Empirical topology bundled with NetworkX. Replace each undirected tie by two arcs.
    karate = nx.karate_club_graph()
    ties = [(u, v, weight) for a, b, weight in karate.edges(data="weight")
            for u, v in ((a, b), (b, a))]
    for source, sink in ((0, 33), (1, 32), (3, 19)):
        yield flow_case(f"karate-{source}-{sink}", "karate-club", len(karate), ties, source=source, sink=sink)
    # Large lateral layer and broad/narrow cut independent of the random generators.
    width = 128
    arcs = [(0, j, 4) for j in range(1, width+1)]
    arcs += [(j, width+k+1, 1) for j in range(1, width+1) for k in range(width)]
    arcs += [(width+j, 2*width+1, 4) for j in range(1, width+1)]
    yield flow_case("wide-dense-layer", "wide-layer", 2*width+2, arcs, known=4*width)


def update_case(base, batches):
    edges = [list(edge) for edge in base["edges"]]
    values = []
    for batch in batches:
        for index, capacity in batch:
            edges[index][2] = capacity
        values.append(flow_value(base["n"], edges, base["source"], base["sink"]))
    return dict(base, kind="updates", id="updates-" + base["id"], batches=batches, values=values)


def application_cases(flows):
    for base in flows:
        # Cover every topology, including empty input and values outside the old int API.
        if base["seed"] not in (None, 17) or base["n"] > 1000:
            continue
        rng = random.Random(base["n"] + len(base["edges"]))
        m = len(base["edges"])
        batches = [[]]
        if m:
            batches += [[(0, 0)], [(0, base["edges"][0][2])], [(m-1, 0), (m-1, 1)]]
            batches += [[(rng.randrange(m), rng.randrange(50)) for _ in range(k)] for k in (1, 4, 12, 4)]
        yield update_case(base, batches)

    repair = flow_case("reroute", "forced-repair", 4,
                       [(0, 1, 2), (1, 3, 2), (1, 2, 2), (2, 3, 2)], known=2)
    rerouted = update_case(repair, [[(1, 0)], [(0, 1)], [(0, 4)], [(1, 2)], []])
    rerouted["strategies"] = ["repaired", "rebuilt", "searched", "searched", "cut unchanged"]
    yield rerouted
    yield dict(id="assignment-wide-cost", kind="assignment", family="integer-range", seed=None,
               quotas=[3], right=3, offers=[(0, j, LIMIT) for j in range(3)], value=3, cost=3*LIMIT)
    yield dict(id="assignment-wide-negative", kind="assignment", family="integer-range", seed=None,
               quotas=[2], right=2, offers=[(0, j, -LIMIT-1) for j in range(2)], value=2, cost=2*(-LIMIT-1))

    for seed in (17, 43, 101):
        for family, left, right, density, quota in [
            ("empty-side", 0, 5, 0, 1), ("no-offers", 6, 9, 0, 1),
            ("balanced-sparse", 20, 20, .14, 1), ("balanced-dense", 50, 50, .72, 1),
            ("worker-shortage", 5, 30, .65, 2), ("job-shortage", 30, 5, .65, 2),
            ("ties", 12, 12, .5, 2), ("zero-quota", 8, 12, .5, 0),
            ("duplicate-offers", 12, 12, .25, 2), ("hall-deficit", 14, 14, .7, 1),
        ]:
            rng = random.Random(seed)
            offers = []
            for u in range(left):
                for v in range(right):
                    if family == "hall-deficit" and u < 9 and v >= 3:
                        continue
                    if rng.random() < density:
                        cost = 0 if family == "ties" else rng.randrange(-20, 51)
                        offers.append((u, v, cost))
                        if family == "duplicate-offers":
                            offers.append((u, v, cost-3))
            pairs = [(u, v) for u, v, _ in offers]
            graph = nx.Graph()
            graph.add_nodes_from(range(left+right))
            graph.add_edges_from((u, left+v) for u, v in pairs)
            match = nx.bipartite.hopcroft_karp_matching(graph, top_nodes=set(range(left)))
            yield dict(id=f"matching-{family}-{seed}", kind="matching", family=family,
                       seed=seed, left=left, right=right, pairs=pairs, value=len(match)//2)
            network = nx.DiGraph()
            network.add_nodes_from(["s", "t"])
            quotas = [quota] * left
            for u in range(left):
                network.add_edge("s", u, capacity=quotas[u], weight=0)
            for v in range(right):
                network.add_edge(left+v, "t", capacity=1, weight=0)
            for u, v, cost in offers:
                dest = left+v
                best = min(cost, network.get_edge_data(u, dest, {}).get("weight", cost))
                network.add_edge(u, dest, capacity=1, weight=best)
            flow = nx.max_flow_min_cost(network, "s", "t")
            yield dict(id=f"assignment-{family}-{seed}", kind="assignment", family=family,
                       seed=seed, quotas=quotas, right=right, offers=offers,
                       value=sum(flow["s"].values()), cost=nx.cost_of_flow(network, flow))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=HERE / "cases.jsonl.gz")
    args = parser.parse_args()
    flows = list(flow_cases())
    cases = flows + list(application_cases(flows))
    if len({c["id"] for c in cases}) != len(cases):
        raise ValueError("Duplicate case ID")
    # Keep header metadata fixed. Every JSON line is a complete reusable test instance.
    with args.output.open("wb") as file, gzip.GzipFile(filename="", fileobj=file, mode="wb", mtime=0) as out:
        for case in cases:
            out.write((json.dumps(case, separators=(",", ":"))+"\n").encode())
    print(f"{len(cases)} cases written to {args.output}")


if __name__ == "__main__":
    main()
