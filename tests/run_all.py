"""Build and run the frozen correctness corpus and the existing C++ regression suites."""
import argparse
import collections
import csv
import gzip
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "tests/corpus/cases.jsonl.gz"
INT_MAX = 2**31 - 1
STATIC = {"ford-fulkerson", "edmonds-karp", "dinic", "capacity-scaling", "fifo-fixed",
          "fifo", "fifo+gap", "initial-global", "initial-global+gap", "periodic-global",
          "periodic-global+gap"} | {f"sync-{t}" for t in (1, 2, 4, 8, 12)}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def execute(cmd, data="", timeout=90):
    run = subprocess.run(cmd, input=data, text=True, capture_output=True, timeout=timeout)
    if run.returncode:
        raise RuntimeError(f"{Path(cmd[0]).name} exit {run.returncode}: {run.stderr[-1500:]}")
    return run.stdout.splitlines()


def records(lines):
    return "".join(" ".join(map(str, row)) + "\n" for row in lines)


def network(c):
    return records([(c["n"], len(c["edges"]), c["source"], c["sink"]), *c["edges"]])


def input_text(c):
    if c["kind"] == "flow":
        return network(c)
    if c["kind"] == "updates":
        return network(c) + "".join(records([(len(batch),), *batch]) for batch in c["batches"])
    if c["kind"] == "matching":
        return records([(c["left"], c["right"], len(c["pairs"])), *c["pairs"]])
    return records([(len(c["quotas"]), c["right"], len(c["offers"])), c["quotas"], *c["offers"]])


def dimensions(c):
    if c["kind"] in ("flow", "updates"):
        return c["n"], len(c["edges"])
    if c["kind"] == "matching":
        return c["left"] + c["right"], len(c["pairs"])
    return len(c["quotas"]) + c["right"], len(c["offers"])


def check_pairs(lines, c, quotas, costs=None):
    rows = iter(lines)
    header = next(row for row in rows if row.startswith("Matched ")).split()
    count = int(header[1])
    require(count == c["value"], f"expected {c['value']} matches, got {count}")
    pairs = [tuple(map(int, next(rows).split())) for _ in range(count)]
    allowed = costs if costs is not None else set(map(tuple, c["pairs"]))
    require(all(p in allowed for p in pairs), "assignment outside the allowed pairs")
    require(len({v for _, v in pairs}) == count, "job assigned twice")
    used = collections.Counter(u for u, _ in pairs)
    require(all(q <= quotas[u] for u, q in used.items()), "worker quota exceeded")
    if costs is not None:
        actual = sum(costs[p] for p in pairs)
        require(int(header[3]) == actual == c["cost"], f"expected cost {c['cost']}, got {actual}")


