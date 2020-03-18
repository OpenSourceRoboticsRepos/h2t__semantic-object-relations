/// This script creates a file named "errors.txt" which contains information about runtime evaluation for the RANSAC alogrithm
/// this script will need about 0.5seconds * repeats * iteration_end * downsampling_end


//Amout of repeats for each Iteration
#define repeats 30 //default 30

#define iteration_start 5 //default 5
#define iteration_end 60 //default 60

//leafsize for one Voxel, the higher the more downsampling. (see:http://docs.pointclouds.org/1.8.1/classpcl_1_1_voxel_grid.html#details)
#define activate_downsampling true
#define leafsize_start 1 //default 1
#define leafsize_end 5  //default 5
//leafsizestep has to be int
#define leafsize_step 0.5 //default 1

//mean time in seconds for one loop to estimate needed time, default = 0.6sec
#define mean_time 0.6

//always true
#define nightrun true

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

//libary for downsampling
#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>
#include <pcl/filters/voxel_grid.h>

//files to create the evaluation
std::string filenames[] = {"pointclouds/R8.pcd","pointclouds/R7.pcd"}; //
//names the evaluation files will get
std::string filenames_out[] = {"R8_v1.txt","R7_v1.txt"}; //

//list for getting the time of downsampling
std::vector<std::string> listofTimes;

std::string downsample_pcd(float leafsize, std::string filename_to_sample)
{
  pcl::PCLPointCloud2::Ptr cloud (new pcl::PCLPointCloud2 ());
  pcl::PCLPointCloud2::Ptr cloud_filtered (new pcl::PCLPointCloud2 ());

  // Fill in the cloud data
  pcl::PCDReader reader;
  // Replace the path below with the path where you saved your file
  reader.read (filename_to_sample, *cloud);

  std::cerr << "PointCloud before filtering: " << cloud->width * cloud->height
       << " data points (" << pcl::getFieldsList (*cloud) << ").";


  auto start = std::chrono::steady_clock::now();
  // Create the filtering object
  pcl::VoxelGrid<pcl::PCLPointCloud2> sor;
  sor.setInputCloud (cloud);
  sor.setLeafSize (leafsize, leafsize, leafsize);
  sor.filter (*cloud_filtered);
  auto end = std::chrono::steady_clock::now();

  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "time for downsampling with leafsize >" << leafsize << "< is: " << elapsed.count() << "ms \n";

  //delete
  listofTimes.push_back(std::to_string(cloud->width * cloud->height));
  listofTimes.push_back(",");
  listofTimes.push_back(std::to_string(cloud_filtered->width * cloud_filtered->height));
  listofTimes.push_back(",");
  listofTimes.push_back(std::to_string(elapsed.count()));
  listofTimes.push_back(",");

  std::cerr << "PointCloud after filtering: " << cloud_filtered->width * cloud_filtered->height
       << " data points (" << pcl::getFieldsList (*cloud_filtered) << ").";

  pcl::PCDWriter writer;
  std::string filename_sampled = filename_to_sample + "downsampled.pcd";
  writer.write (filename_sampled, *cloud_filtered,Eigen::Vector4f::Zero (), Eigen::Quaternionf::Identity (), false);

  //instead of the filename here could directly the pointcloud be transfered
  return (filename_sampled);
}


