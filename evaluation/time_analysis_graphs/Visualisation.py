#Visualisation semantic-realtions-analytics

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv

showtime = True
showerror = True
showvariance = True
showdifferent_downsamples = True






#enter file from performance-eval here to make a chart
filename_temp = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/R5_40repeats.txt"
filename = "/common/homes/students/helmond2/repos/semantic-object-relations/SemanticObjectRelations/build/bin/errors.txt"
#filename = filename_temp

#open the file to get the information of the first line
with open(filename) as csv_file:
    reader = csv.reader(csv_file, delimiter=',')
    header_row = next(reader)
    print("INFORMATION:")
    print(header_row)
    next(reader)
    
    activate_downsample_plots = True
    if(next(reader)[0] == "0"):
        activate_downsample_plots = False
print(activate_downsample_plots)


#open the file to get the data
data = pd.read_csv(filename,skiprows=[0])


if(activate_downsample_plots==False):

    #extract the features of the data
    #evaluate = data["sum of errors"] * data["time"]
    time = data["time"]
    errors = data["sum of errors"]
    std = data["sum of variances(std)"]


    #create plot
    fig, ax = plt.subplots(figsize=(8, 8))
    plt.xlabel('number of Iterations')


    if (showerror):
        #ax.plot(data["iterations"], errors, "or")
        ax.plot(data["iterations"], errors)
        ax.set_ylabel('Error of the predicted model')
        ax.legend()

    if(showvariance):
        ax.fill_between(data["iterations"], errors - std, errors + std, color='gray', alpha=0.2)
        ax.set_ylabel('Error of the predicted model')

    if(showtime):
        ax2 = ax.twinx()
        ax2.plot(data["iterations"], time, color="tab:green")
        ax2.legend()
        ax2.set_ylabel('time in ms')
        #plt.plot(data["iterations"], time)


else:
    #fill arrays with different leafsize each
    
    #first check how many rows for each leafsize
    leafsize_old = data.iloc[0][0]
    number_of_elements = 0
    while(leafsize_old == data.iloc[number_of_elements][0]):
        number_of_elements = number_of_elements+1
    
    leafsize_data = []
    index_from = 0
    index_to = number_of_elements

    #second fill arrays with number_of_elements
    for leafsize in range(int(data.shape[0]/number_of_elements)):
        leafsize_data.append(data.iloc[index_from:index_to])
        index_from = index_from +number_of_elements
        index_to = index_to +number_of_elements

    print(leafsize_data[2])