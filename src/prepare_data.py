"""Préparation des données pour le programme sir.c
Sortie : 4 fichiers (eleves.txt, classes.txt, contacts_temporels.txt, contacts_cumules.txt)"""

import pandas as pd
import os

# Création du dossier résultat si il n'existe pas
if not os.path.exists("results"):
    os.mkdir("results")


# Lecture des fichiers de données comme dans explore_data
contacts = pd.read_csv(
    "data/HighSchool2013_proximity_net.csv.gz",
    sep=" ",
    header=None,
    names=["t", "i", "j", "class_i", "class_j"]
)

infos = pd.read_csv(
    "data/metadata_2013.txt",
    sep="\t",
    header=None,
    names=["id", "class", "sex"]
)


# NUMEROTATION DES ELEVES

# Liste des élèves présents dans les contacts trié par ordre croissant
eleves = pd.unique(contacts[["i", "j"]].values.ravel())
eleves = sorted(eleves)

# Chaque élève prend le numéro de sa position (0 à 326)
index = {}

for k in range(len(eleves)):
    index[eleves[k]] = k


# NUMEROTATION DES CLASSES

# Récupération des classes de chaque élève, trie et on enleve les répétitions
classes = infos.set_index("id")["class"]

noms_classes = sorted(classes.loc[eleves].unique())

# On donne un numéro à chaque classe (0 à 9)
index_classe = {}

for k in range(len(noms_classes)):
    index_classe[noms_classes[k]] = k


# CREATION DU FICHIER eleves.txt
# Une ligne par élève avec 3 colonnes : nouveau numéro d'élève, identifinat d'origine, numéro de classe

eleves_fichier = pd.DataFrame({
    "index": range(len(eleves)),
    "id": eleves,
    "class": [index_classe[classes[eleve]] for eleve in eleves]
})

eleves_fichier.to_csv(
    "results/eleves.txt",
    sep=" ",
    index=False,
    header=False
)


# CREATION DU FICHIER classes.txt
# Une ligne par classe avec 2 colonnes : numéro de classe et nom de classe
# Prévu pour une éventuelle stratégie : fermeture de classe

f = open("results/classes.txt", "w")

for nom in noms_classes:
    f.write(str(index_classe[nom]) + " " + str(nom) + "\n")

f.close()


# CREATION DU FICHIER contacts_temporels.txt
# Réseau temporel : on a le moment de chaque contact

# On trie les contacts dans l'ordre chronologique
contacts = contacts.sort_values("t")

# On remet le temps à zéro en utilisant le premier contact comme origine
temps_debut = contacts["t"].min()

contacts_temporels = pd.DataFrame({
    "t": contacts["t"] - temps_debut,
    "i": contacts["i"].map(index),
    "j": contacts["j"].map(index)
})

contacts_temporels.to_csv(
    "results/contacts_temporels.txt",
    sep=" ",
    index=False,
    header=False
)


# CREATION DU FICHIER contacts_cumules.txt
# Réseau cumulé :on prend le nombre de contacts entre chaque paire d'élèves sans le moment du contact

# On reconnaît les mêmes paires : par exemple (0,3) et (3,0) deviennent (0,3)
a = contacts_temporels[["i", "j"]].min(axis=1)
b = contacts_temporels[["i", "j"]].max(axis=1)

contacts_cumules = pd.DataFrame({
    "i": a,
    "j": b
})

# On compte le nombre de contacts pour chaque paire et trie
contacts_cumules = contacts_cumules.groupby(["i", "j"]).size().reset_index(name="nombre_contacts")

contacts_cumules = contacts_cumules.sort_values(["i", "j"])

contacts_cumules.to_csv(
    "results/contacts_cumules.txt",
    sep=" ",
    index=False,
    header=False
)


# AFFICHAGE DES RESULTATS

print("Nombre d'élèves :", len(eleves))
print("Nombre de classes :", len(noms_classes))
print("Nombre de contacts temporels :", len(contacts_temporels))
print("Nombre de paires de contacts cumulés :", len(contacts_cumules))