int main(int argc, const char* argv[])
{

    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::INFO);


    //documentation-file must be deleted, if excisting before creating new
    try{
        remove("errors.txt");
    }
    catch(...){

    }
    int extracted_shapes;
    std::string pcdFilename;

    //loop through files
    for(int files_index =0;files_index<=int(sizeof(filenames));files_index++){
        //loop through leafsize
        for(double leafsize =leafsize_start;leafsize<=leafsize_end;leafsize=leafsize+leafsize_step){
            pcdFilename = filenames[files_index]; //nightrun
            std::string filename_downsampled = pcdFilename;
            if(activate_downsampling==true){
                //downsample pointcloud
                filename_downsampled = downsample_pcd(leafsize, pcdFilename);
            }

            // load point cloud
            std::cout << "Loading point cloud from '" << filename_downsampled << "' ..." << std::endl;
            pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
            if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(filename_downsampled, *pointcloud))
            {
                std::cout << "Could not load PCD file '" << filename_downsampled << "'." << std::endl;;
                return -1;
            }
            std::cout << "Loaded point cloud with " << pointcloud->size() << " points." << std::endl;;
            //safe number of points to write into file later later
            int pointcloud_size = pointcloud->size();

            //file to write csv gets opened
            std::ofstream outFile(filenames_out[files_index],std::ios_base::out | std::ios_base::app);

            //loop for iterations
            for(int iteration= iteration_start;iteration<=iteration_end; iteration++){

                auto iteration_time = 0;
                int number_of_objects;
                double sum_of_errors = 0;
                double sum_of_std = 0;


                std::vector<std::vector<double>> all_errors;
                //loop for repeating the algorithm to see the variance between the runs

                // extract objects
                semrel::ShapeExtraction shapeExtraction;
                shapeExtraction.useRandomSeed(true);
                shapeExtraction.setMaxIterations(iteration);
                shapeExtraction.setDistanceThreshold(5.0);
                shapeExtraction.setMinInlierRate(0.7f);
                shapeExtraction.setOutlierRate(0.00125f);
                shapeExtraction.setConcurrencyEnabled(true);

                for(int i= 1; i<=repeats;i++)
                {
                    std::vector<double>& object_errors = all_errors.emplace_back();

                    //time measurement. Info for the clock: Generally one should just use std::chrono::steady_clock or std::chrono::system_clock directly
                                                            //instead of std::chrono::high_resolution_clock: use steady_clock for duration measurements,
                                                            //and system_clock for wall-clock time.
                    auto start = std::chrono::steady_clock::now();
                    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
                    auto end = std::chrono::steady_clock::now();

        /*
                    //get data of the objects
                    for (auto& object : shapexResult.objects)
                    {
                        std::cout << "\n ID: [" << object->getID() << "]";

                        //check if it is a box object to get objectspecific data
                        if (auto* box = dynamic_cast<semrel::Box*>(object.get()))
                        {
                            //std::cout << "Box: "<< box->getAxes();
                            std::cout << "Box: "<< box->getAxes();
                        }
                    }

                    std::cout << "Extracted shapes: " << shapexResult.objects << std::endl;;
        */
                    extracted_shapes = size(shapexResult.objects);
                    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
                    std::cout << "time for >" << iteration << "< iterations: " << elapsed.count() << "ms \n";
                    //iteration time gets added the times up of repeats and divide by repeats before writing into file

                    //delete
                    listofTimes.push_back(std::to_string(elapsed.count()));
                    listofTimes.push_back("\n");

                    iteration_time += elapsed.count();

                    //give a estimated time
                    int time =(( mean_time * (repeats-i)+ repeats *(iteration_end-iteration) )/60)+1;
                    if(activate_downsampling==true){
                        time +=repeats * (iteration_end-iteration_start) * (leafsize_end-leafsize)*mean_time/60;
                    }
                    std::cout <<"estimated time left:" <<time <<"min \n";

                    for (auto const& pair : shapexResult.extractionInfo)
                    {
                        uint32_t id = pair.first;
                        semrel::RansacResultInfo const& info = pair.second;
                        std::cout << "[" << id << "]: Error: " << info.error << " , coverage: " << info.coverage << "\n";
                        bool found_solution = info.error < std::numeric_limits<float>::max();
                        if (found_solution)
                        {
                            object_errors.push_back(info.error);
                        }
                        else
                        {
                            object_errors.push_back(100.0);
                        }
                    }
                }//repeats loop ends here

                //the mean for every object gets calculated by adding all errors of the repeats
                number_of_objects = 0;
                for (std::vector<double>& object_errors : all_errors)
                {
                    number_of_objects = std::max(number_of_objects, (int)object_errors.size());
                }
                std::vector<double> mean(number_of_objects);
                std::vector<double> variance(number_of_objects);
                std::vector<double> std(number_of_objects);

                // mean
                for (std::vector<double>& object_errors : all_errors)
                {
                    for (int object_index = 0; object_index < (int)object_errors.size(); object_index++)
                    {
                        mean[object_index] += object_errors[object_index] / repeats;
                    }

                }

                // variance
                for (std::vector<double>& object_errors : all_errors)
                {
                    for (int object_index = 0; object_index < (int)object_errors.size(); object_index++)
                    {
                        double diff_error = object_errors[object_index] - mean[object_index];
                        variance[object_index] += diff_error * diff_error / repeats;
                    }
                }
                // stddev
                for (int object_index = 0; object_index < number_of_objects; object_index++)
                {
                    std[object_index] = sqrt(variance[object_index]);
                }

                //the first rows of the file contains information about the file

                if(leafsize==leafsize_start&&iteration==iteration_start ){
                    outFile << "measured on: " << pcdFilename <<",";
                    outFile << "Originally points: " << pointcloud_size << " points,";
                    outFile << "Extracted shapes:" << extracted_shapes <<",";
                    outFile << "repeats for each iterations: " << repeats << "\n";

                    outFile << "leafsize,points of cloud,iterations,";
                    for(int objects = 1;objects<=number_of_objects;objects++){
                        outFile << "ObjectNr" << objects << ",";
                        outFile.flush();
                    }
                    for(int objects = 1;objects<=number_of_objects;objects++){
                        outFile << "VarianceNr" << objects << ",";
                        outFile.flush();
                    }
                    outFile << "sum of errors,sum of variances(std),time\n";

                }
                //write mean of errors into file
                for(int a = 0; a<number_of_objects;a++){
                    //write iteration and leafsize into File
                    if(a==0){
                        if(activate_downsampling==false){
                            outFile << "0" << "," << pointcloud_size << "," << iteration << ",";
                        }else{
                            outFile << leafsize << "," << pointcloud_size << ","<< iteration << ",";
                        }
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
                for(int a = 0; a<number_of_objects;a++){
                    outFile << std[a];
                    sum_of_std += std[a];
                    //if it is not the last element of the row, a comma separates the numbers
                    if(a!=number_of_objects-1){
                        outFile<<",";
                    }
                    outFile.flush();
                }
                //sums get written into File
                outFile << "," << sum_of_errors;
                outFile << "," << sum_of_std;

                //average time gets written into file
                outFile << ","<< iteration_time/repeats;

                outFile << "\n";


            } //loop for iterations ends here
        if(activate_downsampling==false){
                //to stop the for loop for leafsize it gets set on the leafsize_end+1
                leafsize = leafsize_end+1;
             }
        for (auto v : listofTimes){
               std::cout << v;
        }
    } //loop for leavesize ends here

    }



    return 0;
}


