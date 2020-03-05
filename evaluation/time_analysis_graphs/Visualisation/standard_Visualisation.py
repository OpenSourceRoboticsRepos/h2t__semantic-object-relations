#Visualisation of one file made by Performance-eval.cpp(Semantic-Object-Realations/applications/Performance-Eval)
#all the data created is collacted in evaluation/time_analysis_data

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv

#location of the file
filename = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/R5_v1.txt"
#if directly visualized from the build/bin Folder
#filename = "/common/homes/students/helmond2/repos/semantic-object-relations/SemanticObjectRelations/build/bin/errors_extern1.txt"

#show the needed time of each iteration
showtime = True
#show the average error for each object 
showerror = True
#show average variance
showvariance = True
leafsizes_to_plot = [1,4,8,10]

#set the y-Axis to a constant value to avoid errors seeming high with a different scale
active_yScale = True
set_ylimit_up = 500
set_ylimit_down = 0

#open the file to get the 
information of the first line
with open(filename) as csv_file:
    reader = csv.reader(csv_file, delimiter=',')
    header_row = next(reader)
    print("INFORMATION:")
    print(header_row)
    next(reader)
    
    activate_downsample_plots = True
    if(next(reader)[0] == "0"):
        activate_downsample_plots = False


#open the file to get the data
try:
    data = pd.read_csv(filename,skiprows=[0])
except:
    print("Could not read file. (e.g due to downsampling)")


if(activate_downsample_plots==False):

    #get number of objects
    number_of_objects = int((data.shape[1]-6) / 2)
    print(number_of_objects)

    #extract the features of the data
    #evaluate = data["sum of errors"] * data["time"]
    time = data["time"]
    errors = data["sum of errors"]/number_of_objects
    std = data["sum of variances(std)"]/number_of_objects

    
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
    

    #leafsize_data is a list of dataframes 
    for leafsize_to_plot in leafsize_data:

        number_of_objects = int((data.shape[1]-6) / 2)
        time = leafsize_to_plot["time"]
        errors = leafsize_to_plot["sum of errors"]/number_of_objects
        std = leafsize_to_plot["sum of variances(std)"]/number_of_objects

        if (showerror):
            #create label to include into legend
            label_temp = "points in pointcloud: " + str(int(leafsize_to_plot.iloc[0][1]))
            #plot error
            axes = ax.plot(leafsize_to_plot["iterations"], errors, label = label_temp)
            ax.set_ylabel('Error of the predicted model')
            if(active_different_yScale == True):
                ax.set_ylim(ymin=set_ylimit_down, ymax=set_ylimit_up)
            ax.legend()
        #get color to plot the time in the same color as the corresponding error line
        color = axes[0].get_color()

        if(showvariance):
            ax.fill_between(leafsize_to_plot["iterations"], errors - std, errors + std, color=(color), alpha=0.2)
            ax.set_ylabel('Error of the predicted model')

        if(showtime):
            if 'ax2' in locals():
                None
            else:
                ax2 = ax.twinx()
            ax2.plot(leafsize_to_plot["iterations"], time, color=color,linestyle='dashed',label = "time for pointcloud: " + str(int(leafsize_to_plot.iloc[0][1])))
            ax2.set_ylabel('time in ms')
            lines2, labels2 = ax2.get_legend_handles_labels()
            ax2.legend(lines2,labels2, loc=0)
            

plt.show()