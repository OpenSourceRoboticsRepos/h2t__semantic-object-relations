#model to predict needed time.
#Takes all files (.txt) at given path and trains a model with train_"model" or trains and plots a model with plot_"model"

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

#time model
train_knn           = False #score 0.99, mean error 11ms
train_logistic      = False
train_gpr           = False #score 0.84, mean error 114ms
train_linear        = False
poly_degree = 3  # degree = 3: score 0.94, mean error 56ms
train_ARDRegression = False
plot_linear         = False
show_error_colored  = False
plot_knn            = False

#error model
train_linear_error = False
train_knn_error = True

visualize_modell_2D = False
visualize_modell_3D = True

#x_data is an example dataframe to visualize a model
dict_x = {'points of cloud': 143780, 'iterations': range(1,60), "number of objects": 5}#40899 143780
x_data = pd.DataFrame(data=dict_x)
#x_data = pd.DataFrame(np.array([[1, 2, 3], [4, 5, 6], [7, 8, 9]]), columns=['a', 'b', 'c'])



#in the List filenames are all the files *.txt th at are going to be used to visualize
filenames = []
data_all = []
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
#path = 'C:/Users/jonih/OneDrive/Documents/Arbeit/H2T/semantic-object-relations/evaluation/time_analysis_data/*.txt'

#searches for all .txt at path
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
#result = result.loc[result['number of objects']<=10 ] 


if(show_3Dplot):
    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    ax.scatter(result["leafsize"], result["iterations"], result["good_error"])
    ax.set_xlabel('X leafsize')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z good_error')
    plt.show()

#Scaling
#result = (result-result.mean())/result.std()
#result=((result-result.min())/(result.max()-result.min()))*20
#print(result)
#

#result now contains all information from the time analysis

#EXCLUDING data to have data which lies in the wanted area of the goal. Otherwise data out of interest distores the model
#result = result.loc[result["points of cloud"]<=300000]
#delete outliers with too high error(to much downsampling)
mean = result["avg_error"].mean()
std = result["avg_error"].std()
quantiles = result["avg_error"].quantile(0.95)
result = result.loc[result["avg_error"]< 1*quantiles+mean]





#GET the features necesarry
data_x = result[["downsampling_ratio", "iterations", "number of objects"]]
data_y = result["time"]
if(train_linear_error):
    data_y = result["avg_error"]
data_all = result[["iterations","time", "number of objects", "downsampling_ratio", "avg_error", "quantile1"]]
x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=5, shuffle = True)


if(train_knn):
    
    neigh = KNeighborsRegressor(n_neighbors=30)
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

if(plot_knn):

    neigh = KNeighborsRegressor(n_neighbors=2)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))

    

    if(visualize_modell_2D):
        fig, ax = plt.subplots(figsize=(10, 10))
        #predicted data
        data_predicted = neigh.predict(x_data)
        axes = ax.plot(range(1,len(x_data)+1), data_predicted)
        #actual data
        get_dataline = result.loc[result["points of cloud"]==dict_x['points of cloud']]
        y_actual = get_dataline["time"]
        axes2 = ax.plot(range(1,len(y_actual)+1), y_actual, "bo")

    if(visualize_modell_3D):
        x_iterations = np.arange(1, 60, 1)
        y_points = np.arange(15000, 200000, 2000)

        #create a dataframe with all possible variables of "points of cloud" and "iterations"
        surface_df = pd.DataFrame()
        for x in y_points:
            for y in x_iterations:
                data = {'points of cloud':[x], 'iterations':[y], 'number of objects':[6]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        #create the predicted surface of the model
        predicted_surface = neigh.predict(surface_df)


        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        #ax.scatter(result["points of cloud"], result["iterations"], result["time"])
        ax.scatter(surface_df["points of cloud"], surface_df["iterations"], predicted_surface, alpha = 0.5)
        for this_data in data_all:
            if(this_data[avg_error] < this_data[quantile1]):
                ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.5,color = "g")
            if(this_data[avg_error] > this_data[quantile1]):
                ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.5,color = "r")
        #ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.5,color = "r")
        ax.set_xlabel('X points of cloud')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z time')

