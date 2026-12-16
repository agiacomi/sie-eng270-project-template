"""Figures des résultats : comparaison des stratégies de vaccination entre réseau cumulé et temporel.

Lit results/experiments.csv (produit par run_experiments.py) et enregistre dans results/ :
fig_strategies.png : part finale d'infectés selon la fraction vaccinée(une colonne par réseau, une ligne par maladie)
fig_difference.png : différence temporel - cumulé
fig_epidemies.png : part des simulations où l'épidémie démarre (maladie moyenne)
"""
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

ENTREE = "results/experiments.csv"
COULEURS = {"hasard": "tab:blue", "connectes": "tab:red",
            "connaissances": "tab:green"}
NOMS = {"hasard": "Au hasard", "connectes": "Plus connectés",
        "connaissances": "Connaissances"}
MALADIES = ["faible", "moyenne", "forte"]
RESEAUX = ["cumule", "temporel"]


def courbe(donnees, maladie, reseau, strategie, colonne):
    """Valeurs de la colonne en fonction de la fraction (avec le point 0)."""
    d = donnees[(donnees.maladie == maladie) & (donnees.reseau == reseau)]
    zero = d[d.strategie == "aucune"]
    d = d[d.strategie == strategie]
    d = pd.concat([zero, d]).sort_values("fraction")
    return d.fraction * 100, d[colonne]

def erreur_courbe(donnees, maladie, reseau, strategie):
    """Erreur standard de la moyenne (en %) de la courbe, dans le même ordre que courbe()."""
    _, e = courbe(donnees, maladie, reseau, strategie, "erreur_part")
    return e * 100

def main():
    try:
        donnees = pd.read_csv(ENTREE)
    except FileNotFoundError:
        sys.exit("Erreur : %s introuvable. Lancer d'abord run_experiments.py"
                 % ENTREE)

    # Figure 1 : part finale d'infectés
    fig, axes = plt.subplots(3, 2, figsize=(9, 10), sharex=True, sharey=True)
    for i, maladie in enumerate(MALADIES):
        for j, reseau in enumerate(RESEAUX):
            ax = axes[i][j]
            for strategie in COULEURS:
                x, y = courbe(donnees, maladie, reseau, strategie,
                              "part_moyenne")
                ax.plot(x, y * 100, marker="o", ms=3, label=NOMS[strategie],
                        color=COULEURS[strategie])
            ax.set_title("Maladie %s - réseau %s" % (maladie, reseau),
                         fontsize=10)
            ax.grid(alpha=0.3)
            if j == 0:
                ax.set_ylabel("Élèves infectés (%)")
            if i == 2:
                ax.set_xlabel("Élèves vaccinés (%)")
    axes[0][0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_strategies.png", dpi=150)

    # Figure 2 : différence temporel - cumulé
    fig, axes = plt.subplots(1, 3, figsize=(12, 4), sharey=True)
    for i, maladie in enumerate(MALADIES):
        ax = axes[i]
        for strategie in COULEURS:
            x, y_cum = courbe(donnees, maladie, "cumule", strategie,
                              "part_moyenne")
            x, y_tem = courbe(donnees, maladie, "temporel", strategie,
                              "part_moyenne")
                        # Erreur de la différence : racine de la somme des carrés des deux erreurs.
            # Intervalle à 95 % : plus ou moins 1.96 fois cette erreur.
            e_cum = erreur_courbe(donnees, maladie, "cumule", strategie)
            e_tem = erreur_courbe(donnees, maladie, "temporel", strategie)
            erreur = 1.96 * (e_cum.values ** 2 + e_tem.values ** 2) ** 0.5
            ax.errorbar(x, (y_tem.values - y_cum.values) * 100, yerr=erreur,
                        marker="o", ms=3, capsize=2, linewidth=1,
                        label=NOMS[strategie], color=COULEURS[strategie])
        ax.axhline(0, color="black", lw=0.8)
        ax.set_title("Maladie %s" % maladie, fontsize=10)
        ax.set_xlabel("Élèves vaccinés (%)")
        ax.grid(alpha=0.3)
    axes[0].set_ylabel("Temporel - cumulé (points de %)")
    axes[0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_difference.png", dpi=150)

    # Figure 3 : part des simulations où l'épidémie démarre (maladie moyenne)
    fig, axes = plt.subplots(1, 2, figsize=(9, 4), sharey=True)
    for j, reseau in enumerate(RESEAUX):
        ax = axes[j]
        for strategie in COULEURS:
            x, y = courbe(donnees, "moyenne", reseau, strategie, "n_epidemies")
            _, n = courbe(donnees, "moyenne", reseau, strategie, "repetitions")
            ax.plot(x, y / n * 100, marker="o", ms=3, label=NOMS[strategie],
                    color=COULEURS[strategie])
        ax.set_title("Réseau %s (maladie moyenne)" % reseau, fontsize=10)
        ax.set_xlabel("Élèves vaccinés (%)")
        ax.grid(alpha=0.3)
    axes[0].set_ylabel("Simulations avec épidémie (%)")
    axes[0].legend()
    fig.tight_layout()
    fig.savefig("results/fig_epidemies.png", dpi=150)
    print("Figures ecrites dans results/")


if __name__ == "__main__":
    main()