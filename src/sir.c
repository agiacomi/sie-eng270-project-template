/* SIR-type epidemic simulation (S = susceptible, I = infected, R = recovered)
 on the cumulative or temporal network with a vaccination strategy

 The code reads the files produced by prepare_data.py

 Example command: bin/sir --beta 0.0015 --duration 4 --seed 1 --repetitions 100

 Options (if not specified: default value):

    --beta: probability that an I transmits the disease to an S per 20-sec contact (0.0015)
    --duration: average duration of infection, in days (4)
    --step: duration of one time step of the model, updated every step hours (1)
    --seed: random generator seed, same seed = same results (1)
    --repetitions: number of simulations (1)
    --strategy: vaccination method none, random, hubs or acquaintances (none)
    --fraction: share of students vaccinated before the epidemic (they are never I) between 0 and 0.9 (0)
    --network: cumulative or temporal (cumulative)
    --r0: used to calibrate beta, if > 0: measure R0 with this number of trials, no simulation (0)
    --folder: data files folder (results)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DEFAULT_FOLDER "results"
#define PATH_SIZE 256  /* maximum size of a file path */
#define MAX_STEPS 100000    /* safety: maximum number of steps per simulation */

/* The 4 states of a student */
#define SUSCEPTIBLE 0
#define INFECTED 1
#define RECOVERED 2
#define VACCINATED 3

/* Network type */
#define CUMULATIVE 0
#define TEMPORAL 1

/* A simulation counts as an "epidemic" if at least this share of students was infected */
#define EPIDEMIC_THRESHOLD 0.05 /* 5% is a choice, out of 327 that represents 16 students, Suggested by AI */

/* Vaccination strategies */
#define NONE 0
#define RANDOM 1
#define HUBS 2
#define ACQUAINTANCES 3

/* Random numbers
 Used: xorshift64* generator (Marsaglia 2003; Vigna 2016), instead of rand() suggested by AI 
 so that Windows and Linux give the same results
 */
unsigned long long random_state = 88172645463325252ULL;

/* Returns a random number between 0 (included) and 1 (excluded) */
double random_double(void) {
    random_state ^= random_state >> 12;
    random_state ^= random_state << 25;
    random_state ^= random_state >> 27;
    unsigned long long x = random_state * 2685821657736338717ULL;
    return (double)(x >> 11) / 9007199254740992.0;
}

/* Sets the seed: the same seed always gives the same sequence of numbers */
void init_random(unsigned long long seed) {
    random_state = 88172645463325252ULL + seed;
    for (int k = 0; k < 20; k++) {
        random_double();
    }
}

/* Reserves memory, if there is not enough (no address found), prints an error and stops the program */
void *reserve(size_t size) {
    void *p = malloc(size);
    if (p == NULL) {
        printf("Error: not enough memory\n");
        exit(1);
    }
    return p;
}

/* Opens a file from the folder, if it fails, stops the program */
FILE *open_file(const char *folder, const char *name, const char *mode) {
    char path[PATH_SIZE];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    FILE *f = fopen(path, mode);
    if (f == NULL) {
        printf("Error: cannot open %s\n", path);
        exit(1);
    }
    return f;
}

/* Counts the lines of a file (adds 1 for each newline), reads the file */
int count_lines(const char *folder, const char *name) {
    FILE *f = open_file(folder, name, "r");
    int n = 0;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {
            n = n + 1;
        }
    }
    fclose(f);
    return n;
}

/* Reading the output files of prepare_data.py */

