
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
import csv
import glob

from mpl_toolkits.mplot3d import Axes3D



#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
#path = 'C:/Users/jonih/OneDrive/Documents/Arbeit/H2T/semantic-object-relations/evaluation/time_analysis_data/*.txt'


for fname in glob.glob(path):
    filenames.append(fname)

print("There are ", len(filenames), "files to read")   

for this_filename in filenames:
    #open the file to get the information of the first line
    #with open(this_filename) as csv_file:
    #    reader = csv.reader(csv_file, delimiter=',')
    #    header_row = next(reader)
        #print("INFORMATION:")
        #print(header_row)
    
    

    #open the file to get the data
    try:
        data_one = pd.read_csv(this_filename,skiprows= [0])
        
        #include a row with the number of objects
        number_of_objects = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects

        
        
        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all,sort=False)

#result.loc[result["sum of errors"]< 1*quantiles+mean]
get_dataline = result.loc[result["points of cloud"]==87033]
print(get_dataline.head())
'''
mean = result["sum of errors"].mean()
quantiles = result["sum of errors"].quantile(0.95)
result = result.loc[result["sum of errors"]< 1*quantiles+mean]

fig, ax = plt.subplots(figsize=(10, 10))

fig = plt.figure()
ax = fig.add_subplot(111, projection='3d')
ax.scatter(result["points of cloud"], result["iterations"], result["sum of errors"])
ax.set_xlabel('X points of cloud')
ax.set_ylabel('Y iterations')
ax.set_zlabel('Z sum of error')


plt.show()
'''