def check_case(c, matrix, cli):
    if c["kind"] == "flow":
        lines = execute([matrix], network(c))
        rows = [line.split("\t") for line in lines]
        require(len(rows) == len(STATIC) and {r[0] for r in rows} == STATIC, "incomplete solver matrix")
        expected = "overflow" if c["value"] > INT_MAX else str(c["value"])
        for solver, value, micros in rows:
            require(value == expected, f"{solver}: expected {expected}, got {value}")
        return [(name, value, micros) for name, value, micros in rows]

    if c["kind"] == "updates":
        output = execute([cli, "--batch-updates"], input_text(c))
        values = [int(row.split()[1]) for row in output if row.startswith("Flow ")]
        require(f"Initial flow {c['value']}" in output and values == c["values"],
                f"expected sequence {c['values']}, got {values}")
        if "strategies" in c:
            strategies = [row.split("(", 1)[1].rstrip(")") for row in output if row.startswith("Flow ")]
            require(strategies == c["strategies"], f"expected {c['strategies']}, got {strategies}")
        side = set(map(int, next(row for row in output if row.startswith("Source side")).split(":")[1].split()))
        final = [edge.copy() for edge in c["edges"]]
        for batch in c["batches"]:
            for index, value in batch:
                final[index][2] = value
        cap = sum(cap for u, v, cap in final if u in side and v not in side)
        require(c["source"] in side and c["sink"] not in side and cap == values[-1], "invalid reported cut")
        # Replay the absolute writes as individual signed deltas. Only batch boundaries
        # are common to the two streams, including no-op and repeated-ID batches.
        capacities = [cap for u, v, cap in c["edges"]]
        deltas, boundaries = [], []
        for batch in c["batches"]:
            for index, value in batch:
                deltas.append((index, value - capacities[index]))
                capacities[index] = value
            boundaries.append(len(deltas))
        single = execute([cli, "--updates"], network(c) + records(deltas))
        path = [c["value"]] + [int(row.split()[1]) for row in single if row.startswith("Flow ")]
        require(len(path) == len(deltas)+1 and [path[i] for i in boundaries] == values,
                "signed increments and decrements disagree at batch boundaries")
        return [(name, values[-1], "") for name in ("dinic-batch-updates", "dinic-signed-updates")]

    if c["kind"] == "matching":
        data = input_text(c)
        for command in ([cli, "--matching"], [matrix, "matching"]):
            check_pairs(execute(command, data), c, [1]*c["left"])
        return [(name, c["value"], "") for name in ("hopcroft-karp", "dinic-matching")]

    require(c["kind"] == "assignment", "unknown problem")
    data = input_text(c)
    costs = {}
    for u, v, price in c["offers"]:
        costs[u, v] = min(price, costs.get((u, v), price))
    check_pairs(execute([cli, "--assign-cost"], data), c, c["quotas"], costs)
    return [("min-cost-assignment", f"{c['value']}@{c['cost']}", "")]


