
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import csv
import glob
import pickle


from sklearn.model_selection import train_test_split
from sklearn.neighbors import KNeighborsRegressor
from sklearn import linear_model
from sklearn.metrics import mean_squared_error
#from sklearn.metrics import max_error
from sklearn.metrics import explained_variance_score
from sklearn import preprocessing
from sklearn.preprocessing import PolynomialFeatures


#poly degree is the dimension of the Regression model. It should be set to 3
poly_degree = 3
#path of the traing data
path = "/common/homes/students/helmond2/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"

#parameters if the model should be tested
test_it = True
maximum_time = 400
recent_points_in_cloud = 160000
number_of_objects = 8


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
        number_of_objects1 = int((data_one.shape[1]-6) / 2)
        data_one["number of objects"] = number_of_objects1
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

#deletes Outliers with really high errors, highest 5%
mean = result["avg_error"].mean()
std = result["avg_error"].std()
quantiles = result["avg_error"].quantile(0.95)
result = result.loc[result["avg_error"]< 1*quantiles+mean]


#split the data in train and test sets
data_x = result[["time", "iterations", "number of objects"]]
data_y = result["points of cloud"]
x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.25, random_state=5, shuffle = True)

polynomial_features= PolynomialFeatures(degree=poly_degree)
x_poly_train = polynomial_features.fit_transform(x_train)
polynomial_features2= PolynomialFeatures(degree=poly_degree)
x_poly_test = polynomial_features2.fit_transform(x_test)

time_model = linear_model.LinearRegression(normalize= False)
time_model.fit(x_poly_train, y_train)
predict = time_model.predict(x_poly_test)

print("Time Model:")
print("Score: ",time_model.score(x_poly_test, y_test))
print("mean error of the predicted points: ", mean_squared_error(y_test, predict, squared=False))




#error model
data_x = result[["downsampling_ratio", "iterations", "number of objects"]] #
data_y = result["avg_error"]
x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.10, random_state=5, shuffle = True)

polynomial_features= PolynomialFeatures(degree=poly_degree)
x_poly_train = polynomial_features.fit_transform(x_train)
polynomial_features2= PolynomialFeatures(degree=poly_degree)
x_poly_test = polynomial_features2.fit_transform(x_test)

error_model = linear_model.LinearRegression(normalize= False)
error_model.fit(x_poly_train, y_train)

print("Error Model:")
print("Score: ",error_model.score(x_poly_test, y_test))
predicted_errors = time_model.predict(x_poly_test)



#TEST the model if wanted
if(test_it==True):
    #loop through iterations and get points of cloud
    iter_range = range(10,60)

    #create dataframe with the iterations in range of "iter_range"
    x_iter_to_points = pd.DataFrame()
    for y in iter_range:
        data = {'time':[maximum_time], 'iterations':[y], 'number of objects':[number_of_objects]} 
        temp_df = pd.DataFrame(data)
        x_iter_to_points = pd.concat([x_iter_to_points,temp_df])



    #get corresponding points of the cloud corresponding to the "max_time" and iteration
    polynomial_features2= PolynomialFeatures(degree=poly_degree)
    poly_iter_to_points = polynomial_features2.fit_transform(x_iter_to_points)
    iter_to_points = time_model.predict(poly_iter_to_points)

    #pack into dataframe, contains now iteration, points that will take the max_time, number of objects
    ratio = iter_to_points/recent_points_in_cloud

    #deal with lines where downsampling ratio is higher than 1 and set them on 1
    for n, i in enumerate(ratio):
        if i > 1:
            ratio[n] = 1
    data = {'downsampling_ratio':ratio,'iterations':iter_range, 'number of objects':number_of_objects} 
    dataframe1 = pd.DataFrame(data) 




    polynomial_features3= PolynomialFeatures(degree=poly_degree)
    poly_errors = polynomial_features3.fit_transform(dataframe1)
    errors = np.round(error_model.predict(poly_errors),2)

    dataframe1["error"] = errors
    print(dataframe1)
 
    plt.plot(dataframe1["iterations"],dataframe1["error"])
    plt.xlabel('number of Iterations')
    plt.ylabel('Downsampling Ratio')
    plt.show()

pickle.dump( time_model, open( "time_model_saved.p", "wb" ) )
pickle.dump( error_model, open( "error_model_saved.p", "wb" ) )