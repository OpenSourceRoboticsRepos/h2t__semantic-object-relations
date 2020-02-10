#Visualisation of the needed time in contrast to the number of objects

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv
import glob

show_regression = True
show_time = True
show_points = True
show_time_all = False



#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
for fname in glob.glob(path):
    filenames.append(fname)
    

for this_filename in filenames:
    #open the file to get the information of the first line
    with open(this_filename) as csv_file:
        reader = csv.reader(csv_file, delimiter=',')
        header_row = next(reader)
        print("INFORMATION:")
        print(header_row)
    
    

    #open the file to get the data
    try:
        data_one = pd.read_csv(this_filename,skiprows= lambda x: x not in [1,2])
        number_of_objects = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects

        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all)

#result now contains all first rows of the used files(other rows are not necesarry because the time will just 
#                                                     raise proportional to the number of iterations)

#create plot
fig, ax = plt.subplots(figsize=(10, 10))
plt.xlabel('number of Objects')

#time of points is the average virtuasl time for calculating 1000 points
time_for_points = result["time"]/result["points of cloud"]*100000
time_all = result["time"]

#regression for time
if(show_time):
    coef = np.polyfit(result["number of objects"], time_for_points,1)
    poly1d_fn = np.poly1d(coef) 

    if(show_regression==True):
        axes = ax.plot(result["number of objects"], time_for_points, "or", result["number of objects"], poly1d_fn(result["number of objects"]), color = "r")
    else:
        axes = ax.plot(result["number of objects"], time_for_points, "or")
    if(show_time_all):
        coef = np.polyfit(result["number of objects"], time_all,1)
        poly1d_fn = np.poly1d(coef) 
        ax.plot(result["number of objects"],time_all, "or", result["number of objects"], poly1d_fn(result["number of objects"]), color = "g")
    ax.set_ylabel('Time needed for 100000 points of the cloud[ms]')
    ax.legend(["time needed for 100000 points[ms]"])


if(show_points):
    points_of_clouds = result["points of cloud"]
    #regression for points
    coef2 = np.polyfit(result["number of objects"], points_of_clouds,1)
    poly1d_fn2 = np.poly1d(coef2) 

    #second axes for the number of points
    ax2 = ax.twinx()
    if(show_regression == True):
        axes2 = ax2.plot(result["number of objects"], points_of_clouds, 'bs', result["number of objects"], poly1d_fn2(result["number of objects"]), color = "b")
    else:
        axes2 = ax2.plot(result["number of objects"], points_of_clouds, 'bs')
    ax2.set_ylabel('number of points in the cloud')
    ax2.legend(["number of points of the cloud"], loc = 'upper left')


plt.show()
    