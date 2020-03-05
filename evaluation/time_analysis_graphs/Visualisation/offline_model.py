
#This Script calculates the needed downsamppling without needing the actual model, >>no library is needed<<

#input: points of the cloud, number of objects, maximum time or desired error
#output: downsampling_ratio, maximum iterations, predicted error

#given functions    f1(points of cloud, iterations, number of objects) = needed time
#                   f2(downsampling_ratio, iterations, number of objects) = average error for each object

#points of cloud:       x_0
#iterations:            x_1
#number of objects:     x_3
#error:                 x_4
#downsampling_ratio:    x_5

#max time:              y_0         -is given
#max iterations:        y_1         -shall be small
#predicted error        y_2         -will be calculated, must be small

#   1.  form f1 to term with "max_points of cloud" and "max_iterations"
#   2.  calculate "points of pointcloud" to "downsampling ratio"    -> f3(iterations) = downsampling_ratio
#   3.  put these in f2 and minimize the error, this is a 3D quadratic problem     
#       , because downsampling_ratio and iterations are connected there is one Nebenbedingung, while searching for the error minimum
#             -> f3 into f2 and find the minimum for error
#   4.  check the result easily by putting the result in f1

import math
import numpy as np
import matplotlib.pyplot as plt


#["points of cloud", "iterations", "number of objects"]
time_params = {'a0': 0.0, 'a1': -0.0006, 'a2': -2.6701, 'a3': -0.0165, 'a4': -0.0, 'a5': 0.0001, 'a6': 0.0002, 'a7': -0.0411, 'a8': 0.3351, 'a9': -0.4447}
#["downsampling_ratio", "iterations", "number of objects"]
error_params = {'a0': 0.0, 'a1': -8.8313, 'a2': -0.1766, 'a3': 0.0, 'a4': 466.2931, 'a5': 4.5458, 'a6': -97.1439, 'a7': 0.2187, 'a8': -1.9421, 'a9': 0.0}

#input: dict with the parameter: p, variables: x0,x1,x2
def quadratic_function(p,x0,x1,x2):
    result = p["a0"] + p["a1"] * x0 +p["a2"] * x1 +p["a3"] * x2 +p["a4"] * x0 *x0 +p["a5"] * x0* x1 +p["a6"] * x0 * x2 +p["a7"] * x1 * x1 +p["a8"] * x1* x2 +p["a9"] * x2* x2
    return result

#input: dict with the parameter: p, variables: x1(iterations),x2(number of objects),y(needed time)
def quadratic_formula_x0(p,x1,x2,y):
    if(p["a4"]==0):
        result = y -(p["a0"]+p["a2"]*x1+p["a3"]*x2+p["a7"]*x1*x1+p["a8"]*x1*x2+p["a9"]*x2*x2)
        result = result / (p["a1"]+p["a5"]*x1+p["a6"]*x2)
    else:
        v1 = p["a4"]
        v2 = p["a1"] + p["a6"]*x2 
        v3 = p["a0"] + p["a3"] * x2+p["a9"]*x2*x2 -y
        result = -(v2 + p["a5"]*x1) + math.sqrt((v2+p["a5"]*x1)*(v2+p["a5"]*x1) - (4*v1*(v3+p["a2"]*x1 +p["a7"]*x1*x1 + p["a8"]*x1 *x2)))
        result = result / (2*v1)
    return result


points_of_cloud_incoming = 200000
points_of_cloud_outgoing = 1
downsampling_ratio = 0.5
iterations = 20
number_of_objects = 11

#print("time needed: " +str(quadratic_function(time_params, points_of_cloud_incoming,iterations,number_of_objects)))
print("--------")
print("error: "+ str(quadratic_function(error_params, downsampling_ratio,iterations,number_of_objects)))

#calculates the points the cloud should have to be calculated in the maximum time; iterations is the variable
#print(quadratic_formula_x0(time_params, 40,6,350))

downsampling_ratio_row = np.arange(2.5, 2.8, 0.05).tolist()
#downsampling_ratio_row = np.arange(10, 60, 2).tolist()


print(quadratic_function(error_params,2.5, 50, 11))

if(1==1):
    results = []


    for i in range(1,len(downsampling_ratio_row)):
        results.append(quadratic_function(error_params,downsampling_ratio_row[i], iterations, number_of_objects))

    #for i in range(1,len(downsampling_ratio_row)):
    #    results.append(quadratic_function(time_params,points_of_cloud_incoming, downsampling_ratio_row[i], number_of_objects))

    plt.plot(results)
    plt.show()