/* students.txt: each line contains "number  identifier  class" */
void read_students(const char *folder, int n, int *class) {
    FILE *f = open_file(folder, "students.txt", "r");
    int number, identifier;
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%d %d %d", &number, &identifier, &class[k]) != 3) {
            printf("Error: unreadable line in students.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/* cumulative_contacts.txt: each line contains "student1  student2  number_of_contacts"
  This is the cumulative network: one link per pair of students */
void read_cumulative_contacts(const char *folder, int n, int *student1, int *student2,
                int *number_of_contacts) {
    FILE *f = open_file(folder, "cumulative_contacts.txt", "r");
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%d %d %d", &student1[k], &student2[k], &number_of_contacts[k]) != 3) {
            printf("Error: unreadable line in cumulative_contacts.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/* temporal_contacts.txt: each line contains "time  student1  student2"
 This is the temporal network: one 20-second contact per line */
void read_temporal_contacts(const char *folder, int n, long *time, int *student1,
                   int *student2) {
    FILE *f = open_file(folder, "temporal_contacts.txt", "r");
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%ld %d %d", &time[k], &student1[k], &student2[k]) != 3) {
            printf("Error: unreadable line in temporal_contacts.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/* Neighbors and vaccination. Part implemented with AI assistance */

/* For each student, builds the list of neighbors: students with whom there is at least one link
 neighbor: list of all neighbors of all students in sequence
 start: list of where each student's list begins in neighbor
 the neighbors of student k are neighbor[start[k]] up to neighbor[start[k+1]-1]. */
void build_neighbors(int n_students, int n_cumulative_contacts, int *student1, int *student2,
                        int *start, int *neighbor) {
    for (int k = 0; k <= n_students; k++) {
        start[k] = 0;
    }
    for (int k = 0; k < n_cumulative_contacts; k++) {
        start[student1[k] + 1]++;
        start[student2[k] + 1]++;
    }
    for (int k = 0; k < n_students; k++) {
        start[k + 1] = start[k + 1] + start[k];
    }
    int *place = reserve(n_students * sizeof(int));
    for (int k = 0; k < n_students; k++) {
        place[k] = start[k];
    }
    for (int k = 0; k < n_cumulative_contacts; k++) {
        neighbor[place[student1[k]]++] = student2[k];
        neighbor[place[student2[k]]++] = student1[k];
    }
    free(place);
}

/* Vaccinates a share "fraction" of students according to the chosen strategy
  Vaccinated students move to the VACCINATED state: they can no longer be infected */
void vaccinate(int strategy, double fraction, int n_students, int *start,
              int *neighbor, int *state) {
    int n_vacc = (int)(fraction * n_students + 0.5);
    if (strategy == NONE || n_vacc == 0) {
        return;
    }

    if (strategy == RANDOM) {
        /* We shuffle the list of students, then take the first n_vacc */
        int *list = reserve(n_students * sizeof(int));
        for (int k = 0; k < n_students; k++) {
            list[k] = k;
        }
        for (int k = 0; k < n_vacc; k++) {
            int j = k + (int)(random_double() * (n_students - k));
            int temp = list[k];
            list[k] = list[j];
            list[j] = temp;
            state[list[k]] = VACCINATED;
        }
        free(list);
    } else if (strategy == HUBS) {
        /* We vaccinate the students with the most neighbors */
        for (int v = 0; v < n_vacc; v++) {
            int best = -1;
            for (int k = 0; k < n_students; k++) {
                if (state[k] == VACCINATED) {
                    continue;
                }
                if (best < 0 || start[k + 1] - start[k] >
                                        start[best + 1] - start[best]) {
                    best = k;
                }
            }
            state[best] = VACCINATED;
        }
    } else if (strategy == ACQUAINTANCES) {
        /* We pick a student at random, and vaccinate one of their neighbors */
        int done = 0;
        int trials = 0;
        while (done < n_vacc && trials < 1000 * n_vacc) {
            trials++;
            int a = (int)(random_double() * n_students);
            int degree = start[a + 1] - start[a];
            if (degree == 0) {
                continue;
            }
            int b = neighbor[start[a] + (int)(random_double() * degree)];
            if (state[b] != VACCINATED) {
                state[b] = VACCINATED;
                done++;
            }
        }
    }
}

/* Simulation
 A time step takes place in three stages:
 1) Transmission: for each link between an infected and a susceptible, we randomly draw whether the disease is transmitted
 2) Recovery: each infected recovers with probability q
 3) Update: newly infected students move to the INFECTED state
 Newly infected are recorded separately (array "new") so that the order of links in the file does not change the result
 If "output" is not NULL, we write the evolution (time, S, I, R)
 We return the share of students that were infected (patient zero included) and the largest number of infected at the same time (the peak)
*/
void simulate(int n_students, int n_cumulative_contacts, int *student1, int *student2, double *contact_probability,
             double q, double step_h, int *state, int *new_infected, FILE *output,
             int strategy, double fraction, int *start, int *neighbor,
             int network, double beta, int n_temporal_contacts, long *contact_times,
             int *temporal_student1, int *temporal_student2, double period_s,
             double *final_share, int *peak) {
    for (int k = 0; k < n_students; k++) {
        state[k] = SUSCEPTIBLE;
        new_infected[k] = 0;
    }

    /* Vaccination before the start of the epidemic */
    vaccinate(strategy, fraction, n_students, start, neighbor, state);

    /* Patient zero is a non-vaccinated student picked at random */
    int zero;
    do {
        zero = (int)(random_double() * n_students);
    } while (state[zero] == VACCINATED);
    state[zero] = INFECTED;

    /* Temporal network: we loop the week of data
     The epidemic starts at a time picked at random in the week
     "next" is the next contact to process and "lap" the number of weeks already elapsed */
    double start_s = 0.0;
    int next = 0;
    long lap = 0; /*Suggested by AI*/
    if (network == TEMPORAL) {
        start_s = random_double() * period_s;
        while (next < n_temporal_contacts && contact_times[next] < start_s) {
            next++;
        }
        if (next == n_temporal_contacts) {
            next = 0;
            lap = 1;
        }
    }

    *peak = 0;
    int n_susceptible = n_students;
    int n_vaccinated = 0;
    int step = 0;
    while (step < MAX_STEPS) {
        /* We count the students in each state */
        n_susceptible = 0;
        n_vaccinated = 0;
        int n_infected = 0;
        int n_recovered = 0;
        for (int k = 0; k < n_students; k++) {
            if (state[k] == SUSCEPTIBLE) {
                n_susceptible++;
            } else if (state[k] == INFECTED) {
                n_infected++;
            } else if (state[k] == VACCINATED) {
                n_vaccinated++;
            } else {
                n_recovered++;
            }
        }
        if (output != NULL) {
            fprintf(output, "%.2f,%d,%d,%d\n", step * step_h, n_susceptible,
                    n_infected, n_recovered);
        }
        if (n_infected > *peak) {
            *peak = n_infected;
        }
        if (n_infected == 0) {
            break;  /* no one is contagious anymore: the epidemic is over */
        }

        /* 1) Transmissions */
        if (network == CUMULATIVE) {
            for (int k = 0; k < n_cumulative_contacts; k++) {
                int a = student1[k];
                int b = student2[k];
                /*To know if the disease is transmitted, we draw a random number
                   between 0 and 1 and compare it to the link probability:
                   if it is smaller, the disease is transmitted*/
                if (state[a] == INFECTED && state[b] == SUSCEPTIBLE) {
                    if (random_double() < contact_probability[k]) {
                        new_infected[b] = 1;
                    }
                } else if (state[b] == INFECTED && state[a] == SUSCEPTIBLE) {
                    if (random_double() < contact_probability[k]) {
                        new_infected[a] = 1;
                    }
                }
            }
        } else {
            /* We process the real 20 s contacts of this time step */
            double end_s = start_s + (step + 1) * step_h * 3600.0;
            while (lap * period_s + contact_times[next] < end_s) {
                int a = temporal_student1[next];
                int b = temporal_student2[next];
                /*Same principle, but for a 20 s contact the probability is beta*/
                if (state[a] == INFECTED && state[b] == SUSCEPTIBLE) {
                    if (random_double() < beta) {
                        new_infected[b] = 1;
                    }
                } else if (state[b] == INFECTED && state[a] == SUSCEPTIBLE) {
                    if (random_double() < beta) {
                        new_infected[a] = 1;
                    }
                }
                next++;
                if (next == n_temporal_contacts) {
                    next = 0;
                    lap++;
                }
            }
        }

        /* 2) Recoveries: each infected recovers with probability q
           As for transmission, we draw a random number, if it is smaller than q, it moves to RECOVERED */
        for (int k = 0; k < n_students; k++) {
            if (state[k] == INFECTED && random_double() < q) {
                state[k] = RECOVERED;
            }
        }

        /* 3) Update */
        for (int k = 0; k < n_students; k++) {
            if (new_infected[k] == 1) {
                state[k] = INFECTED;
                new_infected[k] = 0;
            }
        }
        step++;
    }
    if (step == MAX_STEPS) {
        printf("Warning: simulation stopped after %d steps\n", MAX_STEPS);
    }
    /* Share of all students that were infected (vaccinated ones do not count) */
    *final_share = (double)(n_students - n_susceptible - n_vaccinated) / n_students;
}

/* Function to measure R0, 
 R0 = average number of students directly infected by a single infected placed in a fully susceptible population, during its entire infection duration
 We repeat with a patient zero picked at random */
double measure_r0(int n_trials, int n_students, int n_cumulative_contacts, int *student1,
                  int *student2, double *contact_probability, double q) {
    int *already = reserve(n_students * sizeof(int));
    long total = 0;
    for (int trial = 0; trial < n_trials; trial++) {
        for (int k = 0; k < n_students; k++) {
            already[k] = 0;
        }
        int zero = (int)(random_double() * n_students);
        int step = 0;
        while (step < MAX_STEPS) {
            /* The patient zero can infect each of its neighbors */
            for (int k = 0; k < n_cumulative_contacts; k++) {
                int other = -1;
                if (student1[k] == zero) {
                    other = student2[k];
                } else if (student2[k] == zero) {
                    other = student1[k];
                }
                if (other >= 0 && already[other] == 0 && random_double() < contact_probability[k]) {
                    already[other] = 1;
                    total++;
                }
            }
            /* Then they recover with probability q */
            if (random_double() < q) {
                break;
            }
            step++;
        }
    }
    free(already);
    return (double)total / n_trials;
}

int main(int argc, char *argv[]) {
    /* Default parameter values (modifiable on the command line) */
    const char *folder = DEFAULT_FOLDER;
    double beta = 0.0015;
    double duration_days = 4.0;
    double step_h = 1.0;
    int seed = 1;
    int repetitions = 1;
    int strategy = NONE;
    double fraction = 0.0;
    int network = CUMULATIVE;
    int r0_trials = 0;   /* if > 0: we measure R0 instead of simulating */

    /* Reading the options typed on the command line */
    for (int k = 1; k < argc; k += 2) {
        /* If there is an option without a value, we return an error */
        if (k + 1 >= argc) {
            printf("Error: missing value after %s\n", argv[k]);
            return 1;
        }
        if (strcmp(argv[k], "--beta") == 0) {
            beta = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--duration") == 0) {
            duration_days = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--step") == 0) {
            step_h = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--seed") == 0) {
            seed = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--repetitions") == 0) {
            repetitions = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--strategy") == 0) {
            if (strcmp(argv[k + 1], "none") == 0) {
                strategy = NONE;
            } else if (strcmp(argv[k + 1], "random") == 0) {
                strategy = RANDOM;
            } else if (strcmp(argv[k + 1], "hubs") == 0) {
                strategy = HUBS;
            } else if (strcmp(argv[k + 1], "acquaintances") == 0) {
                strategy = ACQUAINTANCES;
            } else {
                printf("Error: unknown strategy %s\n", argv[k + 1]);
                return 1;
            }
        } else if (strcmp(argv[k], "--network") == 0) {
            if (strcmp(argv[k + 1], "cumulative") == 0) {
                network = CUMULATIVE;
            } else if (strcmp(argv[k + 1], "temporal") == 0) {
                network = TEMPORAL;
            } else {
                printf("Error: unknown network %s\n", argv[k + 1]);
                return 1;
            }
        } else if (strcmp(argv[k], "--fraction") == 0) {
            fraction = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--r0") == 0) {
            r0_trials = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--folder") == 0) {
            folder = argv[k + 1];
        } else {
            /* If an unknown option is given, we return an error */
            printf("Error: unknown option %s\n", argv[k]);
            return 1;
        }
    }
    /* If values are not valid we return an error */
    if (beta < 0 || beta > 1 || duration_days <= 0 || step_h <= 0 || repetitions < 1 ||
        fraction < 0 || fraction > 0.9) {
        printf("Error: invalid parameter value\n");
        return 1;
    }

    /* 1. We count the lines to know what size to give the arrays */
    int n_students   = count_lines(folder, "students.txt");
    int n_cumulative_contacts    = count_lines(folder, "cumulative_contacts.txt");
    int n_temporal_contacts = count_lines(folder, "temporal_contacts.txt");

    /* 2. We reserve memory */
    int *class      = reserve(n_students * sizeof(int));
    int *cumulative_student1 = reserve(n_cumulative_contacts * sizeof(int));
    int *cumulative_student2 = reserve(n_cumulative_contacts * sizeof(int));
    int *cumulative_number_of_contacts     = reserve(n_cumulative_contacts * sizeof(int));
    double *contact_probability   = reserve(n_cumulative_contacts * sizeof(double));
    long *contact_times    = reserve(n_temporal_contacts * sizeof(long));
    int *temporal_student1    = reserve(n_temporal_contacts * sizeof(int));
    int *temporal_student2    = reserve(n_temporal_contacts * sizeof(int));
    int *state        = reserve(n_students * sizeof(int));
    int *new_infected     = reserve(n_students * sizeof(int));
    int *start       = reserve((n_students + 1) * sizeof(int));
    int *neighbor      = reserve(2 * n_cumulative_contacts * sizeof(int));

    /* 3. We read the files */
    read_students(folder, n_students, class);
    read_cumulative_contacts(folder, n_cumulative_contacts, cumulative_student1, cumulative_student2, cumulative_number_of_contacts);
    read_temporal_contacts(folder, n_temporal_contacts, contact_times, temporal_student1, temporal_student2);

    /* 4. Checking the reading */
    int n_classes = 0;
    for (int k = 0; k < n_students; k++) {
        if (class[k] + 1 > n_classes) {
            n_classes = class[k] + 1;
        }
    }
    long sum = 0;
    for (int k = 0; k < n_cumulative_contacts; k++) {
        sum = sum + cumulative_number_of_contacts[k];
    }
    double total_duration_h = contact_times[n_temporal_contacts - 1] / 3600.0;
    printf("Students: %d | Classes: %d | Links: %d | Contacts: %d\n",
           n_students, n_classes, n_cumulative_contacts, n_temporal_contacts);
    printf("Sum of cumulative contacts: %ld | Data duration: %.1f h\n",
           sum, total_duration_h);

    build_neighbors(n_students, n_cumulative_contacts, cumulative_student1, cumulative_student2, start, neighbor);

    /* 5. Model probabilities
     A link that had n contacts during the total duration T receives on average n * step / T contacts per step
     Each transmits with probability beta, so: p = 1 - (1 - beta)^(n * step / T)
     An infected recovers with probability q = 1 - exp(-step / duration) 
     Formula suggested by AI*/
    for (int k = 0; k < n_cumulative_contacts; k++) {
        contact_probability[k] = 1.0 - pow(1.0 - beta, cumulative_number_of_contacts[k] * step_h / total_duration_h);
    }
    double q = 1.0 - exp(-step_h / (duration_days * 24.0));

    /* 6. If the --r0 option is given: we measure R0 and stop */
    init_random((unsigned long long)seed);
    if (r0_trials > 0) {
        double r0 = measure_r0(r0_trials, n_students, n_cumulative_contacts, cumulative_student1,
                               cumulative_student2, contact_probability, q);
        printf("R0 measured on %d trials: %.3f (beta = %g, duration = %g d)\n",
               r0_trials, r0, beta, duration_days);
        return 0;
    }

    /* 7. The simulations */
    /* results go into the cumulative network file unless we simulate the temporal one, then they go into the temporal network */
    const char *curve_name = "sir_cumulative.csv";
    const char *summary_name = "summary_cumulative.csv";
    if (network == TEMPORAL) {
        curve_name = "sir_temporal.csv";
        summary_name = "summary_temporal.csv";
    }
    /* we open both files and write the header line */
    FILE *curve = open_file(folder, curve_name, "w");
    fprintf(curve, "time_h,S,I,R\n");
    FILE *summary = open_file(folder, summary_name, "w");
    fprintf(summary, "simulation,final_share,peak\n");

    /* A full cycle of the data lasts a little more than the last contact */
    double period_s = contact_times[n_temporal_contacts - 1] + 20.0;
    /* Totals to compute the averages */
    double sum_share = 0.0;
    double sum_share_squared = 0.0;   /* for the standard deviation */
    double sum_peak = 0.0;
    int n_epidemics = 0;
    double sum_share_epidemics = 0.0;

    /* We run "repetitions" simulations. The seed is set only once,
       before the loop: each simulation therefore continues the same sequence of
       random numbers and gives a different result from the others.*/
    for (int r = 0; r < repetitions; r++) {
        double final_share;
        int peak;
        /* We record the full curve only for the first one */
        FILE *output = NULL;
        if (r == 0) {
            output = curve;
        }
        simulate(n_students, n_cumulative_contacts, cumulative_student1, cumulative_student2, contact_probability, q, step_h,
                state, new_infected, output, strategy, fraction, start, neighbor,
                network, beta, n_temporal_contacts, contact_times, temporal_student1, temporal_student2,
                period_s, &final_share, &peak);
        /* We update the totals */
        fprintf(summary, "%d,%.5f,%d\n", r, final_share, peak);
        sum_share = sum_share + final_share;
        sum_share_squared = sum_share_squared + final_share * final_share;
        sum_peak = sum_peak + peak;
        if (final_share >= EPIDEMIC_THRESHOLD) {
            n_epidemics++;
            sum_share_epidemics = sum_share_epidemics + final_share;
        }
    }
    fclose(curve);
    fclose(summary);
    /* Display of the parameters used and the averages */
    printf("Parameters: beta = %g | duration = %g d | step = %g h | seed = %d | "
           "network = %s\n", beta, duration_days, step_h, seed,
           network == CUMULATIVE ? "cumulative" : "temporal");
    printf("Vaccination: strategy = %d (0 none, 1 random, 2 hubs, "
           "3 acquaintances) | fraction = %g\n", strategy, fraction);
    printf("Average over %d simulation(s): final share = %.3f | peak = %.1f\n",
           repetitions, sum_share / repetitions, sum_peak / repetitions);

    /* Standard deviation of the final share between simulations and standard error of the
       mean = standard deviation / square root(number of simulations): it measures the uncertainty
       of the mean due to randomness
    With only one simulation, we set 0. */
    double mean = sum_share / repetitions;
    double variance = 0.0;
    if (repetitions > 1) {
        variance = (sum_share_squared - repetitions * mean * mean) / (repetitions - 1);
    }
    if (variance < 0.0) {
        variance = 0.0;   /* small rounding error possible */
    }
    double std_dev = sqrt(variance);
    printf("Standard deviation of the final share: %.4f | standard error of the mean: %.5f\n",
           std_dev, std_dev / sqrt((double)repetitions)); 

    /* Average over the epidemics that started */
    if (n_epidemics > 0) {
        printf("Epidemics (>= %.0f%% infected): %d out of %d | average share "
               "when the epidemic starts = %.3f\n", EPIDEMIC_THRESHOLD * 100,
               n_epidemics, repetitions, sum_share_epidemics / n_epidemics);
    } else {
        printf("Epidemics (>= %.0f%% infected): 0 out of %d\n",
               EPIDEMIC_THRESHOLD * 100, repetitions);
    }

    /* 8. We free the memory */
    free(class);
    free(cumulative_student1);
    free(cumulative_student2);
    free(cumulative_number_of_contacts);
    free(contact_probability);
    free(contact_times);
    free(temporal_student1);
    free(temporal_student2);
    free(state);
    free(new_infected);
    free(start);
    free(neighbor);
    return 0;
}