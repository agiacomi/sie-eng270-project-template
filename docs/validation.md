# SIR model validation tests

All tests below were run on Windows (`.\\bin\\sir.exe`). Under Linux, use
`./bin/sir` with the same options. Unless stated otherwise, the default
parameters are used (`beta = 0.0015`, `duration = 4` days, `step = 1` hour,
`seed = 1`, `network = cumulative`, `strategy = none`, `fraction = 0`).



## SIR model on the cumulative network

Tests run with the default beta = 0.0015.

### Test 1: no transmission

Command: `.\\bin\\sir.exe --beta 0`

Expected: nobody transmits the disease, only patient zero is infected.

Result: `Average over 1 simulation(s): final share = 0.003 | peak = 1.0`

OK

### Test 2: reproducibility, same seed (same sequence of draws)

Command: `.\\bin\\sir.exe --repetitions 100`, run twice.

Expected: same result, because the same sequence of random numbers is used.

Result 1: `Average over 100 simulation(s): final share = 0.036 | peak = 4.2`

Result 2: `Average over 100 simulation(s): final share = 0.036 | peak = 4.2`

OK

### Test 3: changing the randomness, different seed (different sequence of draws)

Command: `.\\bin\\sir.exe --repetitions 100 --seed 2`, to be compared with Test 2.

Expected: different result but same order of magnitude.

Result: `Average over 100 simulation(s): final share = 0.040 | peak = 4.8`

OK

### Test 4: time step, update frequency

A lot of simulations are needed because results are highly variable from one
simulation to the next (they either die out or explode). Goal: validate step = 1 h.

Command 1: `.\\bin\\sir.exe --beta 0.003 --repetitions 2000 --step 1`

Command 2: `.\\bin\\sir.exe --beta 0.003 --repetitions 2000 --step 0.25`

Expected: close averages, small difference in final share, to validate step = 1 h.

Result 1: `Average over 2000 simulation(s): final share = 0.219 | peak = 17.1`

Result 2: `Average over 2000 simulation(s): final share = 0.214 | peak = 17.0`

OK, step = 1 h is sufficient.

### Test 5: effect of beta

Command 1: `.\\bin\\sir.exe --beta 0.003 --repetitions 200`

Command 2: `.\\bin\\sir.exe --beta 0.006 --repetitions 200`

Expected: the larger beta is, the larger the final share and the peak.

Result 1: `Average over 200 simulation(s): final share = 0.202 | peak = 16.2`

Result 2: `Average over 200 simulation(s): final share = 0.640 | peak = 66.9`

OK

### Test 6: calibrating beta from R0 

#### Reference disease

Command: `.\\bin\\sir.exe --beta 0.0023 --r0 2000`

Expected: R0 = 1.5.

Result: `R0 measured on 2000 trials: 1.512 (beta = 0.0023, duration = 4 d)`

OK, close to 1.5 (reference disease: seasonal flu). Beta retained: 0.0023
(R0 measured to within about 0.1).

Going further and calibrating for a less or more contagious disease ("low" and "high"):

#### Low disease:

Command: `.\\bin\\sir.exe --beta 0.0019 --r0 2000`

Result: `R0 measured on 2000 trials: 1.361 (beta = 0.0019, duration = 4 d)`

#### High disease:

Command: `.\\bin\\sir.exe --beta 0.003 --r0 2000`

Result: `R0 measured on 2000 trials: 1.823 (beta = 0.003, duration = 4 d)`

Conclusion: low beta = 0.0019 (R0 = 1.36), medium beta = 0.0023 (R0 = 1.51),
high beta = 0.003 (R0 = 1.82).

---

## SIR model on the temporal network

The temporal network was added to `sir.c` with:
- wrap-around of the week of contacts (counter `lap`),
- random start of the epidemic within the week.

Tests run with the default beta = 0.0015.

### Test 7: no transmission

Command: `.\\bin\\sir.exe --network temporal --beta 0`

