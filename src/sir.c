
/* sir.c : simulation SIR sur un réseau de contacts.
 *
 * Etape 3.1 : lecture des fichiers produits par src/prepare_data.py
 * et vérification des effectifs.
 *
 * Usage : bin/sir [dossier_des_fichiers]   (par défaut : results)
 */
#include <stdio.h>
#include <stdlib.h>

#define PATH_LEN 256
#define DEFAULT_DIR "results"

typedef struct { int index; int id; int class_id; } Node;
typedef struct { int i; int j; int n_contacts; } Edge;
typedef struct { long t; int i; int j; } Contact;

/* Affiche un message d'erreur et arrête le programme. */
static void die(const char *message, const char *name) {
    fprintf(stderr, "Erreur : %s (%s)\n", message, name);
    exit(EXIT_FAILURE);
}

/* Ouvre dir/name en lecture, ou arrête le programme. */
static FILE *open_or_die(const char *dir, const char *name) {
    char path[PATH_LEN];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "r");
    if (f == NULL) die("impossible d'ouvrir le fichier", path);
    return f;
}

/* Compte les lignes d'un fichier : une ligne = un élément à lire. */
static int count_lines(const char *dir, const char *name) {
    FILE *f = open_or_die(dir, name);
    int n = 0, c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') n++;
    }
    fclose(f);
    return n;
}

/* nodes.txt : "indice identifiant_d_origine indice_de_classe" */
static Node *read_nodes(const char *dir, int *n) {
    const char *name = "nodes.txt";
    *n = count_lines(dir, name);
    Node *nodes = malloc((size_t)*n * sizeof *nodes);
    if (nodes == NULL) die("mémoire insuffisante", name);
    FILE *f = open_or_die(dir, name);
    for (int k = 0; k < *n; k++) {
        if (fscanf(f, "%d %d %d", &nodes[k].index, &nodes[k].id,
                   &nodes[k].class_id) != 3) die("ligne illisible", name);
    }
    fclose(f);
    return nodes;
}

/* edges_aggregated.txt : "i j nombre_de_contacts" (réseau cumulé) */
static Edge *read_edges(const char *dir, int *n) {
    const char *name = "edges_aggregated.txt";
    *n = count_lines(dir, name);
    Edge *edges = malloc((size_t)*n * sizeof *edges);
    if (edges == NULL) die("mémoire insuffisante", name);
    FILE *f = open_or_die(dir, name);
    for (int k = 0; k < *n; k++) {
        if (fscanf(f, "%d %d %d", &edges[k].i, &edges[k].j,
                   &edges[k].n_contacts) != 3) die("ligne illisible", name);
    }
    fclose(f);
    return edges;
}

/* contacts_temporal.txt : "temps_en_secondes i j" (réseau temporel) */
static Contact *read_contacts(const char *dir, int *n) {
    const char *name = "contacts_temporal.txt";
    *n = count_lines(dir, name);
    Contact *contacts = malloc((size_t)*n * sizeof *contacts);
    if (contacts == NULL) die("mémoire insuffisante", name);
    FILE *f = open_or_die(dir, name);
    for (int k = 0; k < *n; k++) {
        if (fscanf(f, "%ld %d %d", &contacts[k].t, &contacts[k].i,
                   &contacts[k].j) != 3) die("ligne illisible", name);
    }
    fclose(f);
    return contacts;
}

int main(int argc, char *argv[]) {
    const char *dir = (argc > 1) ? argv[1] : DEFAULT_DIR;

    int n_nodes, n_edges, n_contacts;
    Node *nodes = read_nodes(dir, &n_nodes);
    Edge *edges = read_edges(dir, &n_edges);
    Contact *contacts = read_contacts(dir, &n_contacts);

    /* Nombre de classes : plus grand indice de classe + 1 */
    int n_classes = 0;
    for (int k = 0; k < n_nodes; k++) {
        if (nodes[k].class_id + 1 > n_classes) n_classes = nodes[k].class_id + 1;
    }

    /* Somme des contacts du réseau cumulé : doit égaler le nombre de
     * contacts du réseau temporel (même données, deux représentations). */
    long total = 0;
    for (int k = 0; k < n_edges; k++) total += edges[k].n_contacts;

    printf("Eleves                       : %d\n", n_nodes);
    printf("Classes                      : %d\n", n_classes);
    printf("Liens du reseau cumule       : %d\n", n_edges);
    printf("Contacts du reseau temporel  : %d\n", n_contacts);
    printf("Somme des contacts cumules   : %ld\n", total);
    printf("Dernier contact (heures)     : %.1f\n",
           contacts[n_contacts - 1].t / 3600.0);

    free(nodes);
    free(edges);
    free(contacts);
    return 0;
}