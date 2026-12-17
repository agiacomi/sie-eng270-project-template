"""Displays the S, I and R curves of a simulation and the distribution of simulation results.
Command: python src/plot_sir.py [cumulative|temporal]   (default: cumulative), run sir before plot_sir.py
"""
import sys

import matplotlib
matplotlib.use("Agg")  # Saves the image without opening a window

import matplotlib.pyplot as plt
import pandas as pd

# Network choice: cumulative by default, or temporal if written after the script name
network = "cumulative"
if len(sys.argv) > 1:
    network = sys.argv[1]
if network not in ("cumulative", "temporal"):
    sys.exit("Error: the network must be 'cumulative' or 'temporal'")

# Read the simulation results
curve = pd.read_csv(f"results/sir_{network}.csv")
summary = pd.read_csv(f"results/summary_{network}.csv")


# Create a figure with two plots
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4))


# Left: evolution of students over time
days = curve["time_h"] / 24

ax1.plot(days, curve["S"], label="Susceptible (S)")
ax1.plot(days, curve["I"], label="Infected (I)")
ax1.plot(days, curve["R"], label="Recovered (R)")

ax1.set_xlabel("Time (days)")
ax1.set_ylabel("Number of students")
ax1.set_title(f"One simulation ({network} network)")
ax1.legend()


# Right: distribution of the final share of infected students
ax2.hist(summary["final_share"], bins=20)

ax2.set_xlabel("Share of students infected at the end")
ax2.set_ylabel("Number of simulations")
ax2.set_title(f"{len(summary)} simulation(s)")


# Save the image
fig.tight_layout()
fig.savefig(f"results/sir_{network}.png", dpi=150)

print(f"Figure saved: results/sir_{network}.png")