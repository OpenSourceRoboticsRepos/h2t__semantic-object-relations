
#include <pcl/io/pcd_io.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <SemanticObjectRelations/Hooks/Log.h>

#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>

#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>


using PointT = pcl::PointXYZRGBL;

// ignores Debug logging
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
    
    pcl::PointCloud<PointT>::Ptr pointcloud(new pcl::PointCloud<PointT>());
    
    // load point cloud
    SR_LOG_INFO << "Loading point cloud from '" << pcdFilename << "' ...";
    if (pcl::io::loadPCDFile<PointT>(pcdFilename, *pointcloud))
    {
        SR_LOG_ERROR << "Could not load PCD file '" << pcdFilename << "'.";
        return -1;
    }
    SR_LOG_VERBOSE << "Done (" << pointcloud->size() << " points).";
    
    
    // EXTRACT OBJECTS
    
    semrel::ShapeExtraction shapeExtraction;

    // optional: set parameters
    shapeExtraction.setMaxIterations(100);
    shapeExtraction.setDistanceThreshold(5.0);
    shapeExtraction.setMinInlierRate(0.7);
    shapeExtraction.setOutlierRate(0.00125);
    
    shapeExtraction.setConcurrencyEnabled(true);
    
    // run extraction
    SR_LOG_IMPORTANT << "Running shape extraction ...";
    semrel::ShapeExtractionResult shapexResult = shapeExtraction.extract(*pointcloud);
    SR_LOG_INFO << "Done.";
    
    semrel::ShapeSet shapes = shapexResult.getShapeSet();
    
    SR_LOG_IMPORTANT << "Extracted shapes: " << shapes;
    
    
    // SUPPORT ANALYSIS
    
    semrel::SupportAnalysis supportAnalysis;
    supportAnalysis.setGravityVector(- Eigen::Vector3f::UnitZ());
    supportAnalysis.setContactMargin(10);
    supportAnalysis.setVertSepPlaneAngleMax(10);
    supportAnalysis.setSupportAreaRatioMin(0.7);
    
    SR_LOG_IMPORTANT << "Performing support analysis ...";
    semrel::SupportGraph supportGraph = supportAnalysis.performSupportAnalysis(shapes);
    SR_LOG_INFO << "Done.";
    
    SR_LOG_IMPORTANT << supportGraph.str();
    semrel::SupportGraph::getGraphvizWriter().write(supportGraph, "support-graph");
    
}


