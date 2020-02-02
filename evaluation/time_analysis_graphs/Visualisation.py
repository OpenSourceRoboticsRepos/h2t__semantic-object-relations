#Visualisation semantic-realtions-analytics

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.cm as cm
import csv

showtime = True
showerror = True
showvariance = True
showdifferent_downsamples = True
leafsizes_to_plot = [1,2]







#enter file from performance-eval here to make a chart
filename_temp = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/R3_downsampled.txt"
filename = "/common/homes/students/helmond2/repos/semantic-object-relations/SemanticObjectRelations/build/bin/errors_extern1.txt"
filename = filename_temp

#open the file to get the information of the first line
with open(filename) as csv_file:
    reader = csv.reader(csv_file, delimiter=',')
    header_row = next(reader)
    print("INFORMATION:")
    print(header_row)
    next(reader)
    
    activate_downsample_plots = True
    if(next(reader)[0] == "0" and showdifferent_downsamples == True):
        activate_downsample_plots = False


#open the file to get the data
data = pd.read_csv(filename,skiprows=[0])


if(activate_downsample_plots==False):

    #extract the features of the data
    #evaluate = data["sum of errors"] * data["time"]
    time = data["time"]
    errors = data["sum of errors"]
    std = data["sum of variances(std)"]


    #create plot
    fig, ax = plt.subplots(figsize=(10, 10))
    plt.xlabel('number of Iterations')


    if (showerror):
        #ax.plot(data["iterations"], errors, "or")
        axes = ax.plot(data["iterations"], errors)
        ax.set_ylabel('Error of the predicted model')
        ax.legend()

    if(showvariance):
        ax.fill_between(data["iterations"], errors - std, errors + std, color='gray', alpha=0.2)
        ax.set_ylabel('Error of the predicted model')

    if(showtime):
        ax2 = ax.twinx()
        ax2.plot(data["iterations"], time, color=axes[0].get_color(),linestyle='dashed')
        ax2.legend()
        ax2.set_ylabel('time in ms')
        


#PLOTTING DOWNSAMPLES
else:
    #fill arrays with different leafsize each
    
    #first check how many rows for each leafsize and safe the number in number_of_elements
    leafsize_old = data.iloc[0][0]
    number_of_elements = 0
    while(leafsize_old == data.iloc[number_of_elements][0]):
        number_of_elements = number_of_elements+1
    
    leafsize_data = []
    index_from = 0
    index_to = number_of_elements

    #second fill array with number_of_elements for each leafsize
    for leafsize in range(int(data.shape[0]/number_of_elements)):
        leafsize_data.append(data.iloc[index_from:index_to])
        index_from = index_from +number_of_elements
        index_to = index_to +number_of_elements


    #plot 
    fig, ax = plt.subplots(figsize=(12, 8))
    plt.xlabel('number of Iterations')

    try:
        leafsize_data = list( leafsize_data[i] for i in leafsizes_to_plot )
    except:
        print("a number of leafsizes does not exist, please change the Leafsizes_to_plot")
    

    for leafsize_to_plot in leafsize_data:
        time = leafsize_to_plot["time"]
        errors = leafsize_to_plot["sum of errors"]
        std = leafsize_to_plot["sum of variances(std)"]

        if (showerror):
            #ax.plot(data["iterations"], errors, "or")
            label_temp = "points in pointcloud: " + str(int(leafsize_to_plot.iloc[0][1]))
            axes = ax.plot(leafsize_to_plot["iterations"], errors, label = label_temp)
            ax.set_ylabel('Error of the predicted model')
            ax.legend()
        color = axes[0].get_color()

        if(showvariance):
            ax.fill_between(leafsize_to_plot["iterations"], errors - std, errors + std, color=(color), alpha=0.2)
            ax.set_ylabel('Error of the predicted model')

        if(showtime):
            if 'ax2' in locals():
                None
            else:
                ax2 = ax.twinx()
            ax2.plot(leafsize_to_plot["iterations"], time, color=color,linestyle='dashed')
            ax2.legend()
            ax2.set_ylabel('time in ms')

plt.show()