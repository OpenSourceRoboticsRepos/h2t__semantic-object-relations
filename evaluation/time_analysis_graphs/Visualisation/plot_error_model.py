# 3D Plot Model Error. 
#   This Script plots a 3D Graph of the Error Model. It takes the data from "path". The given data are csv files created by 
#   the Performance-Eval(Semantic-Object-Realations/applications/Performance-Eval)
#   To do so it takes all files (.txt) at given path and trains a model with "train_model" or trains and plots a model with 
#   "plot_model" and gives a quick evaluation

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv
import glob

from sklearn.model_selection import train_test_split
from sklearn.neighbors import KNeighborsRegressor
from sklearn import linear_model
from sklearn.metrics import mean_squared_error
from sklearn.metrics import explained_variance_score
from sklearn import preprocessing
from sklearn.preprocessing import PolynomialFeatures
from mpl_toolkits.mplot3d import Axes3D

path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"

#just training the  model
train_knn           = False 
train_linear        = False
poly_degree = 3

#error model with visualization
train_linear_error = True
train_knn_error = False

#What to show in the 3D Graph
show_actuall = False
show_prediced = True
x_axis_is_numberobjects = False
x_axis_is_iterations = True
#number of objects the plot should print. can't be variable otherwise the plot had to be 4D
number_of_objects_to_plot = 6


#Prints out the parameter of the linear model
def get_params_linear():
    param_dict = {}
    for number in range(len(clf.coef_)):
        a = "a"+str(number)
        param_dict[a]=round(clf.coef_[number],4)
    print("")
    print("Parameter-Dict to copy:")
    print(param_dict)
    return param_dict


#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []

#searches for all .txt at path
for fname in glob.glob(path):
    filenames.append(fname)
print("There are ", len(filenames), "files to read")   


for this_filename in filenames:
    
    #open the file to get the data
    try:
        data_one = pd.read_csv(this_filename,skiprows= [0])
        #include the number of objects
        number_of_objects = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects
        #include the avg error
        data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
        #include quantile of the error
        data_one["quantile1"] = data_one["avg_error"].quantile(0.3)
        #include clasification of the error with quantile
        data_one["good_error"] = data_one["avg_error"]< data_one["quantile1"]
        #include ratio for downsampling, number of points after downsampling / number of points before 
        actual_points= data_one.iloc[2]["points of cloud"]
        data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

        data_all.append(data_one)
    except:
        print("Could not read file. (e.g due to downsampling)")

result = pd.concat(data_all,sort=False)
#result now contains all information from the time analysis


#EXCLUDING data to have data which lies in the wanted area of the goal. Otherwise data out of interest distores the model
#delete outliers with too high error(to much downsampling)
mean = result["avg_error"].mean()
std = result["avg_error"].std()
quantiles = result["avg_error"].quantile(0.95)
result = result.loc[result["avg_error"]< 1*quantiles+mean]

#GET the features necesarry
data_x = result[["downsampling_ratio", "iterations", "number of objects"]] 
data_y = result["avg_error"]
x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=5, shuffle = True)

data_all = result[["iterations","time", "number of objects", "downsampling_ratio", "avg_error", "quantile1"]]



if(train_knn):
    
    neigh = KNeighborsRegressor(n_neighbors=30)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))
    #print("max Error: ", max_error(y_test, knn_predict))

if(train_linear):
    #polynomial features creates the multidimensional variables
    polynomial_features= PolynomialFeatures(degree=poly_degree)
    x_poly_train = polynomial_features.fit_transform(x_train)
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    x_poly_test = polynomial_features2.fit_transform(x_test)

    #model trained and evaluated
    error_model = linear_model.LinearRegression(normalize= False)
    error_model.fit(x_poly_train, y_train)
    logistic_predict = error_model.predict(x_poly_test)
    print("predict: ",logistic_predict[0:3])
    print("actual: ", y_test[0:3].values)
    print("Score: ",error_model.score(x_poly_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False)) 

    if(poly_degree==2):
        get_params_linear() 

