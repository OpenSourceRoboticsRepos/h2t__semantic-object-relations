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


int main(int argc, const char* argv[])
{
    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::INFO);

    // pcd file with example point cloud
    std::string pcdFilename = "pointclouds/R3.pcd";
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



    //file must be deleted, if excisting before creating new
    //remove(pcdFilename.substr(12,2));
    //file to write csv gets opened
    std::ofstream outFile(pcdFilename.substr(12,2),std::ios_base::out | std::ios_base::app);

    //loop for iterations
    for(int iteration= 15;iteration<=40; iteration++){
        //bad style with const size of 100
        std::vector<int> errorsums(100);
        auto iteration_time = 0;
        //loop for amout of runs for each iteration, more -> better smoothed
        int repeats = 5;
        int run = 1;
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
            std::cout << "time for >" << iteration << "< iterations: " << elapsed.count() << '\n';
            //iteration time gets added the times up of repeats and divide by repeats before writing into file
            iteration_time += elapsed.count();

            //coverage = numInliers / points.size(), so number of Inliners divided by all liners
            // error =  errorSum / points.size(), where errorSum += pointError <= maxError, so error = the sum of all  points out of maxError  divided by all points

            //bad style to fill array with run, each run stands for one object
            run = 1;
            for (auto const& pair : shapexResult.extractionInfo)
            {
                uint32_t id = pair.first;
                semrel::RansacResultInfo const& info = pair.second;
                std::cout << "[" << id << "]: Error: " << info.error << " , coverage: " << info.coverage << "\n";
                //error gets written into the file errors as floats

                //sums up the repeats
                errorsums[run]+= (int)info.error;
                run++;
            }
        }
        //write errorsums into file
        for(int a = 1; a<run;a++){
            //each sum gets divided by the amout of repeats
            outFile << errorsums[a]/repeats;
            //if it is not the last element of the row, a comma separates the numbers
            if(a!=run-1){
                outFile<<",";
            }
            outFile.flush();
        }
        //average time gets written into file
    outFile << ","<< iteration_time/repeats;
    outFile << "\n";

    } //loop for iterations ends here

    return 0;
}

/*if(i != repeats){
          outFile << ",";
        }else{
            outFile << ";";
        }*/
