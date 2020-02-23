#model to predict avg error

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

from mpl_toolkits.mplot3d import Axes3D

show_3Dplot = False
show_scattermatrix = False

train_knn = False #score 0.45, mean error 1900
k_neighboors = 8
train_logistic = False
train_gpr = False #score 0.11, mean error 2400
train_linear = True
poly_degree = 3 # degree = 3: score 0.26, mean error 2200
train_ARDRegression = False # score 0.12, mean error 2400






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
        #include the avg error
        data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
        
        
        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all,sort=False)

#include a column with classification of the error
print("0.01 quantile:", result["sum of errors"].quantile(0.01))
print("0.1 quantile:",result["sum of errors"].quantile(0.1))
print("0.2 quantile:",result["sum of errors"].quantile(0.2))


#delete outliers with too high error(to much downsampling)
mean = result["sum of errors"].mean()
std = result["sum of errors"].std()
quantiles = result["sum of errors"].quantile(0.95)
result = result.loc[result["sum of errors"]< 1*quantiles+mean]


if(show_3Dplot):
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    ax.scatter(result["points of cloud"], result["iterations"], result["sum of errors"])
    ax.set_xlabel('X points of cloud')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z sum of error')
    plt.show()

#Scaling
#result = (result-result.mean())/result.std()
#result=((result-result.min())/(result.max()-result.min()))*20
#print(result)


#make objects with relevant features
data_x = result[["iterations", "number of objects", "points of cloud"]]
data_y = result["sum of errors"]
data_all = result[["points of cloud", "iterations", "number of objects", "time"]]

x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=5, shuffle = True)


if(train_knn):
    
    neigh = KNeighborsRegressor(n_neighbors=k_neighboors)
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
    x_poly_train = polynomial_features.fit_transform(x_train)
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    x_poly_test = polynomial_features2.fit_transform(x_test)

    clf = linear_model.LinearRegression(normalize= False)
    clf.fit(x_poly_train, y_train)
    logistic_predict = clf.predict(x_poly_test)
    print("predict: ",logistic_predict[0:3])
    print("actual: ", y_test[0:3].values)
    print("Score: ",clf.score(x_poly_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

    
    print(clf.coef_)
    print(list(zip(clf.coef_[1:], x_test.columns.values)))
    print("x of first element: ", x_test.iloc[0])
    print("actual time of element: ", y_test.iloc[0])
    print("predicted time of element: ", logistic_predict[0])
    #coefficients = pd.DataFrame({"Feature":X.columns,"Coefficients":np.transpose(logistic.coef_[0])}) 
    #print(coefficients)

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