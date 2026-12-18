"""Computes the numbers of tables 1 and 3 of the report and stores them in results/.
Adedd after th writing of the report, before this these number were obtained by typing the commands by hand.

Table 1: R0 measured for each disease (same command as Test 6 of docs/validation.md)
Table 3: cumulative and temporal networks without vaccination, 10,000 simulations
         per case (same commands as Test 15 of docs/validation.md)


python src/run_tables.py            # full version (about 1 minute)
python src/run_tables.py --fast     # quick test (500 simulations per case)
"""
import argparse
import csv
import math
import re
import subprocess
import sys

# We reuse the diseases, the networks and the functions of run_experiments.py,
# so that beta is written in only one place in the project
from run_experiments import DISEASES, NETWORKS, find_program, run_one

# Number of trials to measure R0, same value as in Test 6
R0_TRIALS = 2000
# Same seed as run_experiments.py: rerunning the script gives the same CSV
SEED = 1

# functions

# Runs bin/sir with the --r0 option and returns the measured R0
# Parses the C program output with a regular expression, as in run_experiments.py
def measure_r0(program, beta):
    command = [program, "--beta", str(beta), "--r0", str(R0_TRIALS),
               "--seed", str(SEED)]
    output = subprocess.run(command, capture_output=True, text=True,
                            check=True).stdout
    # We extract the number from the line "R0 measured on 2000 trials: 1.512 (...)"
    match = re.search(r"R0 measured on \d+ trials: ([0-9.]+)", output)
    if match is None:
        sys.exit("Error: unreadable program output:\n" + output)
    return float(match.group(1))


# Main code
def main():
    # Command-line options
    parser = argparse.ArgumentParser()
    parser.add_argument("--fast", action="store_true",
                        help="quick test: 500 simulations per case")
    args = parser.parse_args()
    # 10,000 simulations per case, as in Test 15: with this number the
    # cumulative - temporal gap is larger than the uncertainty
    repetitions = 10000
    if args.fast:
        repetitions = 500

    program = find_program()

    # Table 1: one line per disease with its beta and its measured R0
    with open("results/table_r0.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["disease", "beta", "r0"])
        for disease, beta in DISEASES.items():
            r0 = measure_r0(program, beta)
            writer.writerow([disease, beta, r0])
            print("%s: beta = %g, R0 = %.3f" % (disease, beta, r0))

    # Table 3: one line per disease and per network, without vaccination
    # (strategy "none", fraction 0)
    with open("results/table_no_vaccine.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["disease", "beta", "network", "share_mean",
                         "share_error", "peak_mean", "n_epidemics",
                         "repetitions", "share_if_epidemic"])
        for disease, beta in DISEASES.items():
            # We keep the share and its error of each network to compute the gap
            shares = {}
            errors = {}
            for network in NETWORKS:
                share, peak, n_epi, n_rep, share_epi, error = run_one(
                    program, beta, network, "none", 0.0, repetitions, SEED)
                writer.writerow([disease, beta, network, share, error, peak,
                                 n_epi, n_rep, share_epi])
                shares[network] = share
                errors[network] = error
                print("%s | %s: share = %.2f %% (SE %.2f), peak = %.1f, "
                      "epidemics = %d/%d" % (disease, network, share * 100,
                                             error * 100, peak, n_epi, n_rep))

            # Gap temporal - cumulative ("Ecart" column of table 3)
            # Its error is the square root of the sum of the squares of the two
            # errors, and the 95% interval is plus or minus 1.96 times this error
            # (same rule as fig_difference.png in plot_experiments.py)
            gap = shares["temporal"] - shares["cumulative"]
            margin = 1.96 * math.sqrt(errors["temporal"] ** 2
                                      + errors["cumulative"] ** 2)
            print("%s: gap = %+.1f +/- %.1f points"
                  % (disease, gap * 100, margin * 100))

    print("Tables written to results/table_r0.csv and results/table_no_vaccine.csv")


if __name__ == "__main__":
    main()