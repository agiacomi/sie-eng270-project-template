 /* Simulation d'une épidémie de type SIR(S = sain, I = infecté, R = rétabli) sur le réseau cumulé ou temporel
 Le code prend les fichier issu de prepare_data.py
 
 Exemple de commande : bin/sir --beta 0.0015 --duree 4 --graine 1 --repetitions 100
 
  
 Options (si rien est mis : valeur par défaut) :
  
    --beta: probabilité qu'un I transmette la maladie à un S par contact de 20 sec (0.0015)
    --duree: durée moyenne de l'infection, en jours (4)
    --pas: durée d'un pas de temps du modèle, on met à jour tout les pas heures (1)
    --graine: graine du générateur aléatoire, même graine = mêmes résultats car même tirage (1)
    --repetitions: nombre de simulations (1)
    --strategie: méthode de vaccination aucune, hasard, connectes ou connaissances (aucune)
    --fraction: part des élèves vaccinés avant l'épidémie(ne sont jamais I) entre 0 et 0.9 (0)
    --reseau: cumule ou temporel (cumule)
    --r0: a servi à calibrer beta, si > 0 : mesure R0 avec ce nombre d'essais pas de simulation (0)
    --dossier: dossier des fichiers de données (results)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define DOSSIER_PAR_DEFAUT "results"
#define TAILLE_CHEMIN 256  /*taille max d'un chemin de fichier, max de caractère, utile pour "char"*/
#define PAS_MAX 100000    /*sécurité : nombre maximal de pas par simulation */

/* Les 4 états d'un élève */
#define SAIN 0
#define INFECTE 1
#define RETABLI 2
#define VACCINE 3

/*Type de réseau */
#define CUMULE 0
#define TEMPOREL 1

/* Une simulation est comptée comme "épidémie" si au moins cette part des élèves a été infectée*/
#define SEUIL_EPIDEMIE 0.05 /*5% est un choix, sur 327 ça représente 16 élèves*/

/* Les stratégies de vaccination */
#define AUCUNE 0
#define HASARD 1
#define CONNECTES 2
#define CONNAISSANCES 3

/*Nombres aléatoires
  On écrit notre propre générateur (xorshift) au lieu d'utiliser rand(),pour obtenir les mêmes résultats sous Windows et sous Linux */
unsigned long long etat_alea = 88172645463325252ULL;

/* Renvoie un nombre au hasard entre 0 (inclus) et 1 (exclu) */
double alea(void) {
    etat_alea ^= etat_alea >> 12;
    etat_alea ^= etat_alea << 25;
    etat_alea ^= etat_alea >> 27;
    unsigned long long x = etat_alea * 2685821657736338717ULL;
    return (double)(x >> 11) / 9007199254740992.0;
}

/* Fixe la graine : une même graine donne toujours la même suite de nombres */
void init_alea(unsigned long long graine) {
    etat_alea = 88172645463325252ULL + graine;
    for (int k = 0; k < 20; k++) {
        alea();
    }
}


/*Lecture des fichiers*/

/* Réserve de la mémoire, si il n'y en a pas assez (pas d'adresse trouvée), on affiche une erreur et on arrête le programme */
void *reserver(size_t taille) {
    void *p = malloc(taille);
    if (p == NULL) {
        printf("Erreur : pas assez de memoire\n");
        exit(1);
    }
    return p;
}

/* Ouvre un fichier du dossier, si ça échoue, on arrête le programme*/
FILE *ouvrir(const char *dossier, const char *nom, const char *mode) {
    char chemin[TAILLE_CHEMIN];
    snprintf(chemin, sizeof chemin, "%s/%s", dossier, nom);
    FILE *f = fopen(chemin, mode);
    if (f == NULL) {
        printf("Erreur : impossible d'ouvrir %s\n", chemin);
        exit(1);
    }
    return f;
}

