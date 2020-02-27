#input: points of the cloud, number of objects, maximum time or desired error
#output: downsampling_ratio, maximum iterations, predicted error

#given functions    f1(points of cloud, iterations, number of objects) = needed time
#                   f2(downsampling_ratio, iterations, number of objects) = average error for each object

#points of cloud:       x_0
#number of objects:     x_1
#downsampling_ratio:    x_3
#error:                 x_4
#iterations:            x_5

#max time:              y_0         -is given
#max iterations:        y_1         -shall be small
#predicted error        y_2         -will be calculated, must be small

#   1.  form f1 to term with max_points of cloud and max_iterations 
#   2.  calculate points of pointcloud to downsampling ratio    -> f3(iterations) = downsampling_ratio
#   3.  put these in f2 and minimize the error, this is a 3D quadratic problem     
#       , because downsampling_ratio and iterations are connected there is one Nebenbedingung, while searching for the error minimum
#             -> f3 into f2 and find the minimum for error
#   4.  check the result easily by putting the result in f1




