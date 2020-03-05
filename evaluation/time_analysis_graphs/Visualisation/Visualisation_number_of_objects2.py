#Visualisation of the error occuring becasue of downsampling in contrast to the number of objects

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv
import glob

#the higher the Leafsize the more downsampling
#   with leafsizes only smaller than 2(less downsampling) there is almost no differece in the error
#   with leafsizes bigger 3(more downsampling) pointclouds with a lot of objects have a bigger error
show_leafsize_bigger = 0
show_leafsize_smaller = 3


#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
for fname in glob.glob(path):
    filenames.append(fname)
    
#filenames = ["/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/VP_downsampled.txt","/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/R8_downsampled.txt"]
for this_filename in filenames:
    #open the file to get the information of the first line
    with open(this_filename) as csv_file:
        reader = csv.reader(csv_file, delimiter=',')
        header_row = next(reader)
        #print("INFORMATION:")
        #print(header_row)
    
    

    data_one = pd.read_csv(this_filename,skiprows= [0])
    
    #get number of objects
    number_of_objects = int((data_one.shape[1]-6) / 2)
    data_one["number of objects"] = number_of_objects

    #get maximum iteration
    data_iteration = data_one.tail(1)
    maximum_iteration = (data_iteration["iterations"])

    #fill the data with all rows with maximum iteration
    data_one_iters = data_one.loc[data_one['iterations'].values >= maximum_iteration.values-5]
    data_all.append(data_one_iters)
    


data_all = pd.concat(data_all)

#excluding samples with really high error
mean = data_all["sum of errors"].mean()
std = data_all["sum of errors"].std()
quantiles = data_all["sum of errors"].quantile(0.95)
data_all = data_all.loc[data_all["sum of errors"]< 1*quantiles+mean]

data_all = data_all.loc[data_all['leafsize'] >= show_leafsize_bigger]
result = data_all.loc[data_all['leafsize'] <= show_leafsize_smaller]
print(result)
#result now contains all rows with the maximum iteration of the used files(other rows are not necesarry because we care about the error after some time)

#create plot
fig, ax = plt.subplots(figsize=(10, 10))
plt.xlabel('number of Objects')

#regression line
coef = np.polyfit(result["number of objects"], result["sum of errors"]/number_of_objects,1)
poly1d_fn = np.poly1d(coef) 

#plot
axes = ax.plot(result["number of objects"], result["sum of errors"]/number_of_objects, "or", result["number of objects"], poly1d_fn(result["number of objects"]), color = "b")
ax.set_ylabel('Error for different downsamples')
ax.legend(["Error for different downsamples"])

'''
coef2 = np.polyfit(result["number of objects"], points_of_clouds,1)
poly1d_fn2 = np.poly1d(coef2) 



#second axes for the number of points
ax2 = ax.twinx()
axes2 = ax2.plot(result["number of objects"], points_of_clouds, 'bs', result["number of objects"], poly1d_fn2(result["number of objects"]), color = "b")
ax2.set_ylabel('number of points in the cloud')
ax2.legend(["number of points of the cloud"], loc = 'upper left')

'''
plt.show()