if(train_linear_error):
    #polynomial features creates the multidimensional variables
    polynomial_features= PolynomialFeatures(degree=poly_degree)
    x_poly_train = polynomial_features.fit_transform(x_train)
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    x_poly_test = polynomial_features2.fit_transform(x_test)

    #model trained and evaluated
    error_model = linear_model.LinearRegression(normalize= False)
    error_model.fit(x_poly_train, y_train)
    logistic_predict = error_model.predict(x_poly_test)
    print("predict: ",logistic_predict[0:3])
    print("actual: ", y_test[0:3].values)
    print("Score: ",error_model.score(x_poly_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))       

    print(list(zip(np.round(error_model.coef_,4), polynomial_features2.get_feature_names())))

    if(poly_degree==2):
        get_params_linear()

    #a list of variables is created in the range of each feature
    x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
    y_points = np.arange(data_all["downsampling_ratio"].min(), data_all["downsampling_ratio"].max(), 0.02) 
    z_number = np.arange(data_all["number of objects"].min(), data_all["number of objects"].max(), 1) 

    #A dataframe is created and filled with the list of variables for the 3D plot
    surface_df = pd.DataFrame()
    #if the x axis should be the iterations than it is filled with all iterations (eg. from 10 to 60) 
    if(x_axis_is_iterations):
        for y in y_points:
            for x in x_iterations:
                #temp_df = pd.DataFrame([x,y,6] ,columns = ["points of cloud", "iterations", "number of objects"])
                data = {'downsampling_ratio':[y], 'iterations':[x], 'number of objects':[number_of_objects_to_plot]} 
                #data = {'downsampling_ratio':[1.0], 'iterations':[58], 'number of objects':[7]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])


    #if the x axis should be the number of objects it is filled with all number of objects (eg. from 3 to 14) 
    if(x_axis_is_numberobjects):
        for y in y_points:
            for x in z_number:
                data = {'downsampling_ratio':[y], 'iterations':[40], 'number of objects':[x]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

    #each row is changed into multidimensional data
    polynomial_features4= PolynomialFeatures(degree=poly_degree)
    x_poly_visualize = polynomial_features4.fit_transform(surface_df)
    predicted_surface = error_model.predict(x_poly_visualize)


    #test
    data = {'points of cloud':[1], 'iterations':[40], 'number of objects':[6]} 
    temp_df = pd.DataFrame(data)
    polynomial_features5= PolynomialFeatures(degree=poly_degree)
    x_poly_visualize = polynomial_features5.fit_transform(temp_df)
    test_error = error_model.predict(x_poly_visualize)
    print("test_error: "+ str(test_error))

    x0 = 0
    x1 = 0
    x2 = 0
    #p = get_params_linear()
    #test_error_ext = p["a0"]  +  p["a1"]*x0  +  p["a2"]*x1  +  p["a3"]*x2  +  p["a4"]*x0*x0  +  p["a5"]*x0*x1  +  p["a6"]*x0*x2  +  p["a7"]*x1*x1  +  p["a8"]*x1*x2  +  p["a9"]*x2*x2
    #print("test_error_ext: " + str(test_error_ext))

    #create 3D plot
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    
    #fill the plot with the predicted surface and the actuall points
    if(x_axis_is_iterations):
        if(show_actuall):
            ax.scatter(data_all["downsampling_ratio"], data_all["iterations"], data_all["avg_error"], alpha = 0.6,color = "r")
        if(show_prediced):
            ax.plot_trisurf(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface,cmap="viridis",  color='#D41528', alpha = 0.7)
        
        ax.set_xlabel('X downsampling_ratio')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z avg error')

    #fill the plot with the predicted surface and the actuall points
    if(x_axis_is_numberobjects):
        if(show_actuall):
            ax.scatter(data_all["downsampling_ratio"], data_all["number of objects"], data_all["avg_error"], alpha = 0.5,color = "#9DBEDA")
        if(show_prediced):
            ax.plot_trisurf(surface_df["downsampling_ratio"], surface_df["number of objects"], predicted_surface,cmap="viridis",  color='#D41528', alpha = 0.7)
        
        ax.set_xlabel('X downsampling_ratio')
        ax.set_ylabel('Y number of objects')
        ax.set_zlabel('Z avg error')

if(train_knn_error):

    #model trained and evaluated
    neigh = KNeighborsRegressor(n_neighbors=25)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))  

     #a list of variables is created in the range of each feature
    x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
    y_points = np.arange(data_all["downsampling_ratio"].min(), data_all["downsampling_ratio"].max(), 0.02)

    #A dataframe is created and filled with the list of variables for the 3D plot
    surface_df = pd.DataFrame()
    for y in y_points:
        for x in x_iterations:
            data = {'downsampling_ratio':[y], 'iterations':[x], 'number of objects':[number_of_objects_to_plot]} 
            temp_df = pd.DataFrame(data)
            surface_df = pd.concat([surface_df,temp_df])
    #the surface is predicted
    predicted_surface = neigh.predict(surface_df)

    #3D plot is created
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    
    if(show_actuall):
        ax.scatter(data_all["downsampling_ratio"], data_all["iterations"], data_all["avg_error"], alpha = 0.7,color = "r")
    if(show_prediced):
        #ax.scatter(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface, alpha = 0.6)
        ax.plot_trisurf(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface,cmap="viridis",  color='#D41528', alpha = 0.7)
    
    ax.set_xlabel('X downsampling_ratio')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z avg error')


plt.show()