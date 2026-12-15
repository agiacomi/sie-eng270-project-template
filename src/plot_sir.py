"""Trace la courbe S, I, R d'une simulation (results/sir_cumule.csv)
et la distribution des résultats sur les répétitions (results/resume_cumule.csv).
Résultat : results/sir_cumule.png
"""
import matplotlib
matplotlib.use("Agg")  # pas de fenêtre : on enregistre seulement l'image
import matplotlib.pyplot as plt
import pandas as pd

courbe = pd.read_csv("results/sir_cumule.csv")
resume = pd.read_csv("results/resume_cumule.csv")

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4))

# Gauche : évolution des sains, infectés et rétablis (première simulation)
jours = courbe["temps_h"] / 24
ax1.plot(jours, courbe["S"], label="Sains (S)")
ax1.plot(jours, courbe["I"], label="Infectés (I)")
ax1.plot(jours, courbe["R"], label="Rétablis (R)")
ax1.set_xlabel("Temps (jours)")
ax1.set_ylabel("Nombre d'élèves")
ax1.set_title("Une simulation")
ax1.legend()

# Droite : part finale d'infectés pour toutes les répétitions
ax2.hist(resume["part_finale"], bins=20)
ax2.set_xlabel("Part d'élèves infectés à la fin")
ax2.set_ylabel("Nombre de simulations")
ax2.set_title(f"{len(resume)} simulation(s)")

fig.tight_layout()
fig.savefig("results/sir_cumule.png", dpi=150)
print("Figure enregistrée : results/sir_cumule.png")