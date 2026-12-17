"""Data preparation for the sir.c program
Output: 4 files (students.txt, classes.txt, temporal_contacts.txt, cumulative_contacts.txt)
"""

import pandas as pd
import os

# Create the results folder if it does not exist
if not os.path.exists("results"):
    os.mkdir("results")

# Read the data files as in src/explore_data.py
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


# Numbering of the students
students = pd.unique(contacts[["i", "j"]].values.ravel())
students = sorted(students)
# Each student gets the number of its position (0 to 326)
index = {}
for k in range(len(students)):
    index[students[k]] = k


# Numbering of the classes
classes = infos.set_index("id")["class"]
class_names = sorted(classes.loc[students].unique())
# Each class is given a number (0 to 9)
class_index = {}
for k in range(len(class_names)):
    class_index[class_names[k]] = k


# Creation of the students.txt file
# One line per student with 3 columns: new student number, original identifier, class number
students_file = pd.DataFrame({
    "index": range(len(students)),
    "id": students,
    "class": [class_index[classes[student]] for student in students]
})

students_file.to_csv(
    "results/students.txt",
    sep=" ",
    index=False,
    header=False
)


# Creation of the classes.txt file
# One line per class with 2 columns: class number and class name
# Designed for a possible strategy: class closure
f = open("results/classes.txt", "w")
for name in class_names:
    f.write(str(class_index[name]) + " " + str(name) + "\n")

f.close()


#Creation of the temporal_contacts.txt file
# Temporal network: we have the time of each contact
contacts = contacts.sort_values("t") # t gives the time in seconds of each contact
start_time = contacts["t"].min() # We reset the time to zero using the first contact as origin

temporal_contacts = pd.DataFrame({
    "t": contacts["t"] - start_time,
    "i": contacts["i"].map(index),
    "j": contacts["j"].map(index)
})

temporal_contacts.to_csv(
    "results/temporal_contacts.txt",
    sep=" ",
    index=False,
    header=False
)


# Creation of the cumulative_contacts.txt file
# Cumulative network: we take the number of contacts between each pair of students without the contact time

# We recognize the same pairs: for example (0,3) and (3,0) become (0,3)
a = temporal_contacts[["i", "j"]].min(axis=1)
b = temporal_contacts[["i", "j"]].max(axis=1)

cumulative_contacts = pd.DataFrame({
    "i": a,
    "j": b
})

# We count the number of contacts for each pair and sort
cumulative_contacts = cumulative_contacts.groupby(["i", "j"]).size().reset_index(name="number_of_contacts")

cumulative_contacts = cumulative_contacts.sort_values(["i", "j"])

cumulative_contacts.to_csv(
    "results/cumulative_contacts.txt",
    sep=" ",
    index=False,
    header=False
)


# Display
print("Number of students:", len(students))
print("Number of classes:", len(class_names))
print("Number of temporal contacts:", len(temporal_contacts))
print("Number of cumulative contact pairs:", len(cumulative_contacts))