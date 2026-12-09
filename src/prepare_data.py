"""Prépare les données SocioPatterns pour le programme C.

Entrées  : data/HighSchool2013_proximity_net.csv.gz, data/metadata_2013.txt
Sorties  : results/nodes.txt, results/classes.txt,
           results/contacts_temporal.txt, results/edges_aggregated.txt
"""
from pathlib import Path

import pandas as pd

DATA = Path("data")
OUT = Path("results")
OUT.mkdir(exist_ok=True)

contacts = pd.read_csv(
    DATA / "HighSchool2013_proximity_net.csv.gz",
    sep=" ", header=None, names=["t", "i", "j", "class_i", "class_j"],
)
metadata = pd.read_csv(
    DATA / "metadata_2013.txt",
    sep="\t", header=None, names=["id", "class", "sex"],
)

# Élèves ayant au moins un contact, numérotés de 0 à N-1
ids = sorted(pd.unique(contacts[["i", "j"]].values.ravel()))
index = {student: k for k, student in enumerate(ids)}

# Classes numérotées de 0 à C-1
student_class = metadata.set_index("id")["class"]
class_names = sorted(student_class.loc[ids].unique())
class_index = {name: k for k, name in enumerate(class_names)}

# nodes.txt : indice, identifiant d'origine, indice de classe
nodes = pd.DataFrame({
    "index": range(len(ids)),
    "id": ids,
    "class": [class_index[student_class[s]] for s in ids],
})
nodes.to_csv(OUT / "nodes.txt", sep=" ", index=False, header=False)

# classes.txt : indice de classe, nom de classe
with open(OUT / "classes.txt", "w") as f:
    for name, k in class_index.items():
        f.write(f"{k} {name}\n")

# Réseau temporel : temps relatif (s), élève i, élève j, trié par temps
contacts = contacts.sort_values("t")
temporal = pd.DataFrame({
    "t": contacts["t"] - contacts["t"].min(),
    "i": contacts["i"].map(index),
    "j": contacts["j"].map(index),
})
temporal.to_csv(OUT / "contacts_temporal.txt", sep=" ", index=False, header=False)

# Réseau cumulé : paires (i < j) et nombre de contacts de 20 s
low = temporal[["i", "j"]].min(axis=1)
high = temporal[["i", "j"]].max(axis=1)
edges = (
    pd.DataFrame({"i": low, "j": high})
    .value_counts()
    .reset_index(name="n_contacts")
    .sort_values(["i", "j"])
)
edges.to_csv(OUT / "edges_aggregated.txt", sep=" ", index=False, header=False)

print("Élèves :", len(ids), "| Classes :", len(class_names))
print("Contacts temporels :", len(temporal), "| Liens cumulés :", len(edges))