def validate_historical(path):
    names = {"Ford-Fulkerson", "Edmonds-Karp", "Dinic", "Push-Relabel", "Push-Relabel (Fixed)", "Capacity Scaling"}
    with path.open() as file:
        rows = list(csv.DictReader(file))
    groups = collections.defaultdict(list)
    for row in rows:
        key = (row["TestType"], int(row["NumVertices"]), int(row["TestNum"]))
        groups[key].append(row)
    sizes = {10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000}
    expected = {(family, n, seed) for family in ("Sparse", "RandomPlacement", "SmallCapacity")
                for n in (sizes | {50000} if family == "Sparse" else sizes) for seed in range(1, 16)}
    require(groups.keys() == expected, "incomplete historical case set")
    for key, group in groups.items():
        require(len(group) == 6 and {r["AlgorithmName"] for r in group} == names, f"missing solver: {key}")
        require(all(r["Success"] == "true" for r in group), f"failed certificate: {key}")
        require(len({(r["NumEdges"], r["MaxFlow"]) for r in group}) == 1, f"disagreement: {key}")
    print(f"Historical series: {len(groups)} graphs, {len(rows)} certified answers", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical-csv", type=Path, help="also rerun the 465 historical graphs and save verified results")
    parser.add_argument("--list", action="store_true", help="print a CSV catalogue without compiling")
    parser.add_argument("--family", help="select one graph family")
    parser.add_argument("--format", choices=("json", "stdin", "dimacs"), default="json", help="export format")
    parser.add_argument("--case", help="run one exact case ID")
    parser.add_argument("--export", type=Path, help="write one case to a file")
    parser.add_argument("--report", type=Path, help="write per-case checks to CSV")
    args = parser.parse_args()
    if args.historical_csv and args.historical_csv.resolve() == ROOT / "comprehensive_test_results_extended.csv":
        parser.error("choose a new path for the historical rerun to preserve the original measurements")
    with gzip.open(ARCHIVE, "rt") as file:
        corpus = [json.loads(row) for row in file]
    require(len({c["id"] for c in corpus}) == len(corpus), "duplicate case ID")
    cases = [c for c in corpus if (args.case is None or c["id"] == args.case)
             and (args.family is None or c["family"] == args.family)]
    if not cases or (args.export and len(cases) != 1):
        parser.error("select an existing single --case for export or rerun")
    if args.list:
        writer = csv.writer(sys.stdout, lineterminator="\n")
        writer.writerow(("case", "problem", "family", "seed", "vertices", "edges_or_offers", "initial_value", "cost"))
        for c in cases:
            writer.writerow((c["id"], c["kind"], c["family"], c["seed"], *dimensions(c), c["value"], c.get("cost")))
        return 0
    if args.export:
        c = cases[0]
        if args.format == "stdin":
            output = input_text(c)
        elif args.format == "dimacs":
            if c["kind"] != "flow":
                parser.error("DIMACS max format requires a static flow case")
            output = records([("p", "max", c["n"], len(c["edges"])), ("n", c["source"]+1, "s"),
                              ("n", c["sink"]+1, "t"), *(("a", u+1, v+1, cap) for u, v, cap in c["edges"])])
        else:
            output = json.dumps(c, indent=2) + "\n"
        args.export.write_text(output)
        return 0

    failed = []
    results = []
    with tempfile.TemporaryDirectory(prefix="flow-tests-") as build:
        def compile_cpp(source):
            path = Path(build) / Path(source).stem
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-pthread", "-O2",
                            str(ROOT / source), "-o", str(path)], check=True)
            return path
        matrix = compile_cpp("tests/corpus/solver_matrix.cpp")
        cli = compile_cpp("main.cpp")
        if not args.case and not args.family:
            for name in ("max_flow", "flow_applications", "research", "min_cuts"):
                print(*execute([compile_cpp(f"tests/{name}.cpp")]), sep="\n", flush=True)
            print(*execute([compile_cpp("tests/graph_formats.cpp"), build]), sep="\n", flush=True)
            edges = [(0, 1, 4), (1, 2, 5), (1, 3, 1)]
            for mode, header, capacity, crossing in [
                ("--min-cut", (4, 3, 0, 2), 4, "0 0 1 4"),
                ("--global-min-cut", (4, 3), 1, "2 1 3 1"),
            ]:
                rows = execute([cli, mode], records([header, *edges]))
                require(f"Cut capacity {capacity}" in rows and rows[-1] == crossing, f"invalid {mode} result")
                sides = [set(map(int, row.split(":")[1].split())) for row in rows if row.startswith("Side ")]
                require(len(sides) == 2 and sides[0].isdisjoint(sides[1]) and
                        sides[0] | sides[1] == set(range(4)), f"invalid {mode} partition")
            smoke = execute([cli, "--test", "--benchmark", "--large"])
            require(sum("✓ Success" in r for r in smoke) == 66 and not any("Failed" in r for r in smoke),
                    "a built-in CLI suite failed")
            for fmt in ("simple", "adjlist", "dimacs"):
                rows = execute([cli, "--load", Path(build) / f"roundtrip.{fmt}", "--format", fmt])
                successes = [r for r in rows if "✓ Success" in r]
                require(len(successes) == 6 and all(r[20:].split()[0] == "4" for r in successes),
                        f"load did not reproduce flow 4 for all six solvers in {fmt}")
        for c in cases:
            prefix = (c["id"], c["kind"], c["family"], c["seed"])
            try:
                for method, answer, micros in check_case(c, matrix, cli):
                    results.append((*prefix, method, answer, micros, "PASS"))
            except (ValueError, StopIteration, IndexError, RuntimeError, subprocess.TimeoutExpired) as exc:
                message = f"{c['id']}: {exc}"
                failed.append(message)
                print(message, file=sys.stderr, flush=True)
                results.append((*prefix, "", "", "", "FAIL: " + str(exc)))
        if args.historical_csv:
            history = compile_cpp("comprehensive_testing_extended.cpp")
            subprocess.run([history], cwd=build, stdout=subprocess.DEVNULL, check=True)
            generated = Path(build) / "comprehensive_test_results_extended.csv"
            validate_historical(generated)
            shutil.copyfile(generated, args.historical_csv)
    if args.report:
        with args.report.open("w", newline="") as file:
            csvout = csv.writer(file, lineterminator="\n")
            csvout.writerow(("case", "problem", "family", "seed", "method", "answer", "solve_us", "status"))
            csvout.writerows(results)
    print(f"{len(cases)} corpus cases, {len(failed)} failed; {sum(r[-1]=='PASS' for r in results)} solver/case checks passed")
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
