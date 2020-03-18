# 3D Plot Time Error. 
#   This Script plots a 3D Graph of the Time Model. It takes the data from "path". The given data are csv files created by 
#   the Performance-Eval.cpp(Semantic-Object-Realations/applications/Performance-Eval)
#   To do so it takes all files (.txt) at given path and trains a model with "train_model" or trains and plots a model with 
#   "plot_model" and gives a quick evaluation

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv
import glob

from sklearn.model_selection import train_test_split
from sklearn.neighbors import KNeighborsRegressor
from sklearn.linear_model import LogisticRegression
from sklearn import linear_model
from sklearn.metrics import mean_squared_error
from sklearn.metrics import explained_variance_score
from sklearn import preprocessing
from sklearn.linear_model import ARDRegression
from sklearn.preprocessing import PolynomialFeatures
from sklearn.gaussian_process import GaussianProcessRegressor
from sklearn.gaussian_process.kernels import DotProduct, WhiteKernel
from mpl_toolkits.mplot3d import Axes3D

path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"

#Choose a model to train
train_knn           = False #score 0.99, mean error 11ms
train_logistic      = False
train_gpr           = False #score 0.84, mean error 114ms
train_linear        = False
poly_degree = 3  # degree = 3: score 0.94, mean error 56ms
train_ARDRegression = False

#choose to train and plot
plot_linear         = True
show_error_colored  = False
plot_knn            = False
knn_neighboors = 2 

#number of objects the plot should print. can't be variable otherwise the plot had to be 4D
number_of_objects_to_plot = 4
visualize_modell_3D = True
show_actuall = False
show_predicted = True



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
#result = result.loc[result["points of cloud"]<=300000]

#GET the features necesarry
data_x = result[["points of cloud", "iterations", "number of objects"]]
data_y = result["time"]
x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=6, shuffle = True)

data_all = result[["iterations","time", "number of objects", "points of cloud", "avg_error", "quantile1"]]

#puts the parameter of the trained model into a dict
def get_params_linear():
    param_dict = {}
    for number in range(len(linear_model1.coef_)):
        a = "a"+str(number)
        param_dict[a]=round(linear_model1.coef_[number],4)
    print("")
    print("Parameter-Dict to copy:")
    print(param_dict)
    return param_dict


if(train_knn):
    
    #trains and evaluates a knn model
    neigh = KNeighborsRegressor(n_neighbors=knn_neighboors)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))
    
if(train_gpr):
    #trains and evaluates a GaussianProcessRegressor model
    kernel = DotProduct() + WhiteKernel()
    gpr = GaussianProcessRegressor(kernel=kernel,random_state=1).fit(x_train, y_train)
    logistic_predict = gpr.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",gpr.score(x_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

if(train_linear):
    
    #make variables multi dimensional
    polynomial_features= PolynomialFeatures(degree=poly_degree)
    x_poly_train = polynomial_features.fit_transform(x_train)
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    x_poly_test = polynomial_features2.fit_transform(x_test)

    #train and evaluate linear model
    linear_model1 = linear_model.LinearRegression(normalize= False)
    linear_model1.fit(x_poly_train, y_train)
    logistic_predict = linear_model1.predict(x_poly_test)
    print("predict: ",logistic_predict[0:3])
    print("actual: ", y_test[0:3].values)
    print("Score: ",linear_model1.score(x_poly_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

    if(poly_degree==2):
        get_params_linear()

if(plot_knn):

    #trains and evaluates the model
    neigh = KNeighborsRegressor(n_neighbors=knn_neighboors)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))


    if(visualize_modell_3D):
        #list in range of the variables
        x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
        y_points = np.arange(data_all["points of cloud"].min(), data_all["points of cloud"].max(), 4000)

        #create a dataframe with all possible variables of "points of cloud" and "iterations"
        surface_df = pd.DataFrame()
        for x in y_points:
            for y in x_iterations:
                data = {'points of cloud':[x], 'iterations':[y], 'number of objects':[number_of_objects_to_plot]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        #create the predicted surface of the model
        predicted_surface = neigh.predict(surface_df)


        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        #shows the error coloured in the time model
        if(show_error_colored):
            for index in range(len(data_all)):
                if(data_all.iloc[index]["avg_error"] < data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "g")
                if(data_all.iloc[index]["avg_error"] > data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "r")
        else:
            if(show_actuall):
                ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.5,color = "#9DBEDA")
            if(show_predicted):
                ax.plot_trisurf(surface_df["points of cloud"], surface_df["iterations"], predicted_surface,cmap="viridis") 

        ax.set_xlabel('X points of cloud')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z time')