Expected: nobody transmits the disease, only patient zero is infected.

Result: `Average over 1 simulation(s): final share = 0.003 | peak = 1.0`

OK

### Test 8: reproducibility

Command: `.\\bin\\sir.exe --network temporal --repetitions 100`, run twice.

Expected: same result.

Result 1: `Average over 100 simulation(s): final share = 0.033 | peak = 4.1`

Result 2: `Average over 100 simulation(s): final share = 0.033 | peak = 4.1`

OK

### Test 9: different seed, different result

Command: `.\\bin\\sir.exe --network temporal --repetitions 100 --seed 2`

Result: `Average over 100 simulation(s): final share = 0.033 | peak = 4.2`

OK, peak goes from 4.1 to 4.2.

### Test 10: time step

Command: `.\\bin\\sir.exe --network temporal --repetitions 2000 --step 1`
and another run with `--step 0.25`.

Expected: close results.

Result 1: `Average over 2000 simulation(s): final share = 0.028 | peak = 3.8`

Result 2: `Average over 2000 simulation(s): final share = 0.028 | peak = 3.9`

OK





## Vaccination SIR tests, cumulative and temporal networks

### Test 11: cumulative network is still consistent after adding vaccination and temporal network

Command: `.\\bin\\sir.exe --beta 0.0023 --repetitions 1000 --strategy none`

Result: `Average over 1000 simulation(s): final share = 0.099 | peak = 9.0`
`Epidemics (>= 5% infected): 375 out of 1000 | average share when the epidemic starts = 0.251`

OK

### Test 12: vaccination reduces the epidemic (cumulative network, fraction 0.2 vaccinated, beta 0.0023, 1000 simulations, all strategies)

Expected: all strategies do better than "none".

Result (final share): none = 0.099, random = 0.034, acquaintances = 0.029, hubs = 0.014

OK

### Test 13: vaccination reduces the epidemic (temporal network, fraction 0.2 vaccinated, beta 0.0023, 1000 simulations, all strategies)

Expected: all strategies do better than "none".

Result (final share): none = 0.093, random = 0.035, acquaintances = 0.026, hubs = 0.014

OK (same ranking as cumulative)

### Test 14: 90% vaccinated, final share close to 0

Command: `.\\bin\\sir.exe --beta 0.0023 --repetitions 200 --strategy random --fraction 0.9`

Result: `Average over 200 simulation(s): final share = 0.004 | peak = 1.1`
`Epidemics (>= 5% infected): 0 out of 200`

OK

### Test 15: checking the gap between cumulative and temporal (real or noise), 10,000 simulations

Command: `.\\bin\\sir.exe --beta 0.003 --repetitions 10000 --network cumulative`

Result: `Average over 10000 simulation(s): final share = 0.222 | peak = 17.2`
`Epidemics (>= 5% infected): 4985 out of 10000 | average share when the epidemic starts = 0.439`

Command: `.\\bin\\sir.exe --beta 0.003 --repetitions 10000 --network temporal`

Result: `Average over 10000 simulation(s): final share = 0.197 | peak = 15.7`
`Epidemics (>= 5% infected): 4695 out of 10000 | average share when the epidemic starts = 0.412`

Command: `.\\bin\\sir.exe --beta 0.0023 --repetitions 10000 --network cumulative`

Result: `Average over 10000 simulation(s): final share = 0.102 | peak = 9.1`
`Epidemics (>= 5% infected): 3785 out of 10000 | average share when the epidemic starts = 0.256`

Command: `.\\bin\\sir.exe --beta 0.0023 --repetitions 10000 --network temporal`

Result: `Average over 10000 simulation(s): final share = 0.091 | peak = 8.6`
`Epidemics (>= 5% infected): 3588 out of 10000 | average share when the epidemic starts = 0.240`

Conclusion: the gap is real (with 10,000 simulations, the uncertainty on the mean or the gap is smaller). For both beta = 0.003 and beta = 0.0023, both gaps are about -11%.