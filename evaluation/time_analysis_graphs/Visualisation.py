#Visualisation semantic-realtions-analytics

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv

#enter file from performance-eval here to make a chart
filename_temp = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/R5_50repeats.txt"
filename = "/common/homes/students/helmond2/repos/semantic-object-relations/SemanticObjectRelations/build/bin/errors.txt"
filename = filename_temp

with open(filename) as csv_file:
    reader = csv.reader(csv_file, delimiter=',')
    header_row = next(reader)
print("INFORMATION:")
print(header_row)


data = pd.read_csv(filename,skiprows=[0])



#evaluate = data["sum of errors"] * data["time"]
time = data["time"]
errors = data["sum of errors"]
std = data["sum of variances(std)"]


plt.figure(figsize=(8, 8))
plt.plot(data["iterations"], errors, "or")
plt.plot(data["iterations"], errors)
plt.fill_between(data["iterations"], errors - std, errors + std, color='gray', alpha=0.2)

plt.xlabel('number of Iterations')
plt.ylabel('Error of the predicted model')

plt.show()

