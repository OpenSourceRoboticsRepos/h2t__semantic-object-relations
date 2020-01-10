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
    std::string pcdFilename = "segmented-point-cloud.pcd";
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
    remove( "errors.txt" );
    //file to write csv gets opened
    std::ofstream outFile("errors.txt",std::ios_base::out | std::ios_base::app);

    //loop for iterations
    for(int iteration= 1;iteration<=5; iteration++){
        //bad style with const size of 100
        std::vector<int> errorsum(100);
        //loop for amout of runs for each iteration, more -> better smoothed
        int repeats = 4;
        int run = 1;
        for(int i= 1; i<=repeats;i++){

            // extract objects
            semrel::ShapeExtraction shapeExtraction;
            shapeExtraction.setMaxIterations(iteration);
            shapeExtraction.setDistanceThreshold(5.0);
            shapeExtraction.setMinInlierRate(0.7f);
            shapeExtraction.setOutlierRate(0.00125f);
            shapeExtraction.setConcurrencyEnabled(true);

            std::cout << "Running shape extraction ..." << std::endl;;
            semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
            std::cout << "Extracted shapes: " << shapexResult.objects << std::endl;;

            //coverage = numInliers / points.size(), so number of Inliners divided by all liners
            // error =  errorSum / points.size(), where errorSum += pointError <= maxError, so error = the sum of all  points out of maxError  divided by all points

            //bad style to fill array with run
            run = 1;
            for (auto const& pair : shapexResult.extractionInfo)
            {
                uint32_t id = pair.first;
                semrel::RansacResultInfo const& info = pair.second;
                std::cout << "[" << id << "]: Error: " << info.error << " , coverage: " << info.coverage << "\n";
                //error gets written into the file errors as floats

                //sums up the repeats
                errorsum[run]+= (int)info.error;
                run++;
            }
        }
        //write errorsums into file
        for(int a = 1; a<run;a++){
            //each sum gets divided by the amout of repeats
            outFile << errorsum[a]/repeats;
            //ifnot the las element of the row, a comma separates the numbers
            if(a!=run-1){
                outFile<<",";
            }
            outFile.flush();
        }

    outFile << "\n";

    }

    return 0;
}

/*if(i != repeats){
          outFile << ",";
        }else{
            outFile << ";";
        }*/
