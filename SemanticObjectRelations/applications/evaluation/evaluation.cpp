#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>
#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>

#include <pcl/io/pcd_io.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include "CommonParameterSet.h"
#include "StrategyParameterSet.h"


#define ABORT() do { std::cerr << "Abort." << std::endl; return -1; } while(false)


int main(int argc, const char* argv[])
{
    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::INFO);
    
    if (argc < 5)
    {
        std::cout << "Usage: " << argv[0] 
                  << " labeled-pointcloud.pcd output_graph_name params-common.txt params-strategy.txt" << std::endl;
        return 1;
    }
    
    // pcd file input point cloud
    std::string pcdFilename = argv[1];
    // output graph name
    std::string outputGraphName = argv[2];
    // common parameters file
    std::string commonParamsFilename = argv[3];
    // strategy parameter sets file
    std::string strategyParamSetsFilename = argv[4];
    
    
    // load parameters
    
    CommonParameterSet commonParams;
    std::vector<StrategyParameterSet> strategyParamSets;
    try
    {
        std::cout << "Loading common parameters from '" << commonParamsFilename << "' ..." << std::endl;
        commonParams = CommonParameterSet::loadParameterSet(commonParamsFilename);
        
        std::cout << "Loading strategy parameters from '" << strategyParamSetsFilename << "' ..." << std::endl;
        strategyParamSets = StrategyParameterSet::loadParameterSets(strategyParamSetsFilename);
    }
    catch(ParameterParsingError& e)
    {
        std::cerr << "Error while loading parameters:\n" << e.what() << std::endl;
        ABORT();
    }
    
    std::cout << commonParams << std::endl;
    std::cout << strategyParamSets << std::endl;
        
    return 0;
    
    // load point cloud
    std::cout << "Loading point cloud from '" << pcdFilename << "' ..." << std::endl;
    
    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(pcdFilename, *pointcloud))
    {
        std::cerr << "Could not load PCD file '" << pcdFilename << "'." << std::endl;
        ABORT();
    }
    
    std::cout << "Loaded point cloud with " << pointcloud->size() << " points." << std::endl;;
    
    
    // run shape extraction
    
    // extract objects
    semrel::ShapeExtraction shapeExtraction;
    shapeExtraction.setMaxIterations(100);
    shapeExtraction.setDistanceThreshold(5.0);
    shapeExtraction.setMinInlierRate(0.7f);
    shapeExtraction.setOutlierRate(0.00125f);
    shapeExtraction.setConcurrencyEnabled(true);
    
    std::cout << "Running shape extraction ..." << std::endl;;
    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
    std::cout << "Extracted shapes: " << shapexResult.objects << std::endl;;
    
    
    // RUN SUPPORT ANALYSIS FOR DIFFERENT PARAMETERS
    
    semrel::SupportAnalysis supportAnalysis;
    
    for (StrategyParameterSet& ep : strategyParamSets)
    {
        // analyze support relations
        supportAnalysis.setContactMargin(ep.getAngleMax());
        supportAnalysis.setVertSepPlaneAngleMax(ep.getVerticalSepplaneSupport());
        supportAnalysis.setUncertaintyDetectionEnabled(ep.getUncertaintyDetection());
        
        supportAnalysis.setGravityVector(- Eigen::Vector3f::UnitZ());
        supportAnalysis.setSupportAreaRatioMin(0.7);
        
        std::cout << "Performing support analysis ..." << std::endl;
        semrel::SupportGraph supportGraph = supportAnalysis.performSupportAnalysis(shapexResult.objects);
        
        std::cout << "Support graph: " << supportGraph << std::endl;

        // write a png file of the support graph
        //semrel::SupportGraph::getGraphvizWriter().write(supportGraph, graphOutputFilename);
    }
    
    return 0;
}