/* Compte les lignes d'un fichier(ajoute 1 à chaque retour de ligne), lit le fichier*/
int compter_lignes(const char *dossier, const char *nom) {
    FILE *f = ouvrir(dossier, nom, "r");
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

/*Lecture des fichier de sortie de prepare_data.py*/

/* eleves.txt : chaque ligne contient "numero  identifiant  classe" */
void lire_eleves(const char *dossier, int n, int *classe) {
    FILE *f = ouvrir(dossier, "eleves.txt", "r");
    int numero, identifiant;
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%d %d %d", &numero, &identifiant, &classe[k]) != 3) {
            printf("Erreur : ligne illisible dans eleves.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/* contacts_cumules.txt : chaque ligne contient "eleve1  eleve2  nombre_contacts"
  C'est le réseau cumulé : un lien par paire d'élèves */
void lire_contacts_cumules(const char *dossier, int n, int *eleve1, int *eleve2,
                int *nombre_contacts) {
    FILE *f = ouvrir(dossier, "contacts_cumules.txt", "r");
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%d %d %d", &eleve1[k], &eleve2[k], &nombre_contacts[k]) != 3) {
            printf("Erreur : ligne illisible dans contacts_cumules.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/* contacts_temporels.txt : chaque ligne contient "temps  eleve1  eleve2"
 C'est le réseau temporel : un contact de 20 secondes par ligne */
void lire_contacts_temporels(const char *dossier, int n, long *temps, int *eleve1,
                   int *eleve2) {
    FILE *f = ouvrir(dossier, "contacts_temporels.txt", "r");
    for (int k = 0; k < n; k++) {
        if (fscanf(f, "%ld %d %d", &temps[k], &eleve1[k], &eleve2[k]) != 3) {
            printf("Erreur : ligne illisible dans contacts_temporels.txt\n");
            exit(1);
        }
    }
    fclose(f);
}

/*Voisins et vaccination */

/* Pour chaque élève, construit la liste des voisins: élèves avec lesquels on a au moin un lien
 voisin: liste de tout les voisins de tous les élèves à la suite
 début: liste de où commence la liste de chaque élève dans voisin
 les voisins de l'élève k sont voisin[debut[k]] jusqu'à voisin[debut[k+1]-1]. */
void construire_voisins(int n_eleves, int n_contacts_cumules, int *eleve1, int *eleve2,
                        int *debut, int *voisin) {
    for (int k = 0; k <= n_eleves; k++) {
        debut[k] = 0;
    }
    for (int k = 0; k < n_contacts_cumules; k++) {
        debut[eleve1[k] + 1]++;
        debut[eleve2[k] + 1]++;
    }
    for (int k = 0; k < n_eleves; k++) {
        debut[k + 1] = debut[k + 1] + debut[k];
    }
    int *place = reserver(n_eleves * sizeof(int));
    for (int k = 0; k < n_eleves; k++) {
        place[k] = debut[k];
    }
    for (int k = 0; k < n_contacts_cumules; k++) {
        voisin[place[eleve1[k]]++] = eleve2[k];
        voisin[place[eleve2[k]]++] = eleve1[k];
    }
    free(place);
}

/* Vaccine une part "fraction" des élèves selon la stratégie choisie
  Les élèves vaccinés passent à l'état VACCINE : ils ne peuvent plus être infectés */
void vacciner(int strategie, double fraction, int n_eleves, int *debut,
              int *voisin, int *etat) {
    int n_vacc = (int)(fraction * n_eleves + 0.5);
    if (strategie == AUCUNE || n_vacc == 0) {
        return;
    }

    if (strategie == HASARD) {
        /* On mélange la liste des élèves, puis on prend les n_vacc premiers */
        int *liste = reserver(n_eleves * sizeof(int));
        for (int k = 0; k < n_eleves; k++) {
            liste[k] = k;
        }
        for (int k = 0; k < n_vacc; k++) {
            int j = k + (int)(alea() * (n_eleves - k));
            int temp = liste[k];
            liste[k] = liste[j];
            liste[j] = temp;
            etat[liste[k]] = VACCINE;
        }
        free(liste);
    } else if (strategie == CONNECTES) {
        /* On vaccine les élèves qui ont le plus de voisins */
        for (int v = 0; v < n_vacc; v++) {
            int meilleur = -1;
            for (int k = 0; k < n_eleves; k++) {
                if (etat[k] == VACCINE) {
                    continue;
                }
                if (meilleur < 0 || debut[k + 1] - debut[k] >
                                        debut[meilleur + 1] - debut[meilleur]) {
                    meilleur = k;
                }
            }
            etat[meilleur] = VACCINE;
        }
    } else if (strategie == CONNAISSANCES) {
        /* On tire un élève au hasard, et on vaccine l'un de ses voisins */
        int fait = 0;
        int essais = 0;
        while (fait < n_vacc && essais < 1000 * n_vacc) {
            essais++;
            int a = (int)(alea() * n_eleves);
            int degre = debut[a + 1] - debut[a];
            if (degre == 0) {
                continue;
            }
            int b = voisin[debut[a] + (int)(alea() * degre)];
            if (etat[b] != VACCINE) {
                etat[b] = VACCINE;
                fait++;
            }
        }
    }
}

/* Simulation
 Un pas de temps se déroule en trois temps :
 1) Transmission: pour chaque lien entre un infecté et un sain, on tire au hasard si la maladie se transmet 
 2) Guérison: chaque infecté guérit avec la probabilité q 
 3) Mise à jour: les nouveaux infectés passent à l'état INFECTE
 Les nouveaux infectés sont notés à part (tableau "nouveau") pour que l'ordre des liens dans le fichier ne change pas le résultat
 Si "sortie" n'est pas NULL, on écrit l'évolution (temps, S, I, R)
 On renvoie la part d'élèves qui ont été infectés (patient zéro compris) et le plus grand nombre d'infectés en même temps (le pic)
*/
void simuler(int n_eleves, int n_contacts_cumules, int *eleve1, int *eleve2, double *probabilite_contact,
             double q, double pas_h, int *etat, int *nouveau, FILE *sortie,
             int strategie, double fraction, int *debut, int *voisin,
             int reseau, double beta, int n_contacts_temporels, long *temps_contacts,
             int *temporel_eleve1, int *temporel_eleve2, double periode_s,
             double *part_finale, int *pic) {
    for (int k = 0; k < n_eleves; k++) {
        etat[k] = SAIN;
        nouveau[k] = 0;
    }

    /* Vaccination avant le début de l'épidémie */
    vacciner(strategie, fraction, n_eleves, debut, voisin, etat);

    /* Le patient zéro est un élève non vacciné tiré au hasard */
    int zero;
    do {
        zero = (int)(alea() * n_eleves);
    } while (etat[zero] == VACCINE);
    etat[zero] = INFECTE;

    /* Réseau temporel : on fait tourner la semaine de données en boucle
     L'épidémie commence à un moment tiré au hasard dans la semaine
     "suivant" est le prochain contact à traiter et "tour" le nombre de semaines déjà écoulées */
    double debut_s = 0.0;
    int suivant = 0;
    long tour = 0;
    if (reseau == TEMPOREL) {
        debut_s = alea() * periode_s;
        while (suivant < n_contacts_temporels && temps_contacts[suivant] < debut_s) {
            suivant++;
        }
        if (suivant == n_contacts_temporels) {
            suivant = 0;
            tour = 1;
        }
    }

    *pic = 0;
    int n_sains = n_eleves;
    int n_vaccines = 0;
    int pas = 0;
    while (pas < PAS_MAX) {
        /* On compte les élèves dans chaque état */
        n_sains = 0;
        n_vaccines = 0;
        int n_infectes = 0;
        int n_retablis = 0;
        for (int k = 0; k < n_eleves; k++) {
            if (etat[k] == SAIN) {
                n_sains++;
            } else if (etat[k] == INFECTE) {
                n_infectes++;
            } else if (etat[k] == VACCINE) {
                n_vaccines++;
            } else {
                n_retablis++;
            }
        }
        if (sortie != NULL) {
            fprintf(sortie, "%.2f,%d,%d,%d\n", pas * pas_h, n_sains,
                    n_infectes, n_retablis);
        }
        if (n_infectes > *pic) {
            *pic = n_infectes;
        }
        if (n_infectes == 0) {
            break;  /* plus personne n'est contagieux : l'épidémie est finie */
        }

        /* 1) Transmissions */
        if (reseau == CUMULE) {
            for (int k = 0; k < n_contacts_cumules; k++) {
                int a = eleve1[k];
                int b = eleve2[k];
                /*Pour savoir si la maladie se transmet, on tire un nombre au hasard
                   entre 0 et 1 et on le compare à la probabilité du lien :
                   s'il est plus petit, la maladie se transmet*/
                if (etat[a] == INFECTE && etat[b] == SAIN) {
                    if (alea() < probabilite_contact[k]) {
                        nouveau[b] = 1;
                    }
                } else if (etat[b] == INFECTE && etat[a] == SAIN) {
                    if (alea() < probabilite_contact[k]) {
                        nouveau[a] = 1;
                    }
                }
            }
        } else {
            /* On traite les vrais contacts de 20 s de ce pas de temps */
            double fin_s = debut_s + (pas + 1) * pas_h * 3600.0;
            while (tour * periode_s + temps_contacts[suivant] < fin_s) {
                int a = temporel_eleve1[suivant];
                int b = temporel_eleve2[suivant];
                /*Même principe, mais pour un contact de 20 s la probabilité est beta*/
                if (etat[a] == INFECTE && etat[b] == SAIN) {
                    if (alea() < beta) {
                        nouveau[b] = 1;
                    }
                } else if (etat[b] == INFECTE && etat[a] == SAIN) {
                    if (alea() < beta) {
                        nouveau[a] = 1;
                    }
                }
                suivant++;
                if (suivant == n_contacts_temporels) {
                    suivant = 0;
                    tour++;
                }
            }
        }

        /* 2) Guérisons: chaque infecté guérit avec la probabilité q
           Comme pour la transmission, on tire un nombre au hasard, s'il est plus petit que q, il passe à RETABLI */
        for (int k = 0; k < n_eleves; k++) {
            if (etat[k] == INFECTE && alea() < q) {
                etat[k] = RETABLI;
            }
        }

        /* 3) Mise à jour */
        for (int k = 0; k < n_eleves; k++) {
            if (nouveau[k] == 1) {
                etat[k] = INFECTE;
                nouveau[k] = 0;
            }
        }
        pas++;
    }
    if (pas == PAS_MAX) {
        printf("Attention : simulation arretee apres %d pas\n", PAS_MAX);
    }
    /* Part de tous les élèves qui ont été infectés (les vaccinés ne comptent pas) */
    *part_finale = (double)(n_eleves - n_sains - n_vaccines) / n_eleves;
}

/* Fonction mesurer R0 
 R0 = nombre moyen d'élèves contaminés directement par un seul infecté placé dans une population entièrement saine, pendant toute sa durée d'infection
 On répète avec un patient zéro tiré au hasard */
double mesurer_r0(int n_essais, int n_eleves, int n_contacts_cumules, int *eleve1,
                  int *eleve2, double *probabilite_contact, double q) {
    int *deja = reserver(n_eleves * sizeof(int));
    long total = 0;
    for (int essai = 0; essai < n_essais; essai++) {
        for (int k = 0; k < n_eleves; k++) {
            deja[k] = 0;
        }
        int zero = (int)(alea() * n_eleves);
        int pas = 0;
        while (pas < PAS_MAX) {
            /* Le patient zéro peut contaminer chacun de ses voisins */
            for (int k = 0; k < n_contacts_cumules; k++) {
                int autre = -1;
                if (eleve1[k] == zero) {
                    autre = eleve2[k];
                } else if (eleve2[k] == zero) {
                    autre = eleve1[k];
                }
                if (autre >= 0 && deja[autre] == 0 && alea() < probabilite_contact[k]) {
                    deja[autre] = 1;
                    total++;
                }
            }
            /* Après il guérit avec la probabilité q */
            if (alea() < q) {
                break;
            }
            pas++;
        }
    }
    free(deja);
    return (double)total / n_essais;
}

int main(int argc, char *argv[]) {
    /* Valeurs par défaut des paramètres (modifiables en ligne de commande) */
    const char *dossier = DOSSIER_PAR_DEFAUT;
    double beta = 0.0015;
    double duree_jours = 4.0;
    double pas_h = 1.0;
    int graine = 1;
    int repetitions = 1;
    int strategie = AUCUNE;
    double fraction = 0.0;
    int reseau = CUMULE;
    int essais_r0 = 0;   /* si > 0 : on mesure R0 au lieu de simuler */

    /*Lecture des options tapées dans la commande*/
    for (int k = 1; k < argc; k += 2) {
        /*Si il y a une option sans valeur, on renvoie une erreur*/
        if (k + 1 >= argc) {
            printf("Erreur : il manque une valeur apres %s\n", argv[k]);
            return 1;
        }
        if (strcmp(argv[k], "--beta") == 0) {
            beta = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--duree") == 0) {
            duree_jours = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--pas") == 0) {
            pas_h = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--graine") == 0) {
            graine = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--repetitions") == 0) {
            repetitions = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--strategie") == 0) {
            if (strcmp(argv[k + 1], "aucune") == 0) {
                strategie = AUCUNE;
            } else if (strcmp(argv[k + 1], "hasard") == 0) {
                strategie = HASARD;
            } else if (strcmp(argv[k + 1], "connectes") == 0) {
                strategie = CONNECTES;
            } else if (strcmp(argv[k + 1], "connaissances") == 0) {
                strategie = CONNAISSANCES;
            } else {
                printf("Erreur : strategie inconnue %s\n", argv[k + 1]);
                return 1;
            }
        } else if (strcmp(argv[k], "--reseau") == 0) {
            if (strcmp(argv[k + 1], "cumule") == 0) {
                reseau = CUMULE;
            } else if (strcmp(argv[k + 1], "temporel") == 0) {
                reseau = TEMPOREL;
            } else {
                printf("Erreur : reseau inconnu %s\n", argv[k + 1]);
                return 1;
            }
        } else if (strcmp(argv[k], "--fraction") == 0) {
            fraction = atof(argv[k + 1]);
        } else if (strcmp(argv[k], "--r0") == 0) {
            essais_r0 = atoi(argv[k + 1]);
        } else if (strcmp(argv[k], "--dossier") == 0) {
            dossier = argv[k + 1];
        } else {
            /*Si on met une option inconnue, on renvoit une erreur*/
            printf("Erreur : option inconnue %s\n", argv[k]);
            return 1;
        }
    }
    /*Si valeurs sont pas valide on renvoie une erreur*/
    if (beta < 0 || beta > 1 || duree_jours <= 0 || pas_h <= 0 || repetitions < 1 ||
        fraction < 0 || fraction > 0.9) {
        printf("Erreur : valeur de parametre invalide\n");
        return 1;
    }

    /* 1. On compte les lignes pour savoir quelle taille donner aux tableaux */
    int n_eleves   = compter_lignes(dossier, "eleves.txt");
    int n_contacts_cumules    = compter_lignes(dossier, "contacts_cumules.txt");
    int n_contacts_temporels = compter_lignes(dossier, "contacts_temporels.txt");

    /* 2. On réserve la mémoire */
    int *classe      = reserver(n_eleves * sizeof(int));
    int *cumule_eleve1 = reserver(n_contacts_cumules * sizeof(int));
    int *cumule_eleve2 = reserver(n_contacts_cumules * sizeof(int));
    int *nombre_contacts_cumules     = reserver(n_contacts_cumules * sizeof(int));
    double *probabilite_contact   = reserver(n_contacts_cumules * sizeof(double));
    long *temps_contacts    = reserver(n_contacts_temporels * sizeof(long));
    int *temporel_eleve1    = reserver(n_contacts_temporels * sizeof(int));
    int *temporel_eleve2    = reserver(n_contacts_temporels * sizeof(int));
    int *etat        = reserver(n_eleves * sizeof(int));
    int *nouveau     = reserver(n_eleves * sizeof(int));
    int *debut       = reserver((n_eleves + 1) * sizeof(int));
    int *voisin      = reserver(2 * n_contacts_cumules * sizeof(int));

    /* 3. On lit les fichiers */
    lire_eleves(dossier, n_eleves, classe);
    lire_contacts_cumules(dossier, n_contacts_cumules, cumule_eleve1, cumule_eleve2, nombre_contacts_cumules);
    lire_contacts_temporels(dossier, n_contacts_temporels, temps_contacts, temporel_eleve1, temporel_eleve2);

    /* 4. Vérification de la lecture */
    int n_classes = 0;
    for (int k = 0; k < n_eleves; k++) {
        if (classe[k] + 1 > n_classes) {
            n_classes = classe[k] + 1;
        }
    }
    long somme = 0;
    for (int k = 0; k < n_contacts_cumules; k++) {
        somme = somme + nombre_contacts_cumules[k];
    }
    double duree_totale_h = temps_contacts[n_contacts_temporels - 1] / 3600.0;
    printf("Eleves : %d | Classes : %d | Liens : %d | Contacts : %d\n",
           n_eleves, n_classes, n_contacts_cumules, n_contacts_temporels);
    printf("Somme des contacts cumules : %ld | Duree des donnees : %.1f h\n",
           somme, duree_totale_h);

    construire_voisins(n_eleves, n_contacts_cumules, cumule_eleve1, cumule_eleve2, debut, voisin);

    /* 5. Probabilités du modèle
     Un lien qui a eu n contacts pendant la durée totale T reçoit en moyenne n * pas / T contacts par pas
     Chacun transmet avec la probabilité beta, donc : p = 1 - (1 - beta)^(n * pas / T) 
     Un infecté guérit avec la probabilité q = 1 - exp(-pas / durée) */
    for (int k = 0; k < n_contacts_cumules; k++) {
        probabilite_contact[k] = 1.0 - pow(1.0 - beta, nombre_contacts_cumules[k] * pas_h / duree_totale_h);
    }
    double q = 1.0 - exp(-pas_h / (duree_jours * 24.0));

    /* 6. Si l'option --r0 est donnée : on mesure R0 et on s'arrête */
    init_alea((unsigned long long)graine);
    if (essais_r0 > 0) {
        double r0 = mesurer_r0(essais_r0, n_eleves, n_contacts_cumules, cumule_eleve1,
                               cumule_eleve2, probabilite_contact, q);
        printf("R0 mesure sur %d essais : %.3f (beta = %g, duree = %g j)\n",
               essais_r0, r0, beta, duree_jours);
        return 0;
    }

    /* 7. Les simulations */
    /*les résultats vont dans le fichier du réseau cumulé sauf si on simule le temporel, ils vont dans le reseau temporel*/
    const char *nom_courbe = "sir_cumule.csv";
    const char *nom_resume = "resume_cumule.csv";
    if (reseau == TEMPOREL) {
        nom_courbe = "sir_temporel.csv";
        nom_resume = "resume_temporel.csv";
    }
    /*on ouvre les deux fichiers et on écrit la ligne de titre*/
    FILE *courbe = ouvrir(dossier, nom_courbe, "w");
    fprintf(courbe, "temps_h,S,I,R\n");
    FILE *resume = ouvrir(dossier, nom_resume, "w");
    fprintf(resume, "simulation,part_finale,pic\n");

    /* Un cycle complet des données dure un peu plus que le dernier contact */
    double periode_s = temps_contacts[n_contacts_temporels - 1] + 20.0;
    /*Totaux pour calculer les moyennes*/
    double somme_part = 0.0;
    double somme_part_carre = 0.0;   /* pour l'écart-type */
    double somme_pic = 0.0;
    int n_epidemies = 0;
    double somme_part_epidemies = 0.0;

    /*On lance "repetitions" simulations. La graine n'est fixée qu'une fois,
       avant la boucle : chaque simulation continue donc la même suite de
       nombres aléatoires et donne un résultat différent des autres.*/
    for (int r = 0; r < repetitions; r++) {
        double part_finale;
        int pic;
        /* On enregistre la courbe complète seulement pour la première */
        FILE *sortie = NULL;
        if (r == 0) {
            sortie = courbe;
        }
        simuler(n_eleves, n_contacts_cumules, cumule_eleve1, cumule_eleve2, probabilite_contact, q, pas_h,
                etat, nouveau, sortie, strategie, fraction, debut, voisin,
                reseau, beta, n_contacts_temporels, temps_contacts, temporel_eleve1, temporel_eleve2,
                periode_s, &part_finale, &pic);
        /*On met à jour les totaux*/
        fprintf(resume, "%d,%.5f,%d\n", r, part_finale, pic);
        somme_part = somme_part + part_finale;
        somme_part_carre = somme_part_carre + part_finale * part_finale;
        somme_pic = somme_pic + pic;
        if (part_finale >= SEUIL_EPIDEMIE) {
            n_epidemies++;
            somme_part_epidemies = somme_part_epidemies + part_finale;
        }
    }
    fclose(courbe);
    fclose(resume);
    /*Affichage des paramètre utilisés et des moyennes*/
    printf("Parametres : beta = %g | duree = %g j | pas = %g h | graine = %d | "
           "reseau = %s\n", beta, duree_jours, pas_h, graine,
           reseau == CUMULE ? "cumule" : "temporel");
    printf("Vaccination : strategie = %d (0 aucune, 1 hasard, 2 connectes, "
           "3 connaissances) | fraction = %g\n", strategie, fraction);
    printf("Moyenne sur %d simulation(s) : part finale = %.3f | pic = %.1f\n",
           repetitions, somme_part / repetitions, somme_pic / repetitions);

    /* Ecart-type de la part finale entre les simulations et erreur standard de la
       moyenne = écart-type / racine(nombre de simulations) : elle mesure l'incertitude
       de la moyenne due au hasard
    Avec une seule simulation, on met 0. */
    double moyenne = somme_part / repetitions;
    double variance = 0.0;
    if (repetitions > 1) {
        variance = (somme_part_carre - repetitions * moyenne * moyenne) / (repetitions - 1);
    }
    if (variance < 0.0) {
        variance = 0.0;   /* petite erreur d'arrondi possible */
    }
    double ecart_type = sqrt(variance);
    printf("Ecart-type de la part finale : %.4f | erreur standard de la moyenne : %.5f\n",
           ecart_type, ecart_type / sqrt((double)repetitions)); 

    /*Moyenne sur les épidémie qui ont démarré*/
    if (n_epidemies > 0) {
        printf("Epidemies (>= %.0f%% infectes) : %d sur %d | part moyenne "
               "quand l'epidemie demarre = %.3f\n", SEUIL_EPIDEMIE * 100,
               n_epidemies, repetitions, somme_part_epidemies / n_epidemies);
    } else {
        printf("Epidemies (>= %.0f%% infectes) : 0 sur %d\n",
               SEUIL_EPIDEMIE * 100, repetitions);
    }

    /* 8. On libère la mémoire */
    free(classe);
    free(cumule_eleve1);
    free(cumule_eleve2);
    free(nombre_contacts_cumules);
    free(probabilite_contact);
    free(temps_contacts);
    free(temporel_eleve1);
    free(temporel_eleve2);
    free(etat);
    free(nouveau);
    free(debut);
    free(voisin);
    return 0;
}