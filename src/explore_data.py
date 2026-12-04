#ancien script qui lit le fichier des data compréssé et indique nbr de contact (lignes) et collonnes, check erreur 
#import pandas as pd

#contacts = pd.read_csv(
    #"data/HighSchool2013_proximity_net.csv.gz",
    #sep=" ",
    #header=None,
#)

#print("Dimensions (lignes, colonnes) :", contacts.shape)
#print(contacts.head(10))

#nouveau script plus complet
import numpy as np
import pandas as pd

# Lecture des contacts (une ligne = un contact de 20 secondes)
contacts = pd.read_csv(
    "data/HighSchool2013_proximity_net.csv.gz",
    sep=" ",
    header=None,
    names=["t", "i", "j", "class_i", "class_j"],
)

# Lecture des métadonnées (identifiant, classe, sexe)
metadata = pd.read_csv(
    "data/metadata_2013.txt",
    sep="\t",
    header=None,
    names=["id", "class", "sex"],
)

# Nombre d'élèves vus dans les contacts
students = pd.unique(contacts[["i", "j"]].values.ravel())
print("Élèves présents dans les contacts :", len(students))
print("Élèves dans le fichier de métadonnées :", len(metadata))

# Durée de l'enregistrement
start = pd.to_datetime(contacts["t"].min(), unit="s", utc=True).tz_convert("Europe/Paris")
end = pd.to_datetime(contacts["t"].max(), unit="s", utc=True).tz_convert("Europe/Paris")
print("Début :", start)
print("Fin   :", end)
print("Durée totale (heures) :", (contacts["t"].max() - contacts["t"].min()) / 3600)

# Contacts
print("Nombre de lignes (contacts de 20 s) :", len(contacts))
print("Nombre d'instants différents :", contacts["t"].nunique())

# Paires différentes d'élèves ayant été en contact au moins une fois
a = np.minimum(contacts["i"], contacts["j"])
b = np.maximum(contacts["i"], contacts["j"])
pairs = pd.DataFrame({"a": a, "b": b}).drop_duplicates()
print("Paires différentes en contact (réseau cumulé) :", len(pairs))

# Classes
print(metadata["class"].value_counts())