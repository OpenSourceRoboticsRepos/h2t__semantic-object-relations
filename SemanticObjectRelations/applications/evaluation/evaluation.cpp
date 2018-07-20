#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>
#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>

#include <pcl/io/pcd_io.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include "EvaluationParameters.h"

int main(int argc, const char* argv[])
{
    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::INFO);
    
    if (argc < 3)
    {
        std::cout << "Usage: " << argv[0] 
                  << " labeled-pointcloud.pcd output_graph_name parameters.txt" << std::endl;
        return 1;
    }
    
    // pcd file input point cloud
    std::string pcdFilename = argv[1];
    // output graph name
    std::string outputGraphName = argv[2];
    // parameter set file
    std::string parameterFilename = argv[3];
    
    std::cout << "Loading parameters from '" << parameterFilename << "' ..." << std::endl;
    std::vector<EvaluationParameters> parameterSets;
    try
    {
        parameterSets = EvaluationParameters::loadParameters(parameterFilename);
    }
    catch(ParameterParsingError& e)
    {
        std::cerr << "Error while loading parameters from file '" << parameterFilename << "':\n"
                  << e.what();
        std::cerr << "Abort.";
        return 1;
    }
    std::cout << "Loaded " << parameterSets.size() << " parameter sets: \n" 
              << parameterSets << std::endl;
    
    return 0;
    
    
    // load point cloud
    std::cout << "Loading point cloud from '" << pcdFilename << "' ..." << std::endl;
    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(pcdFilename, *pointcloud))
    {
        std::cout << "Could not load PCD file '" << pcdFilename << "'." << std::endl;;
        return -1;
    }
    std::cout << "Loaded point cloud with " << pointcloud->size() << " points." << std::endl;;
    
    // extract objects
    semrel::ShapeExtraction shapeExtraction;
    shapeExtraction.setMaxIterations(100);
    shapeExtraction.setDistanceThreshold(5.0);
    shapeExtraction.setMinInlierRate(0.7);
    shapeExtraction.setOutlierRate(0.00125);
    shapeExtraction.setConcurrencyEnabled(true);
    
    std::cout << "Running shape extraction ..." << std::endl;;
    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
    std::cout << "Extracted shapes: " << shapexResult.objects << std::endl;;
    
    // analyze support relations
    semrel::SupportAnalysis supportAnalysis;
    supportAnalysis.setGravityVector(- Eigen::Vector3f::UnitZ());
    supportAnalysis.setContactMargin(10);
    supportAnalysis.setVertSepPlaneAngleMax(10);
    supportAnalysis.setSupportAreaRatioMin(0.7);
    
    std::cout << "Performing support analysis ..." << std::endl;
    semrel::SupportGraph supportGraph = supportAnalysis.performSupportAnalysis(shapexResult.objects);
    
    std::cout << "Support graph: " << supportGraph << std::endl;
    
    // write a png file of the support graph
    //semrel::SupportGraph::getGraphvizWriter().write(supportGraph, graphOutputFilename);

    return 0;
}