if(plot_linear):
    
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

    print(polynomial_features3.get_feature_names())

    #get the actual data
    get_dataline = result.loc[result["points of cloud"]==dict_x['points of cloud']]
    y_actual = get_dataline["time"]

    #visualize
    if(visualize_modell_2D):
        fig, ax = plt.subplots(figsize=(10, 10))
        #predicted data
        axes = ax.plot(range(1,len(y_poly_visualize)+1), y_poly_visualize)
        #actual data
        axes2 = ax.plot(range(1,len(y_actual)+1), y_actual, "bo")



    if(visualize_modell_3D):
        x_iterations = np.arange(20, 60, 2)
        y_points = np.arange(15000, 400000, 5000)

        surface_df = pd.DataFrame()
        for x in y_points:
            for y in x_iterations:
                #temp_df = pd.DataFrame([x,y,6] ,columns = ["points of cloud", "iterations", "number of objects"])
                data = {'points of cloud':[x], 'iterations':[y], 'number of objects':[6]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        
        polynomial_features4= PolynomialFeatures(degree=poly_degree)
        x_poly_visualize = polynomial_features4.fit_transform(surface_df)
        predicted_surface = clf.predict(x_poly_visualize)

        

        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        #ax.scatter(result["points of cloud"], result["iterations"], result["time"])
        
        if(show_error_colored):
            for index in range(len(data_all)):
                if(data_all.iloc[index]["avg_error"] < data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "g")
                if(data_all.iloc[index]["avg_error"] > data_all.iloc[index]["quantile1"]):
                    ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "r")
        else:
            ax.scatter(data_all["points of cloud"], data_all["iterations"], data_all["time"], alpha = 0.7,color = "r")
            ax.scatter(surface_df["points of cloud"], surface_df["iterations"], predicted_surface, alpha = 0.3)
        
        ax.set_xlabel('X points of cloud')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z time')

if(train_linear_error):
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

    x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
    y_points = np.arange(data_all["downsampling_ratio"].min(), data_all["downsampling_ratio"].max(), 0.02) #data_all["downsampling_ratio"].max()

    surface_df = pd.DataFrame()
    for y in y_points:
        for x in x_iterations:
            #temp_df = pd.DataFrame([x,y,6] ,columns = ["points of cloud", "iterations", "number of objects"])
            data = {'downsampling_ratio':[y], 'iterations':[x], 'number of objects':[7]} 
            #data = {'downsampling_ratio':[1.0], 'iterations':[58], 'number of objects':[7]} 
            temp_df = pd.DataFrame(data)
            surface_df = pd.concat([surface_df,temp_df])

    
    polynomial_features4= PolynomialFeatures(degree=poly_degree)
    x_poly_visualize = polynomial_features4.fit_transform(surface_df)
    predicted_surface = clf.predict(x_poly_visualize)

    print(predicted_surface)

    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    #ax.scatter(result["points of cloud"], result["iterations"], result["time"])
    '''
    if(show_error_colored):
        for index in range(len(data_all)):
            if(data_all.iloc[index]["avg_error"] < data_all.iloc[index]["quantile1"]):
                ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "g")
            if(data_all.iloc[index]["avg_error"] > data_all.iloc[index]["quantile1"]):
                ax.scatter(data_all.iloc[index]["points of cloud"], data_all.iloc[index]["iterations"], data_all.iloc[index]["time"], alpha = 0.5,color = "r")
    '''
    ax.scatter(data_all["downsampling_ratio"], data_all["iterations"], data_all["avg_error"], alpha = 0.7,color = "r")
    ax.scatter(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface, alpha = 0.6)
    
    ax.set_xlabel('X downsampling_ratio')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z avg error')


if(train_knn_error):
    

    neigh = KNeighborsRegressor(n_neighbors=10)
    neigh.fit(x_train, y_train)
    print("Score:",neigh.score(x_test,y_test))
    knn_predict = neigh.predict(x_test)
    print("predict: ",knn_predict[0:5])
    print("actual: ", y_test[0:5].values)
    print("mean error: ", mean_squared_error(y_test, knn_predict, squared=False))  

    x_iterations = np.arange(data_all["iterations"].min(), data_all["iterations"].max(), 2)
    y_points = np.arange(data_all["downsampling_ratio"].min(), data_all["downsampling_ratio"].max(), 0.02) #data_all["downsampling_ratio"].max()

    surface_df = pd.DataFrame()
    for y in y_points:
        for x in x_iterations:
            #temp_df = pd.DataFrame([x,y,6] ,columns = ["points of cloud", "iterations", "number of objects"])
            data = {'downsampling_ratio':[y], 'iterations':[x], 'number of objects':[7]} 
            #data = {'downsampling_ratio':[1.0], 'iterations':[58], 'number of objects':[7]} 
            temp_df = pd.DataFrame(data)
            surface_df = pd.concat([surface_df,temp_df])

    predicted_surface = neigh.predict(surface_df)

    print(predicted_surface)

    fig = plt.figure()
    ax = fig.add_subplot(111, projection='3d')
    #ax.scatter(result["points of cloud"], result["iterations"], result["time"])
    
    ax.scatter(data_all["downsampling_ratio"], data_all["iterations"], data_all["avg_error"], alpha = 0.7,color = "r")
    ax.scatter(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface, alpha = 0.6)
    
    ax.set_xlabel('X downsampling_ratio')
    ax.set_ylabel('Y iterations')
    ax.set_zlabel('Z avg error')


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


plt.show()