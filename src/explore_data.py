"""Reading data imported from Sociopattern, http://www.sociopatterns.org/datasets/high-school-contact-and-friendship-networks/
title: "High school contact and friendship networks"
content: Contacts between high school students in Marseille, France in 2013
first set "data/HighSchool2013_proximity_net.csv.gz": contacts of students from 9 classes, measured over 5 days in December 2013
second set "data/metadata_2013.txt": information about the students
"""

import numpy as np
import pandas as pd

# Read the file containing contacts between students
# one row = a 20-second contact, columns: t = time of contact (sec), i and j the two students in contact
contacts = pd.read_csv(
    "data/HighSchool2013_proximity_net.csv.gz",
    sep=" ",
    header=None,
    names=["t", "i", "j", "class_i", "class_j"]
)

# Read the file containing information (identifier, class, sex of each student) about the students
infos = pd.read_csv(
    "data/metadata_2013.txt",
    sep="\t",
    header=None,
    names=["id", "class", "sex"]
)

# Number of students who have contacts
students = pd.unique(contacts[["i", "j"]].values.ravel())

# Recording start and end dates
start = pd.to_datetime(contacts["t"].min(), unit="s", utc=True)
start = start.tz_convert("Europe/Paris")
end = pd.to_datetime(contacts["t"].max(), unit="s", utc=True)
end = end.tz_convert("Europe/Paris")

# Compute total duration in hours
duration = (contacts["t"].max() - contacts["t"].min()) / 3600

# Number of distinct pairs of students in contact, smallest identifier first
a = np.minimum(contacts["i"], contacts["j"])
b = np.maximum(contacts["i"], contacts["j"])

# Keep only distinct pairs
pairs = pd.DataFrame({"student1": a, "student2": b})
pairs = pairs.drop_duplicates()

# Display
print("Number of students present in contacts:", len(students))
print("Number of students in metadata:", len(infos))
print("Recording start:", start)
print("Recording end:", end)
print("Total duration in hours:", duration)
print("Total number of contacts:", len(contacts))
print("Number of distinct timestamps:", contacts["t"].nunique())
print("Number of distinct pairs of students in contact:", len(pairs))
print("Number of students per class:")
print(infos["class"].value_counts())