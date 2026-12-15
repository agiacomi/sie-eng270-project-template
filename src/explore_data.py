# Lecture des données importées de Sociopattern

import numpy as np
import pandas as pd


# Lecture du fichier contenant les contact entre élèves
# une ligne = un contact de 20 secondes, en colonne : t= moment du contact(sec), i et j les deux élèves en contact
contacts = pd.read_csv(
    "data/HighSchool2013_proximity_net.csv.gz",
    sep=" ",
    header=None,
    names=["t", "i", "j", "class_i", "class_j"]
)


# Lecture du fichier contenant les infos(identifiant, classe, sexe de chaque élève) sur les élèves
infos = pd.read_csv(
    "data/metadata_2013.txt",
    sep="\t",
    header=None,
    names=["id", "class", "sex"]
)

# Nombre d'élèves qui ont des contacts
eleves = pd.unique(contacts[["i", "j"]].values.ravel())

print("Nombre d'élèves présents dans les contacts :", len(eleves))
print("Nombre d'élèves dans les métadonnées :", len(infos))

# Date début et fin enregistrement
debut = pd.to_datetime(contacts["t"].min(), unit="s", utc=True)
debut = debut.tz_convert("Europe/Paris")

fin = pd.to_datetime(contacts["t"].max(), unit="s", utc=True)
fin = fin.tz_convert("Europe/Paris")

print("Début de l'enregistrement :", debut)
print("Fin de l'enregistrement :", fin)

# Calcul de la durée totale en heure
duree = (contacts["t"].max() - contacts["t"].min()) / 3600
print("Durée totale en heures :", duree)

# Informations sur les contacts
print("Nombre total de contacts :", len(contacts))
print("Nombre d'instants différents :", contacts["t"].nunique())


# Nombre de paires différentes d'élèves en contact, plus petit identifiant en premier
a = np.minimum(contacts["i"], contacts["j"])
b = np.maximum(contacts["i"], contacts["j"])

# On garde uniquement les paires différentes
paires = pd.DataFrame({"eleve1": a,"eleve2": b})
paires = paires.drop_duplicates()
print("Nombre de paires différentes d'élèves en contact :", len(paires))

# Nombre d'élèves dans chaque classe
print("Nombre d'élèves par classe :")
print(infos["class"].value_counts())

