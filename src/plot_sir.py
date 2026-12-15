"""Affiche les courbes S, I et R d'une simulation et la répartition des résultats des simulations.
Commande : python src/plot_sir.py [cumule|temporel]   (par défaut : cumule) , lancé le sir avant le plot_sir.py
"""
import sys

import matplotlib
matplotlib.use("Agg")  # Enregistre l'image sans ouvrir de fenêtre

import matplotlib.pyplot as plt
import pandas as pd

# Choix du réseau : cumule par défaut, ou temporel si on l'écrit après le nom du script
reseau = "cumule"
if len(sys.argv) > 1:
    reseau = sys.argv[1]
if reseau not in ("cumule", "temporel"):
    sys.exit("Erreur : le reseau doit etre 'cumule' ou 'temporel'")

# Lire les résultats des simulations
courbe = pd.read_csv(f"results/sir_{reseau}.csv")
resume = pd.read_csv(f"results/resume_{reseau}.csv")


# Créer une figure avec deux graphiques
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4))


# Gauche : évolution des élèves au cours du temps
jours = courbe["temps_h"] / 24

ax1.plot(jours, courbe["S"], label="Sains (S)")
ax1.plot(jours, courbe["I"], label="Infectés (I)")
ax1.plot(jours, courbe["R"], label="Rétablis (R)")

ax1.set_xlabel("Temps (jours)")
ax1.set_ylabel("Nombre d'élèves")
ax1.set_title(f"Une simulation (réseau {reseau})")
ax1.legend()


# Droite : répartition de la part finale d'élèves infectés
ax2.hist(resume["part_finale"], bins=20)

ax2.set_xlabel("Part d'élèves infectés à la fin")
ax2.set_ylabel("Nombre de simulations")
ax2.set_title(f"{len(resume)} simulation(s)")


# Enregistrer l'image
fig.tight_layout()
fig.savefig(f"results/sir_{reseau}.png", dpi=150)

print(f"Figure enregistrée : results/sir_{reseau}.png")