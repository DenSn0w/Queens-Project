"""Validate the default 200 runs and produce reproducible summaries and plots.
Run from project root: python scripts/analyze_experiments.py experiments
Requires matplotlib only for plots (the solver and tests are pure C11).
"""
import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else "experiments")
with (root / "results.csv").open(newline="") as handle:
    runs = list(csv.DictReader(handle))
with (root / "results.progress.csv").open(newline="") as handle:
    logs = list(csv.DictReader(handle))
sizes = (4, 8, 16, 32)
config_ids = (1, 2, 3, 4, 0)
labels = {1: "A", 2: "B", 3: "C", 4: "D", 0: "Random"}
expected = {4: 10000, 8: 20000, 16: 50000, 32: 100000}
groups = defaultdict(list)
progress = defaultdict(list)
for row in logs:
    key = tuple(int(row[k]) for k in ("configuration_id", "board_size", "repetition", "seed"))
    progress[key].append(row)
keys = set()
for row in runs:
    n, cid, rep, seed = (int(row[k]) for k in ("board_size", "configuration_id", "repetition", "seed"))
    key = (cid, n, rep, seed)
    assert key not in keys and n in sizes and cid in config_ids and 1 <= rep <= 10
    keys.add(key)
    genes = [int(x) for x in row["best_chromosome"].split()]
    assert sorted(genes) == list(range(n))
    conflicts = sum(abs(genes[i]-genes[j]) == j-i for i in range(n) for j in range(i+1, n))
    assert conflicts == int(row["best_conflicts"])
    success = int(row["solution_found"])
    assert success == int(conflicts == 0)
    evaluations = int(row["evaluations"])
    assert 1 <= evaluations <= int(row["max_evaluations"]) == expected[n]
    assert float(row["elapsed_seconds"]) >= 0
    assert int(row["termination_reason"]) == (1 if success else 4)
    if not success:
        assert evaluations == expected[n]
    if cid:
        assert progress[key]
        history = progress[key]
        assert len(history) == int(row["generations_completed"]) + 1
        assert int(history[-1]["cumulative_evaluations"]) == evaluations
        assert int(history[-1]["best_conflicts"]) == conflicts
        for i, item in enumerate(history):
            assert int(item["generation"]) == i
            assert int(item["best_conflicts"]) <= float(item["avg_conflicts"]) + 1e-6
            assert float(item["avg_conflicts"]) <= int(item["worst_conflicts"]) + 1e-6
            if i:
                assert int(item["cumulative_evaluations"]) > int(history[i-1]["cumulative_evaluations"])
                assert int(item["best_conflicts"]) <= int(history[i-1]["best_conflicts"])
    else:
        assert key not in progress
    groups[n, cid].append(row)
assert len(runs) == 200 and len(keys) == 200 and len(progress) == 160
for n in sizes:
    seeds = [{(row["repetition"], row["seed"]) for row in groups[n, cid]} for cid in config_ids]
    assert all(s == seeds[0] for s in seeds) and len(seeds[0]) == 10
    for cid in config_ids:
        assert len(groups[n, cid]) == 10

def mean(values):
    return statistics.mean(values) if values else None

def sd(values):
    return statistics.stdev(values) if len(values) > 1 else None

stats = []
for n in sizes:
    for cid in config_ids:
        rows = groups[n, cid]
        success = [int(r["evaluations"]) for r in rows if r["solution_found"] == "1"]
        failure = [int(r["best_conflicts"]) for r in rows if r["solution_found"] == "0"]
        times = [float(r["elapsed_seconds"]) for r in rows]
        stats.append(dict(board_size=n, configuration=labels[cid], runs=len(rows),
                          successes=len(success), success_rate_pct=100*len(success)/len(rows),
                          mean_evaluations_success=mean(success), sd_evaluations_success=sd(success),
                          mean_elapsed_seconds=mean(times), sd_elapsed_seconds=sd(times),
                          mean_best_conflicts_failure=mean(failure), sd_best_conflicts_failure=sd(failure)))
with (root / "summary.csv").open("w", newline="") as handle:
    writer = csv.DictWriter(handle, fieldnames=stats[0].keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(stats)

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

colors = ["#245788", "#db7b31", "#319477", "#865cb0", "#737b86"]
plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False})
fig, ax = plt.subplots(figsize=(9, 4.8), layout="constrained")
width = 0.15
for i, cid in enumerate(config_ids):
    vals = [next(s["success_rate_pct"] for s in stats if s["board_size"] == n and s["configuration"] == labels[cid]) for n in sizes]
    ax.bar([j + (i-2)*width for j in range(4)], vals, width, color=colors[i], label=labels[cid])
ax.set(xticks=range(4), xticklabels=sizes, xlabel="Board size N", ylabel="Success rate (%)", ylim=(0, 105), title="Success rates across 10 runs per method")
ax.legend(ncol=5, loc="upper center", bbox_to_anchor=(0.5, -0.13))
ax.grid(axis="y", alpha=0.2)
fig.savefig(root / "success_rates.png", dpi=150)
plt.close(fig)

fig, ax = plt.subplots(figsize=(9, 4.8), layout="constrained")
for i, cid in enumerate(config_ids):
    ys = [next(s["mean_evaluations_success"] for s in stats if s["board_size"] == n and s["configuration"] == labels[cid]) for n in sizes]
    ax.plot(sizes, [float("nan") if y is None else y for y in ys], marker="o", color=colors[i], label=labels[cid])
ax.set(xscale="log", yscale="log", xticks=sizes, xlabel="Board size N", ylabel="Mean fitness evaluations (successful runs only)", title="Search effort among successful runs")
ax.set_xticklabels(sizes)
ax.legend()
ax.grid(alpha=0.2)
fig.savefig(root / "successful_effort.png", dpi=150)
plt.close(fig)

# Individual convergence paths: no imputation for terminated runs.
fig, axes = plt.subplots(2, 2, figsize=(10, 7), sharey=False, layout="constrained")
for ax, n in zip(axes.flat, sizes):
    for i, cid in enumerate(config_ids[:4]):
        for j, row in enumerate(groups[n, cid]):
            key = (cid, n, int(row["repetition"]), int(row["seed"]))
            h = progress[key]
            ax.plot([int(x["cumulative_evaluations"]) for x in h],
                    [int(x["best_conflicts"]) for x in h], color=colors[i],
                    alpha=0.40, linewidth=0.9, label=labels[cid] if j == 0 else None,
                    marker="." if len(h) == 1 else None)
    ax.set(xlabel="Fitness evaluations", ylabel="Best conflicts", title=f"N = {n}")
    ax.grid(alpha=0.2)
    ax.legend(fontsize=8)
fig.suptitle("Measured GA convergence trajectories (each line is one run)")
fig.savefig(root / "convergence.png", dpi=150)
plt.close(fig)
print(f"Verified {len(runs)} run records, {len(logs)} progress records, paired seeds and all chromosomes.")
