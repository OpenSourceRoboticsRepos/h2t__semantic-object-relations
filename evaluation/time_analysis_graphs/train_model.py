#model to predict needed time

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


train_knn = False #score 0.99, mean error 11ms
train_logistic = False
train_gpr = False #score 0.84, mean error 114ms
train_linear = True
poly_degree = 3 # degree = 3: score 0.94, mean error 56ms
train_ARDRegression = False

show_scattermatrix = True

visualize_modell = True
dict_x = {'points of cloud': 26903, 'iterations': range(1,60), "number of objects": 3}
x_data = pd.DataFrame(data=dict_x)
#x_data = pd.DataFrame(np.array([[1, 2, 3], [4, 5, 6], [7, 8, 9]]), columns=['a', 'b', 'c'])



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
        number_of_objects = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects

        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all,sort=False)
#result = result.loc[result['number of objects']<=10 ] 

if(show_3Dplot):
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    ax.scatter(result["points of cloud"], result["iterations"], result["time"])
    ax.set_xlabel('X points of cloud')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z time')
    plt.show()

#Scaling
#result = (result-result.mean())/result.std()
#result=((result-result.min())/(result.max()-result.min()))*20
#print(result)
#

#result now contains all information from the time analysis



data_x = result[["points of cloud", "iterations", "number of objects"]]
data_y = result["time"]
data_all = result[["iterations","time"]]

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


    
    #print(clf.coef_)
    #print(list(zip(clf.coef_[1:], x_test.columns.values)))
    
    #print("actual time of element: ", y_test.iloc[0])
    #print("predicted time of element: ", logistic_predict[0])
    #coefficients = pd.DataFrame({"Feature":X.columns,"Coefficients":np.transpose(logistic.coef_[0])}) 
    #print(coefficients)

    #PREDICTING
    polynomial_features3= PolynomialFeatures(degree=poly_degree)
    x_poly_visualize = polynomial_features3.fit_transform(x_data)
    y_poly_visualize = clf.predict(x_poly_visualize)

    get_dataline = result.loc[result["points of cloud"]==dict_x['points of cloud']]
    y_actual = get_dataline["time"]

    if(visualize_modell):
        fig, ax = plt.subplots(figsize=(10, 10))
        axes = ax.plot(range(1,len(y_poly_visualize)+1), y_poly_visualize)
        axes2 = ax.plot(range(1,len(y_actual)+1), y_actual)
    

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
#if(show_scattermatrix):
    #scatter_matrix(data_all)
    #plt.scatter( data_all["iterations"] ,data_all["time"])
    #print(y_poly_visualize)
    #fig, ax = plt.subplots(figsize=(10, 10))
    #axes = ax.plot(range(1,60), y_poly_visualize)

    





plt.show()