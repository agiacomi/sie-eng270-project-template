"""Result figures: comparison of vaccination strategies between cumulative and temporal networks.

Reads results/experiments.csv (produced by run_experiments.py) and saves in results/:
fig_strategies.png : final share of infected vs vaccinated fraction
                     (one column per network, one row per disease)
fig_difference.png : difference temporal - cumulative
fig_epidemics.png  : share of simulations where the epidemic starts (medium disease)
"""
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

INPUT = "results/experiments.csv"
COLORS = {"random": "tab:blue", "hubs": "tab:red",
          "acquaintances": "tab:green"}
NAMES = {"random": "Random", "hubs": "Hubs",
         "acquaintances": "Acquaintances"}
DISEASES = ["low", "medium", "high"]
NETWORKS = ["cumulative", "temporal"]

# Values of the column as a function of the fraction (with the point at 0)
def curve(data, disease, network, strategy, column):
    
    d = data[(data.disease == disease) & (data.network == network)]
    # The no-vaccine case is computed only once per disease and per network
    # (a single "none" row in experiments.csv). We add it at the beginning of
    # each curve, so that all strategies start from the same point at 0 %
    zero = d[d.strategy == "none"]
    d = d[d.strategy == strategy]
    d = pd.concat([zero, d]).sort_values("fraction")
    return d.fraction * 100, d[column]

# Standard error of the mean (in %) of the curve, in the same order as curve()
def curve_error(data, disease, network, strategy):
   
    # We go through curve() to get the errors sorted like the points
    # (increasing fraction, no-vaccine point first): the error bars
    # therefore fall on the right points.
    _, e = curve(data, disease, network, strategy, "share_error")
    return e * 100

def main():
    try:
        data = pd.read_csv(INPUT)
    except FileNotFoundError:
        sys.exit("Error: %s not found. Run run_experiments.py first"
                 % INPUT)

    # Figure "fig_strategies.png": final share of infected
    # Same scales on the 6 subplots (sharex, sharey): we can directly compare
    # diseases and networks.
    fig, axes = plt.subplots(3, 2, figsize=(9, 10), sharex=True, sharey=True)
    for i, disease in enumerate(DISEASES):
        for j, network in enumerate(NETWORKS):
            ax = axes[i][j]
            for strategy in COLORS:
                x, y = curve(data, disease, network, strategy,
                              "part_mean")
                ax.plot(x, y * 100, marker="o", ms=3, label=NAMES[strategy],
                        color=COLORS[strategy])
            ax.set_title("Disease %s - %s network" % (disease, network),
                         fontsize=10)
            ax.grid(alpha=0.3)
            if j == 0:
                ax.set_ylabel("Infected students (%)")
            if i == 2:
                ax.set_xlabel("Vaccinated students (%)")
    axes[0][0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_strategies.png", dpi=150)

    # Figure "fig_difference.png": difference temporal - cumulative
    # Hypothesis: the cumulative network overestimates transmission, because it ignores the order of contacts.
    # The figure shows the sign and size of the gap, with its 95% confidence interval
    fig, axes = plt.subplots(1, 3, figsize=(12, 4), sharey=True)
    for i, disease in enumerate(DISEASES):
        ax = axes[i]
        for strategy in COLORS:
            x, y_cum = curve(data, disease, "cumulative", strategy,
                              "part_mean")
            x, y_tem = curve(data, disease, "temporal", strategy,
                              "part_mean")
            # Error of the temporal - cumulative difference: square root of the sum of the squares of the two errors.
            # 95% interval: plus or minus 1.96 times this error (normal approximation, 1000 repetitions per point)
            # Standard statistique written with AI assistance
            e_cum = curve_error(data, disease, "cumulative", strategy)
            e_tem = curve_error(data, disease, "temporal", strategy)
            error = 1.96 * (e_cum.values ** 2 + e_tem.values ** 2) ** 0.5
            ax.errorbar(x, (y_tem.values - y_cum.values) * 100, yerr=error,
                        marker="o", ms=3, capsize=2, linewidth=1,
                        label=NAMES[strategy], color=COLORS[strategy])
        # Horizontal line at y = 0: above, the temporal network gives more infected than
        # the cumulative one, below, fewer. If the error bar of a point crosses this line,
        # the difference is not distinguishable from 0.    
        ax.axhline(0, color="black", lw=0.8)
        ax.set_title("Disease %s" % disease, fontsize=10)
        ax.set_xlabel("Vaccinated students (%)")
        ax.grid(alpha=0.3)
    axes[0].set_ylabel("Temporal - cumulative (percentage points)")
    axes[0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_difference.png", dpi=150)

    # Figure "fig_epidemics.png": share of simulations where the epidemic starts (at least 5% of students)
    # We only show the medium disease (R0 ~ 1.51), the reference disease,
    # to avoid clutter; the other two give curves of the same shape
    fig, axes = plt.subplots(1, 2, figsize=(9, 4), sharey=True)
    for j, network in enumerate(NETWORKS):
        ax = axes[j]
        for strategy in COLORS:
            x, y = curve(data, "medium", network, strategy, "n_epidemics")
            _, n = curve(data, "medium", network, strategy, "repetitions")
            ax.plot(x, y / n * 100, marker="o", ms=3, label=NAMES[strategy],
                    color=COLORS[strategy])
        ax.set_title("%s network (medium disease)" % network, fontsize=10)
        ax.set_xlabel("Vaccinated students (%)")
        ax.grid(alpha=0.3)
    axes[0].set_ylabel("Simulations with epidemic (%)")
    axes[0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_epidemics.png", dpi=150)
    print("Figures written to results/")


if __name__ == "__main__":
    main()