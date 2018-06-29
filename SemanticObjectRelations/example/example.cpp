#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>
#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>

#include <pcl/io/pcd_io.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>



// ignores Debug logging
// TODO: This should not be necessary. A log level should be configurable
//     e.g. semral::LogInterface::setLogLevel(LogLevel::INFO);
//     Then everything below INFO will not be logged.
class FilterStdLog : public semrel::StdLog
{
public:
    using semrel::StdLog::StdLog;
    virtual void log(semrel::LogMetaInfo info, const std::string& message) override
    {
        switch(info.level)
        {
            case semrel::LogLevel::DEBUG:
            //    return; // ignore, i.e. filter out
            default:
                StdLog::log(info, message);
        }
    }
};



int main(int argc, const char* argv[])
{
    // set log implementation
    semrel::LogInterface::setImplementation(std::make_shared<FilterStdLog>());
    
    // pcd file with example point cloud
    std::string pcdFilename = "segmented-point-cloud.pcd";
    if (argc > 1)
    {
        pcdFilename = argv[1];
    }
    // output filename
    std::string graphOutputFilename = "support-graph";
    if (argc > 2)
    {
        graphOutputFilename = argv[2];
    }
    
    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointcloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    
    // load point cloud
    SR_LOG_INFO << "Loading point cloud from '" << pcdFilename << "' ...";
    if (pcl::io::loadPCDFile<pcl::PointXYZRGBL>(pcdFilename, *pointcloud))
    {
        SR_LOG_ERROR << "Could not load PCD file '" << pcdFilename << "'.";
        return -1;
    }
    SR_LOG_VERBOSE << "Done (" << pointcloud->size() << " points).";
    
    
    // extract objects
    semrel::ShapeExtraction shapeExtraction;
    shapeExtraction.setMaxIterations(100);
    shapeExtraction.setDistanceThreshold(5.0);
    shapeExtraction.setMinInlierRate(0.7);
    shapeExtraction.setOutlierRate(0.00125);
    shapeExtraction.setConcurrencyEnabled(true);
    
    SR_LOG_IMPORTANT << "Running shape extraction ...";
    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
    SR_LOG_INFO << "Done.";
    
    semrel::ShapeSet shapes = shapexResult.getShapeSet();
    SR_LOG_IMPORTANT << "Extracted shapes: " << shapes;
    

    // analyze support relations
    semrel::SupportAnalysis supportAnalysis;
    supportAnalysis.setGravityVector(- Eigen::Vector3f::UnitZ());
    supportAnalysis.setContactMargin(10);
    supportAnalysis.setVertSepPlaneAngleMax(10);
    supportAnalysis.setSupportAreaRatioMin(0.7);
    
    SR_LOG_IMPORTANT << "Performing support analysis ...";
    semrel::SupportGraph supportGraph = supportAnalysis.performSupportAnalysis(shapes);
    SR_LOG_INFO << "Done.";
    
    SR_LOG_IMPORTANT << supportGraph.str();
    // writes a png file of the support graph
    semrel::SupportGraph::getGraphvizWriter().write(supportGraph, graphOutputFilename);

    return 0;
}


