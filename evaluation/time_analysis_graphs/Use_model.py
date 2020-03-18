import pickle
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import time

from sklearn import linear_model
from sklearn.metrics import mean_squared_error
#from sklearn.metrics import max_error
from sklearn.preprocessing import PolynomialFeatures

#INPUT
maximum_time = 400
recent_points_in_cloud = 107000
number_of_objects = 4

#poly degree has to be the same as the poly degree of the trained model
poly_degree = 3


start = time.clock()



time_model = pickle.load( open( "time_model_saved.p", "rb" ) )
error_model = pickle.load( open( "error_model_saved.p", "rb" ) )


#loop through iterations and get points of cloud
iter_range = range(20,60)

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
data = {'points_of_cloud':ratio,'iterations':iter_range, 'number of objects':number_of_objects} 
dataframe1 = pd.DataFrame(data) 

#transform the variables into polynomial variables and predict the error
polynomial_features3= PolynomialFeatures(degree=poly_degree)
poly_errors = polynomial_features3.fit_transform(dataframe1)
errors = np.round(error_model.predict(poly_errors),2)

dataframe1["error"] = errors

end = time.clock()
print("time used: " +str(end - start))

print(dataframe1)

#test, if a test of one specific data is wanted
data = {'points_of_cloud':[0.55], 'iterations':[40], 'number of objects':[6]} 
temp_df = pd.DataFrame(data)
polynomial_features5= PolynomialFeatures(degree=poly_degree)
x_poly_visualize = polynomial_features5.fit_transform(temp_df)
test_error = error_model.predict(x_poly_visualize)
#print("test_error: "+ str(test_error))

#plot the iterations and the corresponding predicted error
plt.plot(dataframe1["iterations"],dataframe1["error"])
plt.xlabel('number of Iterations')
plt.ylabel('error')
plt.show()