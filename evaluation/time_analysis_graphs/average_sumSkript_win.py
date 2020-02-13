#Visualisation of the needed time in contrast to the number of objects

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
import csv
import glob


from sklearn.model_selection import train_test_split
from sklearn.neighbors import KNeighborsRegressor
from pandas.plotting import scatter_matrix
from sklearn.linear_model import LogisticRegression
from sklearn import linear_model
from sklearn.metrics import mean_squared_error
#from sklearn.metrics import max_error
from sklearn.metrics import explained_variance_score
from sklearn import preprocessing
from sklearn.linear_model import ARDRegression
from sklearn.preprocessing import PolynomialFeatures
from sklearn.gaussian_process import GaussianProcessRegressor
from sklearn.gaussian_process.kernels import DotProduct, WhiteKernel



show_regression = True
show_time = True
show_points = True
show_time_all = False

train_knn = False
train_logistic = False
train_gpr = True
train_linear = False
poly_degree = 5
train_ARDRegression = False

show_scattermatrix = False




#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
path = 'C:/Users/jonih/OneDrive/Documents/Arbeit/H2T/semantic-object-relations/evaluation/time_analysis_data/*.txt'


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
        number_of_objects = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects

        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all,sort=False)

#Scaling
#result = (result-result.mean())/result.std()
#result=((result-result.min())/(result.max()-result.min()))*20
#print(result)
#

#result now contains all information from the time analysis

data_x = result[["points of cloud", "iterations", "number of objects"]]
data_y = result["time"]
data_all = result[["points of cloud", "iterations", "number of objects", "time"]]

x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=5, shuffle = True)


if(train_knn):
    
    neigh = KNeighborsRegressor(n_neighbors=2)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))
    #print("max Error: ", max_error(y_test, knn_predict))
    


if(train_gpr):
    
    kernel = DotProduct() + WhiteKernel()
    gpr = GaussianProcessRegressor(kernel=kernel,random_state=1).fit(x_train, y_train)
    logistic_predict = gpr.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",gpr.score(x_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))


if(train_linear):
    
    polynomial_features= PolynomialFeatures(degree=poly_degree)
    x_poly = polynomial_features.fit_transform(x_train)

    clf = linear_model.LinearRegression()
    clf.fit(x_poly, y_train)
    logistic_predict = clf.predict(x_poly)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",clf.score(x_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

if(train_ARDRegression):
    clf = ARDRegression(compute_score=True)
    clf.fit(x_train, y_train)
    logistic_predict = clf.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",clf.score(x_train, y_train))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))


if(train_logistic):
    
    clf = LogisticRegression(random_state=1).fit(x_train, y_train)
    logistic_predict = clf.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",clf.score(x_train, y_train))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))


#create plot
#plt.scatter(data_x["number of objects"], data_y)

#f, ax = plt.subplots(figsize=(10, 8))
#corr = data_corr.corr()
#sns.heatmap(corr, mask=np.zeros_like(corr, dtype=np.bool), cmap=sns.diverging_palette(220, 10, as_cmap=True),
#            square=True, ax=ax)

#fig, ax = plt.subplots(figsize=(10, 10))

#data_corr.hist()
if(show_scattermatrix):
    scatter_matrix(data_all)


plt.show()