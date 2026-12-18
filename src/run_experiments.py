"""Runs all C simulations and stores the results in results/experiments.csv.

For each disease, each network (cumulative, temporal), each vaccination
strategy and each vaccinated fraction, we call the C program
bin/sir (or bin/sir.exe under Windows).
Allow about 3 minutes for the full version (186 calls of 1000 simulations)

python src/run_experiments.py            # full experiments
python src/run_experiments.py --fast     # quick test (few simulations)
"""
import argparse
import csv
import os
import re
import subprocess
import sys
import time

# The three diseases: same infection duration (4 days, is a choice), different beta
# Calibration of beta from R0 (testing several beta values to get the desired R0)
# were obtained by trial with AI assistance (see docs/validation.md, Test 6)
DISEASES = {
    "low": 0.0019,      # R0 ~ 1.36
    "medium": 0.0023,   # R0 ~ 1.51 (reference disease)
    "high": 0.0030,     # R0 ~ 1.82
}
NETWORKS = ["cumulative", "temporal"]
STRATEGIES = ["random", "hubs", "acquaintances"]
# Fractions from 5% to 50% in steps of 5% (arbitrary choice).
# Beyond 50%, the epidemic is already almost always blocked
# (see results/fig_strategies.png), so the simulations would no longer teach us anything.
FRACTIONS = [0.05, 0.10, 0.15, 0.20, 0.25, 0.30, 0.35, 0.40, 0.45, 0.50]

# One row of the CSV per configuration. part_mean and peak_mean are averages over
# the "repetitions" simulations; n_epidemics counts those where at least 5% of
# the students are infected; share_error is the standard error of part_mean.
COLUMNS = ["disease", "beta", "network", "strategy", "fraction",
           "part_mean", "peak_mean", "n_epidemics", "repetitions",
           "part_if_epidemic", "share_error"]

# functions

# Looks for the already-compiled C program
def find_program():
    for name in ("bin/sir", "bin/sir.exe"): # bin/sir on Linux and bin/sir.exe on Windows
        if os.path.exists(name):
            return name
    sys.exit("Error: C program not found. Compile first: make")

# Runs bin/sir once and returns (average share, average peak, number of epidemics,
# number of simulations, average share if epidemic, standard error)
# Parses the C program output with regular expressions, written with AI assistance
def run_one(program, beta, network, strategy, fraction, repetitions, seed):
    command = [program, "--beta", str(beta), "--network", network,
                "--strategy", strategy, "--fraction", str(fraction),
                "--repetitions", str(repetitions), "--seed", str(seed)]
    output = subprocess.run(command, capture_output=True, text=True,
                            check=True).stdout
    # We extract the numbers from the text printed by the C program
    m1 = re.search(r"final share = ([0-9.]+) \| peak = ([0-9.]+)", output)
    m2 = re.search(r"Epidemics .*: (\d+) out of (\d+)", output)

    if m1 is None or m2 is None:
        sys.exit("Error: unreadable program output:\n" + output)
    m3 = re.search(r"epidemic starts = ([0-9.]+)", output)
    part_if_epidemic = float(m3.group(1)) if m3 else 0.0

    # Standard error of the mean (uncertainty due to randomness), printed by the C program
    m4 = re.search(r"standard error of the mean: ([0-9.]+)", output)
    if m4 is None:
        sys.exit("Error: standard error not found in program output")
    share_error = float(m4.group(1))

    return (float(m1.group(1)), float(m1.group(2)), int(m2.group(1)),
            int(m2.group(2)), part_if_epidemic, share_error)


# Main code
def main():
    # Command-line options
    parser = argparse.ArgumentParser()
    parser.add_argument("--fast", action="store_true",
                         help="quick test: 100 simulations, 3 fractions")
    parser.add_argument("--repetitions", type=int, default=1000)
    # A single seed (default 1) for all configurations: rerunning the script
    # with the same seed gives exactly the same CSV: reproducible results
    # Each configuration therefore restarts with the same sequence of random numbers
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--output", default="results/experiments.csv")

    args = parser.parse_args()
    # Run the fast version if requested on the command line
    repetitions = args.repetitions
    fractions = FRACTIONS
    if args.fast:
        repetitions = 100
        fractions = [0.1, 0.3, 0.5]

    program = find_program()
    os.makedirs(os.path.dirname(args.output), exist_ok=True)

    # List of all simulations to run
    # The fraction 0 (no vaccine) does not depend on the strategy.
    rows = []
    for disease, beta in DISEASES.items():
        for network in NETWORKS:
            rows.append((disease, beta, network, "none", 0.0))
            for strategy in STRATEGIES:
                for fraction in fractions:
                    rows.append((disease, beta, network, strategy, fraction))
    # We run the simulations and write their result to the CSV file
    start = time.time()
    with open(args.output, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(COLUMNS)
        
        for i, (disease, beta, network, strategy, fraction) in enumerate(rows):
            part, peak, n_epi, n_rep, part_epi, error = run_one(
                program, beta, network, strategy, fraction, repetitions,
                args.seed)
            writer.writerow([disease, beta, network, strategy, fraction,
                               part, peak, n_epi, n_rep, part_epi, error])

            f.flush()
            print("[%d/%d] %s | %s | %s | fraction %.2f -> final share %.3f"
                  % (i + 1, len(rows), disease, network, strategy, fraction,
                     part), flush=True)
    print("Done in %.0f s. Results: %s" % (time.time() - start, args.output))


if __name__ == "__main__":
    main()