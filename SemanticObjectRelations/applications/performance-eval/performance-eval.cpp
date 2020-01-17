/*
#include <iostream>
using namespace std;

void main( void )
{
 char name[50 ];
  cout << "Wie ist Dein Name ?: " ;
  cin >> name;
  cout << "Hallo, " << name << endl;
}
*/


#include <iostream>
#include <fstream>

#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>
#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>

#include <pcl/io/pcd_io.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <vector>
#include <cmath>

#define repeats 5
#define iterations_start 5
#define iteration_end 50



int main(int argc, const char* argv[])
{
    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::INFO);

    // pcd file with example point cloud
    std::string pcdFilename = "pointclouds/VP.pcd";
    if (argc > 1)
    {
        pcdFilename = argv[1];
    }

    // load point cloud
    std::cout << "Loading point cloud from '" << pcdFilename << "' ..." << std::endl;
    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(pcdFilename, *pointcloud))
    {
        std::cout << "Could not load PCD file '" << pcdFilename << "'." << std::endl;;
        return -1;
    }
    std::cout << "Loaded point cloud with " << pointcloud->size() << " points." << std::endl;;

    int pointcloud_size = pointcloud->size();

    //file must be deleted, if excisting before creating new
    remove("errors.txt");
    //file to write csv gets opened
    std::ofstream outFile("errors.txt",std::ios_base::out | std::ios_base::app);

    //loop for iterations
    for(int iteration= iterations_start;iteration<=iteration_end; iteration++){
        //bad style with const size of 100
        std::vector<int> errorsums(100);
        auto iteration_time = 0;
        int number_of_objects;
        int sum_of_errors = 0;
        int sum_of_variances = 0;

        //dynamic would be better, than maximum of 50 objects times repeats
        std::vector<int> all_errors(50*repeats);
        int run = 1;
        //loop for repeating the algorithm to see the variance between the runs
        for(int i= 1; i<=repeats;i++){

            // extract objects
            semrel::ShapeExtraction shapeExtraction;
            shapeExtraction.setMaxIterations(iteration);
            shapeExtraction.setDistanceThreshold(5.0);
            shapeExtraction.setMinInlierRate(0.7f);
            shapeExtraction.setOutlierRate(0.00125f);
            shapeExtraction.setConcurrencyEnabled(true);

            //time measurement. Info for the clock: Generally one should just use std::chrono::steady_clock or std::chrono::system_clock directly
                                                    //instead of std::chrono::high_resolution_clock: use steady_clock for duration measurements,
                                                    //and system_clock for wall-clock time.
            std::cout << "Running shape extraction ..." << std::endl;;

            auto start = std::chrono::steady_clock::now();
            semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
            auto end = std::chrono::steady_clock::now();

            std::cout << "Extracted shapes: " << shapexResult.objects << std::endl;;

            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            std::cout << "time for >" << iteration << "< iterations: " << elapsed.count() << "ms \n";
            //iteration time gets added the times up of repeats and divide by repeats before writing into file
            iteration_time += elapsed.count();

            //coverage = numInliers / points.size(), so number of Inliners divided by all liners
            // error =  errorSum / points.size(), where errorSum += pointError <= maxError, so error = the sum of all  points out of maxError  divided by all points


            for (auto const& pair : shapexResult.extractionInfo)
            {
                uint32_t id = pair.first;
                semrel::RansacResultInfo const& info = pair.second;
                std::cout << "[" << id << "]: Error: " << info.error << " , coverage: " << info.coverage << "\n";
                //error gets written into the file errors as floats
                //errorsums[run]+= (int)info.error;
                all_errors[run] = (int)info.error;
                run++;

            }
        }//repeats loop ends here

        //Varianz and mean
        number_of_objects = run/repeats;
        std::vector<int> mean(100);
        std::vector<int> variance(100);

        //x_mean is the current object
        int x_mean = 1;

    //mean
        //the mean for every object gets calculated by adding all errors of the repeats
        while(x_mean<=number_of_objects){
            for(int f = x_mean; f <=run-1; f += number_of_objects){
                mean[x_mean] +=all_errors[f];
            }
            x_mean +=1;
        }
        //final mean by dividing the sum of errors by repeats
        for(int i=1;i<=number_of_objects;i++){
            mean[i] = mean[i]/repeats;
        }

    //variance
        x_mean =1;
        while(x_mean<=number_of_objects){
            for(int f = x_mean; f <=run-1; f += number_of_objects){
                variance[x_mean] +=(all_errors[f]-mean[x_mean])*(all_errors[f]-mean[x_mean]);
            }
            x_mean +=1;
        }
        //final variance by dividing the sum of errors by repeats
        for(int i=1;i<=number_of_objects;i++){
            variance[i] = sqrt(variance[i]/repeats);
        }

        //the first rows of the file contains information about the file



        if(iteration==iterations_start){
            outFile << "measured on: " << pcdFilename <<",";
            outFile << "Extracted shapes: " << pointcloud_size << " points,";
            outFile << "repeats for each Iteration: " << repeats << "\n";

            outFile << "iteration,";
            for(int objects = 1;objects<=number_of_objects;objects++){
                outFile << "ObjectNr" << objects << ",";
                outFile.flush();
            }
            for(int objects = 1;objects<=number_of_objects;objects++){
                outFile << "VarianceNr" << objects << ",";
                outFile.flush();
            }
            outFile << "sum of errors, sum of variances, time \n";

        }
        //write mean of errors into file
        for(int a = 1; a<=number_of_objects+1;a++){
            //write iteration into File
            if(a==1){
                outFile << iteration << ",";
            }
            outFile << mean[a];
            sum_of_errors += mean[a];
            //if it is not the last element of the row, a comma separates the numbers
            if(a!=number_of_objects){
                outFile<<",";
            }

            outFile.flush();
        }
        //write variances into file
        for(int a = 1; a<=number_of_objects;a++){
            outFile << variance[a];
            sum_of_variances += variance[a];
            //if it is not the last element of the row, a comma separates the numbers
            if(a!=number_of_objects){
                outFile<<",";
            }
            outFile.flush();
        }
        //sums get written into File
        outFile << "," << sum_of_errors;
        outFile << "," << sum_of_variances;

        //average time gets written into file
        outFile << ","<< iteration_time/repeats;

        outFile << "\n";

    } //loop for iterations ends here

    return 0;
}