if(plot_linear):
    #make variables mulitdimensional
    polynomial_features= PolynomialFeatures(degree=poly_degree)
    x_poly_train = polynomial_features.fit_transform(x_train)
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    x_poly_test = polynomial_features2.fit_transform(x_test)

    #train and evaluate model
    linear_model1 = linear_model.LinearRegression(normalize= False)
    linear_model1.fit(x_poly_train, y_train)
    logistic_predict = linear_model1.predict(x_poly_test)
    print("predict: ",np.round(logistic_predict[0:8],1))
    print("actual: ", y_test[0:8].values)
    print("Score: ",linear_model1.score(x_poly_test, y_test))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

    if(poly_degree==2):
        get_params_linear()

    #test, to delete
    data = {'points of cloud':[100000], 'iterations':[40], 'number of objects':[6]} 
    temp_df = pd.DataFrame(data)
    polynomial_features5= PolynomialFeatures(degree=poly_degree)
    x_poly_visualize = polynomial_features5.fit_transform(temp_df)
    test_error = linear_model1.predict(x_poly_visualize)
    print("test_error: "+ str(test_error))

    x0 = 0
    x1 = 0
    x2 = 0
    p = get_params_linear()
    test_error_ext = p["a0"]  +  p["a1"]*x0  +  p["a2"]*x1  +  p["a3"]*x2  +  p["a4"]*x0*x0  +  p["a5"]*x0*x1  +  p["a6"]*x0*x2  +  p["a7"]*x1*x1  +  p["a8"]*x1*x2  +  p["a9"]*x2*x2
    print("test_error_ext: " + str(test_error_ext))

    #Print the parameters of the model
    print(list(zip(np.round(linear_model1.coef_,4), polynomial_features5.get_feature_names())))

    if(visualize_modell_3D):
        #create list for variables in range of the features
        x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
        y_points = np.arange(data_all["points of cloud"].min(), data_all["points of cloud"].max(), 4000)

        #create a dataframe with all variables
        surface_df = pd.DataFrame()
        for x in y_points:
            for y in x_iterations:
                #temp_df = pd.DataFrame([x,y,6] ,columns = ["points of cloud", "iterations", "number of objects"])
                data = {'points of cloud':[x], 'iterations':[y], 'number of objects':[number_of_objects_to_plot]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        #make the variables mulitdimensional and predict needed time
        polynomial_features4= PolynomialFeatures(degree=poly_degree)
        x_poly_visualize = polynomial_features4.fit_transform(surface_df)
        predicted_surface = linear_model1.predict(x_poly_visualize)

        #create plot
        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        
        #shows the error coloured in the time model
        if(show_error_colored):
            for index in range(len(data_all)):
                if(data_all.iloc[index]["avg_error"] < data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "g")
                if(data_all.iloc[index]["avg_error"] > data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "r")
        else:
            if(show_actuall):
                ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.5,color = "#9DBEDA")
            if(show_predicted):
                ax.plot_trisurf(surface_df["points of cloud"], surface_df["iterations"], predicted_surface,cmap="viridis") 
        
        ax.set_xlabel('X points of cloud')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z time')

if(train_ARDRegression):
    #train and evalute Bayesian ARD regression model
    clf = ARDRegression(compute_score=True)
    clf.fit(x_train, y_train)
    logistic_predict = clf.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",clf.score(x_train, y_train))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))

if(train_logistic):
    
    #train and evaluate logistic model
    clf = LogisticRegression(random_state=1).fit(x_train, y_train)
    logistic_predict = clf.predict(x_test)
    print("predict: ",logistic_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("Score: ",clf.score(x_train, y_train))
    print("mean error: ", mean_squared_error(y_test, logistic_predict, squared=False))


plt.show()