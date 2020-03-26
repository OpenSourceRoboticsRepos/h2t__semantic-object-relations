#Class for a prediction model of RANSAC parameters with visualisation of the model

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

import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D


class time_model_class:
    poly_degree = 3
    time_model = linear_model.LinearRegression(normalize= False)
    path = ""

    def __init__(self, path = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt", poly_degree = 3):
        self.path = path
        try:
            self.time_model = pickle.load( open( "time_model_saved.p", "rb" ) )
            print("old time model unpickeled, use train_this method to train new")
        except:
            self.poly_degree = poly_degree
            filenames = []
            data_all = []
            #searches for all .txt at path
            for fname in glob.glob(path):
                filenames.append(fname)
                #print(fname)
            if(len(filenames)==0):
                print("")
                print(">>Attention no files found at given path, give the proper path<<")
                print("")
            else:
                print("There are ",len(filenames), "files to read")  

            for this_filename in filenames:
                #open the file to get the data
                try:
                    data_one = pd.read_csv(this_filename,skiprows= [0])
                    #include the number of objects
                    number_of_objects1 = int((data_one.shape[1]-6) / 2)
                    data_one["number of objects"] = number_of_objects1
                    #include the avg error
                    data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
                    #include ratio for downsampling, number of points after downsampling / number of points before 
                    actual_points= data_one.iloc[2]["points of cloud"]
                    data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                    data_all.append(data_one)
                except:
                    print("Could not read file. (e.g due to downsampling)")

            result = pd.concat(data_all,sort=False)

            #deletes Outliers with really high errors, highest 5%
            mean = result["avg_error"].mean()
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

            #train model
            
            self.time_model.fit(x_poly_train, y_train)
            predict = self.time_model.predict(x_poly_test)

            print("Time model initialized")
            print("Score: ",self.time_model.score(x_poly_test, y_test))
            print("mean error of the predicted points: ", mean_squared_error(y_test, predict, squared=False))

            pickle.dump( self.time_model, open( "time_model_saved.p", "wb" ) )

    def train_this(self, path = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt", poly_degree = 3):
        self.poly_degree = poly_degree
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
                #include ratio for downsampling, number of points after downsampling / number of points before 
                actual_points= data_one.iloc[2]["points of cloud"]
                data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                data_all.append(data_one)
            except:
                print("Could not read file. (e.g due to downsampling)")

        result = pd.concat(data_all,sort=False)

        #deletes Outliers with really high errors, highest 5%
        mean = result["avg_error"].mean()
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

        #train model
        time_model = linear_model.LinearRegression(normalize= False)
        time_model.fit(x_poly_train, y_train)
        predict = time_model.predict(x_poly_test)

        print("Time model initialized")
        print("Score: ",time_model.score(x_poly_test, y_test))
        print("mean error of the predicted points: ", mean_squared_error(y_test, predict, squared=False))

        pickle.dump( time_model, open( "time_model_saved.p", "wb" ) )

    def predict_this(self,maximum_time = 400, iterations = 40, number_of_objects = 6):
        data = {'time':[maximum_time], 'iterations':[iterations], 'number of objects':[number_of_objects]} 
        temp_df = pd.DataFrame(data)
        polynomial_features5= PolynomialFeatures(degree=self.poly_degree)
        temp_df_ploy = polynomial_features5.fit_transform(temp_df)
        test_error = self.time_model.predict(temp_df_ploy)
        print("test_error: "+ str(test_error))
        return test_error

    def show_model(self,number_of_objects_to_plot = 8,show_predicted = True, show_actuall = False):
        filenames = []
        data_all = []
        #searches for all .txt at path
        for fname in glob.glob(self.path):
            filenames.append(fname)
            #print(fname)
        if(len(filenames)==0):
            print("")
            print(">>Attention no files found at given path, give the proper path<<")
            print("")
        else:
            print("There are ",len(filenames), "files to read")  

        for this_filename in filenames:
            #open the file to get the data
            try:
                data_one = pd.read_csv(this_filename,skiprows= [0])
                #include the number of objects
                number_of_objects1 = int((data_one.shape[1]-6) / 2)
                data_one["number of objects"] = number_of_objects1
                #include the avg error
                data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
                #include ratio for downsampling, number of points after downsampling / number of points before 
                actual_points= data_one.iloc[2]["points of cloud"]
                data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                data_all.append(data_one)
            except:
                print("Could not read file. (e.g due to downsampling)")

        result = pd.concat(data_all,sort=False)

        #deletes Outliers with really high errors, highest 5%
        mean = result["avg_error"].mean()
        quantiles = result["avg_error"].quantile(0.95)
        result = result.loc[result["avg_error"]< 1*quantiles+mean]
        
        x_iterations = np.arange(result["iterations"].min(), result["iterations"].max(), 2)
        y_points = np.arange(result["time"].min(), result["time"].max(), 10)

        #create a dataframe with all variables
        surface_df = pd.DataFrame()
        for x in y_points:
            for y in x_iterations:
                data = {'time':[x], 'iterations':[y], 'number of objects':[number_of_objects_to_plot]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        #make the variables mulitdimensional and predict needed time
        polynomial_features4= PolynomialFeatures(degree=self.poly_degree)
        x_poly_visualize = polynomial_features4.fit_transform(surface_df)
        predicted_surface = self.time_model.predict(x_poly_visualize)

        #create plot
        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        
        #shows the error coloured in the time model
        
        if(show_actuall):
            ax.scatter(result["points of cloud"], result["iterations"], result["time"], alpha = 0.5,color = "#9DBEDA")
        if(show_predicted):
            ax.plot_trisurf(surface_df["time"], surface_df["iterations"], predicted_surface,cmap="viridis") 
    
        ax.set_xlabel('X time')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z points of cloud')
        plt.show()

class error_model_class:
    poly_degree = 3
    error_model = linear_model.LinearRegression(normalize= False)
    path = ""
    
    def __init__(self, path = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt", poly_degree = 3):
        self.path = path
        try:
            self.error_model = pickle.load( open( "error_model_saved.p", "rb" ) )
            print("old error model unpickeled, use train_this method to train new")
        except:
            self.poly_degree = poly_degree
            filenames = []
            data_all = []
            #searches for all .txt at path
            for fname in glob.glob(path):
                filenames.append(fname)
                #print(fname)
            if(len(filenames)==0):
                print(">>Attention no files found at given path<<")
            else:
                print("There are ",len(filenames), "files to read")   

            for this_filename in filenames:
                #open the file to get the data
                try:
                    data_one = pd.read_csv(this_filename,skiprows= [0])
                    #include the number of objects
                    number_of_objects1 = int((data_one.shape[1]-6) / 2)
                    data_one["number of objects"] = number_of_objects1
                    #include the avg error
                    data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
                    #include ratio for downsampling, number of points after downsampling / number of points before 
                    actual_points= data_one.iloc[2]["points of cloud"]
                    data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                    data_all.append(data_one)
                except:
                    print("Could not read file. (e.g due to downsampling)")

            result = pd.concat(data_all,sort=False)
            
            #deletes Outliers with really high errors, highest 5%
            mean = result["avg_error"].mean()
            quantiles = result["avg_error"].quantile(0.95)
            result = result.loc[result["avg_error"]< 1*quantiles+mean]

            data_x = result[["downsampling_ratio", "iterations", "number of objects"]] 
            data_y = result["avg_error"]
            x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.10, random_state=5, shuffle = True)

            polynomial_features= PolynomialFeatures(degree=poly_degree)
            x_poly_train = polynomial_features.fit_transform(x_train)
            polynomial_features2= PolynomialFeatures(degree=poly_degree)
            x_poly_test = polynomial_features2.fit_transform(x_test)


            self.error_model.fit(x_poly_train, y_train)

            print("Error Model initialized")
            print("Score: ",self.error_model.score(x_poly_test, y_test))

            pickle.dump( self.error_model, open( "error_model_saved.p", "wb" ) )

    def train_this(self, path = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt", poly_degree = 3):
        self.poly_degree = poly_degree
        filenames = []
        data_all = []
        #searches for all .txt at path
        for fname in glob.glob(path):
            filenames.append(fname)
            #print(fname)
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
                #include ratio for downsampling, number of points after downsampling / number of points before 
                actual_points= data_one.iloc[2]["points of cloud"]
                data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                data_all.append(data_one)
            except:
                print("Could not read file. (e.g due to downsampling)")

        result = pd.concat(data_all,sort=False)

        #deletes Outliers with really high errors, highest 5%
        mean = result["avg_error"].mean()
        quantiles = result["avg_error"].quantile(0.95)
        result = result.loc[result["avg_error"]< 1*quantiles+mean]

        data_x = result[["downsampling_ratio", "iterations", "number of objects"]] 
        data_y = result["avg_error"]
        x_train, x_test, y_train, y_test = train_test_split(data_x, data_y, test_size=0.10, random_state=5, shuffle = True)

        polynomial_features= PolynomialFeatures(degree=poly_degree)
        x_poly_train = polynomial_features.fit_transform(x_train)
        polynomial_features2= PolynomialFeatures(degree=poly_degree)
        x_poly_test = polynomial_features2.fit_transform(x_test)

        self.error_model.fit(x_poly_train, y_train)

        print("Error Model initialized")
        print("Score: ",self.error_model.score(x_poly_test, y_test))

        pickle.dump( self.error_model, open( "error_model_saved.p", "wb" ) )

    def predict_this(self,downsampling_ratio = 0.8, iterations = 40, number_of_objects = 6):
        data = {'downsampling_ratio':[downsampling_ratio], 'iterations':[iterations], 'number of objects':[number_of_objects]} 
        temp_df = pd.DataFrame(data)
        polynomial_features5= PolynomialFeatures(degree=self.poly_degree)
        temp_df_ploy = polynomial_features5.fit_transform(temp_df)
        test_error = self.error_model.predict(temp_df_ploy)
        print("test_error: "+ str(test_error))
        return test_error

    def show_model(self,number_of_objects_to_plot = 8,show_predicted = True, show_actuall = False):
        filenames = []
        data_all = []
        #searches for all .txt at path
        for fname in glob.glob(self.path):
            filenames.append(fname)
            #print(fname)
        if(len(filenames)==0):
            print("")
            print(">>Attention no files found at given path, give the proper path<<")
            print("")
        else:
            print("There are ",len(filenames), "files to read")  

        for this_filename in filenames:
            #open the file to get the data
            try:
                data_one = pd.read_csv(this_filename,skiprows= [0])
                #include the number of objects
                number_of_objects1 = int((data_one.shape[1]-6) / 2)
                data_one["number of objects"] = number_of_objects1
                #include the avg error
                data_one["avg_error"] = data_one["sum of errors"]/data_one["number of objects"]
                #include ratio for downsampling, number of points after downsampling / number of points before 
                actual_points= data_one.iloc[2]["points of cloud"]
                data_one["downsampling_ratio"] = data_one["points of cloud"]/actual_points

                data_all.append(data_one)
            except:
                print("Could not read file. (e.g due to downsampling)")

        result = pd.concat(data_all,sort=False)

        #deletes Outliers with really high errors, highest 5%
        mean = result["avg_error"].mean()
        quantiles = result["avg_error"].quantile(0.95)
        result = result.loc[result["avg_error"]< 1*quantiles+mean]
        
        #a list of variables is created in the range of each feature
        x_iterations = np.arange(result["iterations"].min(), result["iterations"].max(), 2)
        y_points = np.arange(result["downsampling_ratio"].min(), result["downsampling_ratio"].max(), 0.02) 

        #create a dataframe with all variables
        surface_df = pd.DataFrame()
        for y in y_points:
            for x in x_iterations:
                data = {'downsampling_ratio':[y], 'iterations':[x], 'number of objects':[number_of_objects_to_plot]} 
                temp_df = pd.DataFrame(data)
                surface_df = pd.concat([surface_df,temp_df])

        #make the variables mulitdimensional and predict needed time
        polynomial_features4= PolynomialFeatures(degree=self.poly_degree)
        x_poly_visualize = polynomial_features4.fit_transform(surface_df)
        predicted_surface = self.error_model.predict(x_poly_visualize)

        #create plot
        fig = plt.figure()
        ax = fig.add_subplot(111, projection='3d')
        
        if(show_actuall):
            ax.scatter(result["downsampling_ratio"], result["iterations"], result["avg_error"], alpha = 0.5,color = "r")
        if(show_predicted):
            ax.plot_trisurf(surface_df["downsampling_ratio"], surface_df["iterations"], predicted_surface,cmap="viridis",  color='#D41528', alpha = 0.9)
    
        ax.set_xlabel('X downsampling_ratio')
        ax.set_ylabel('Y iterations')
        ax.set_zlabel('Z average error')
        plt.show()

class time_error_model_class:
    
    poly_degree = 3
    model_time_intern = linear_model.LinearRegression(normalize= False)
    model_error_intern = linear_model.LinearRegression(normalize= False)
    
    def __init__(self, path = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt", poly_degree = 3):
        #model created and pickled
        model_time_intern_object = time_model_class(path,poly_degree)
        model_error_intern_object = error_model_class(path,poly_degree)

        self.poly_degree = poly_degree
            
        #safe pickled model as class instance
        self.model_time_intern = pickle.load( open( "time_model_saved.p", "rb" ) )
        self.model_error_intern = pickle.load( open( "error_model_saved.p", "rb" ) )

    def predict_this(self,maximum_time = 400,recent_points_in_cloud = 107000,number_of_objects = 4, iterstart = 20, iterend = 60):
        
        iter_range = range(iterstart,iterend)

        x_iter_to_points = pd.DataFrame()
        for y in iter_range:
            data = {'time':[maximum_time], 'iterations':[y], 'number of objects':[number_of_objects]} 
            temp_df = pd.DataFrame(data)
            x_iter_to_points = pd.concat([x_iter_to_points,temp_df])

        #get corresponding points of the cloud corresponding to the "max_time" and iteration
        polynomial_features2= PolynomialFeatures(degree=self.poly_degree)
        poly_iter_to_points = polynomial_features2.fit_transform(x_iter_to_points)
        iter_to_points = self.model_time_intern.predict(poly_iter_to_points)

        #pack into dataframe, contains now iteration, points that will take the max_time, number of objects
        ratio = iter_to_points/recent_points_in_cloud

        #deal with lines where downsampling ratio is higher than 1 and set them on 1
        for n, i in enumerate(ratio):
            if i > 1:
                ratio[n] = 1
        data = {'downsampling_ratio':ratio,'iterations':iter_range, 'number of objects':number_of_objects} 
        dataframe1 = pd.DataFrame(data) 
        
        #transform the variables into polynomial variables and predict the error
        polynomial_features3= PolynomialFeatures(degree=self.poly_degree)
        poly_errors = polynomial_features3.fit_transform(dataframe1)
        errors = np.round(self.model_error_intern.predict(poly_errors),2)

        dataframe1["error"] = errors
        #print(dataframe1)
        return dataframe1
    def get_best(self,maximum_time = 400,recent_points_in_cloud = 107000,number_of_objects = 4, iterstart = 20, iterend = 60):
        dataframe1 = self.predict_this(maximum_time,recent_points_in_cloud,number_of_objects)
        #print(dataframe1.iloc[dataframe1['error'].idxmin()])
        return dataframe1.iloc[dataframe1['error'].idxmin()]
    

   
#path where the files are located
path_files = "/repos/semantic-object-relations/evaluation/time_analysis_data/*.txt"
#optional: poly degree sets the dimension of the polynomial function
poly_degree = 3


# time and error model combined

#data giving to the model by you in advance
maximum_time = 300
iterstart = 20
iterend = 60
#data coming from the pointcloud
recent_points_in_cloud = 107000
number_of_objects = 12

#create object
prediction_model = time_error_model_class(path_files)
#predict returns a dataframe with the errors from iterstart(start of the Iterations) to iterend
#prediction_model.predict_this(maximum_time, recent_points_in_cloud, number_of_objects, iterstart,iterend)
#get_bet returns the parameter with the lowest predicted error
print(prediction_model.get_best(maximum_time, recent_points_in_cloud, number_of_objects, iterstart,iterend))

print(prediction_model.get_best(300, 100000, 8))

'''
#ERROR MODEL
#INPUT: downsampling_ratio,iterations,number_of_objects
#OUTPUT: average error for a object in the pointcloud
#create the model, init uses pickle if available or else trains a model with the given data at the path_files
model1_error = error_model_class(path_files,poly_degree)

#predict with the model
downsampling_ratio = 0.8
iterations = 40
number_of_objects = 6
model1_error.predict_this(downsampling_ratio,iterations,number_of_objects)

#if the model has to be trained again with new data you can use train
#model1_error.train_this(path_files,poly_degree)

#if wanted the model can be shown with show_model
#number_of_objects_to_visualize = 8
#model1_error.show_model(number_of_objects_to_visualize)


#TIME MODEL
#INPUT: maximum_time,iterations,number_of_objects
#OUTPUT: maximum points of cloud, so that with the given Iterations the algorithm stays under the maximum time

#create the model, init uses pickle if available or else trains a model with the given data at the path_files
model1_time = time_model_class(path_files,poly_degree)

#predict with the model
maximum_time = 400
iterations = 40
number_of_objects = 6
model1_time.predict_this(maximum_time,iterations,number_of_objects)

#if the model has to be trained again with new data you can use train
#model1_time.train_this(path_files,poly_degree)

#if wanted the model can be shown with show_model
#number_of_objects_to_visualize = 8
#model1_time.show_model(number_of_objects_to_visualize)
'''


