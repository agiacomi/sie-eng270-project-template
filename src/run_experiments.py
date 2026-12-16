"""Lance toutes les simulations C et range les résultats dans results/experiments.csv.

Pour chaque maladie, chaque réseau (cumulé, temporel), chaque stratégie de
vaccination et chaque fraction de vaccinés, on appelle le programme C
bin/sir (ou bin/sir.exe sous Windows) 

python src/run_experiments.py            # expériences complètes
python src/run_experiments.py --rapide   # test rapide (peu de simulations)
"""
import argparse
import csv
import os
import re
import subprocess
import sys
import time

# Les trois maladies : même durée d'infection (4 jours), beta différent
# calibration de beta à partir de R0 (test de plusieurs beta pour avoir le R0 voulu) avec "bin/sir --r0 2000" cf: docs/validation.md
MALADIES = {
    "faible": 0.0019,    # R0 ~ 1.36
    "moyenne": 0.0023,   # R0 ~ 1.51 (maladie de référence)
    "forte": 0.0030,     # R0 ~ 1.82
}
RESEAUX = ["cumule", "temporel"]
STRATEGIES = ["hasard", "connectes", "connaissances"]
FRACTIONS = [0.05, 0.10, 0.15, 0.20, 0.25, 0.30, 0.35, 0.40, 0.45, 0.50]

COLONNES = ["maladie", "beta", "reseau", "strategie", "fraction",
            "part_moyenne", "pic_moyen", "n_epidemies", "repetitions",
            "part_si_epidemie", "erreur_part"]

#les fonctions

#Cherche le programme C déjà compilé
def trouver_programme():
    for nom in ("bin/sir", "bin/sir.exe"): #sous Linux bin/sir et sous Windows bin/sir.exe
        if os.path.exists(nom):
            return nom
    sys.exit("Erreur : programme C introuvable. Compiler d'abord : make")

#Lance une série de simulations et renvoie les valeurs lues
def lancer(programme, beta, reseau, strategie, fraction, repetitions, graine):
    commande = [programme, "--beta", str(beta), "--reseau", reseau,
                "--strategie", strategie, "--fraction", str(fraction),
                "--repetitions", str(repetitions), "--graine", str(graine)]
    sortie = subprocess.run(commande, capture_output=True, text=True,
                            check=True).stdout
    m1 = re.search(r"part finale = ([0-9.]+) \| pic = ([0-9.]+)", sortie)
    m2 = re.search(r"Epidemies .*: (\d+) sur (\d+)", sortie)

    if m1 is None or m2 is None:
        sys.exit("Erreur : sortie du programme illisible :\n" + sortie)
    m3 = re.search(r"epidemie demarre = ([0-9.]+)", sortie)
    part_si_epidemie = float(m3.group(1)) if m3 else 0.0

    # Erreur standard de la moyenne (incertitude due au hasard), affichée par le C
    m4 = re.search(r"erreur standard de la moyenne : ([0-9.]+)", sortie)
    if m4 is None:
        sys.exit("Erreur : erreur standard introuvable dans la sortie du programme")
    erreur_part = float(m4.group(1))

    return (float(m1.group(1)), float(m1.group(2)), int(m2.group(1)),
            int(m2.group(2)), part_si_epidemie, erreur_part)




# Code principal
def main():
    # Options de la commande
    parseur = argparse.ArgumentParser()
    parseur.add_argument("--rapide", action="store_true",
                         help="test rapide : 100 simulations, 3 fractions")
    parseur.add_argument("--repetitions", type=int, default=1000)
    parseur.add_argument("--graine", type=int, default=1)
    parseur.add_argument("--sortie", default="results/experiments.csv")

    args = parseur.parse_args()
    # Lance le rapide si spécifié dans la commande
    repetitions = args.repetitions
    fractions = FRACTIONS
    if args.rapide:
        repetitions = 100
        fractions = [0.1, 0.3, 0.5]

    programme = trouver_programme()
    os.makedirs(os.path.dirname(args.sortie), exist_ok=True)

    # Liste de toutes les simulations à lancer
    # La fraction 0 (sans vaccin) ne dépend pas de la stratégie.
    lignes = []
    for maladie, beta in MALADIES.items():
        for reseau in RESEAUX:
            lignes.append((maladie, beta, reseau, "aucune", 0.0))
            for strategie in STRATEGIES:
                for fraction in fractions:
                    lignes.append((maladie, beta, reseau, strategie, fraction))
    # On lance les simulations et on écrit son résultat ds le fichier CSV
    debut = time.time()
    with open(args.sortie, "w", newline="") as f:
        ecrivain = csv.writer(f)
        ecrivain.writerow(COLONNES)

        for i, (maladie, beta, reseau, strategie, fraction) in enumerate(lignes):
            part, pic, n_epi, n_rep, part_epi, erreur = lancer(
                programme, beta, reseau, strategie, fraction, repetitions,
                args.graine)
            ecrivain.writerow([maladie, beta, reseau, strategie, fraction,
            part, pic, n_epi, n_rep, part_epi, erreur])

            f.flush()
            print("[%d/%d] %s | %s | %s | fraction %.2f -> part finale %.3f"
                  % (i + 1, len(lignes), maladie, reseau, strategie, fraction,
                     part), flush=True)
    print("Termine en %.0f s. Resultats : %s" % (time.time() - debut, args.sortie))


if __name__ == "__main__":
    main()