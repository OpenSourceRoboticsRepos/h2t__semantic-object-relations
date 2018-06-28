#include "ShapeExtraction.h"

#include <future>

#include <SemanticObjectRelations/Hooks/Log.h>


using namespace semrel;

ShapeExtractionVisualizerInterfacePtr ShapeExtraction::visualizer(
        new ShapeExtractionVisualizerInterface());

void ShapeExtraction::setVisualizer(ShapeExtractionVisualizerInterfacePtr&& visualizer)
{
    ShapeExtraction::visualizer = std::move(visualizer);
}

ShapeExtractionVisualizerInterface& ShapeExtraction::visu()
{
    return *visualizer;
}

ShapeExtraction::ShapeExtraction(float modelErrorThreshold) :
    modelErrorThreshold(modelErrorThreshold)
{
}

ShapeExtractionResult ShapeExtraction::extract(
        const pcl::PointCloud<pcl::PointXYZRGBL>& labeledPointCloud)
{
    PointCloudSegments inputSegments = PointCloudSegments(labeledPointCloud);
    
    std::vector<uint32_t> labels = inputSegments.getLabels();

    SR_LOG_INFO << "=== STARTING SHAPE EXTRACTION ===";
    SR_LOG_INFO << "Point cloud: " << inputSegments.numPoints() << " points in " 
             << inputSegments.numSegments() << " segments.";
    
    
    // start one thread per segment
    
    using RansacTriple = std::tuple<BoxRansac, CylinderRansac, SphereRansac>;
    using RansacResultTriple = std::tuple<RansacResult, RansacResult, RansacResult>;
    
    std::map<uint32_t, std::future<RansacResultTriple>> segmentFutures;
    std::vector<RansacTriple> segmentRansacs;
    
    for (uint32_t label : labels)
    {
        pcl::PointCloud<pcl::PointXYZRGBL>::Ptr segment = inputSegments.getSegment(label);
        
        
        std::launch policy;
        if (enabledConcurrency)
        {
            policy = std::launch::async;
            SR_LOG_VERBOSE << "Starting extraction in segment " << label;
        }
        else
        {
            policy = std::launch::deferred;
            SR_LOG_VERBOSE << "Queuing extraction in segment " << label;
        }
        
        segmentFutures[label] = std::async(policy, [this, segment]()
        {
            // create locals from prototypes
            BoxRansac boxRansac = protoBoxRansac;
            CylinderRansac cylinderRansac = protoCylinderRansac;
            SphereRansac sphereRansac = protoSphereRansac;
            
            RansacResult result1 = boxRansac.fitShape(*segment);
            RansacResult result2 = cylinderRansac.fitShape(*segment);
            RansacResult result3 = sphereRansac.fitShape(*segment);
            
            return std::make_tuple(result1, result2, result3);
        });
    }
    
    SR_LOG_INFO << "Extraction started for all segments";
    
    
    // wait for completion and collect results
    
    ShapeExtractionResult result;
    
    for (uint32_t label : labels)
    {
        // wait for completion
        SR_LOG_VERBOSE << "Waiting for segment " << label << " ...";
        
        RansacResultTriple ransacResults = segmentFutures[label].get();
        
        SR_LOG_VERBOSE << "Segment " << label << " finished.";
        
        
        // collect results
        
        // get shape of smallest error
        RansacResult finalResult;
        finalResult.error = std::numeric_limits<float>::max(); 
        
        auto keepBestResult = [&](RansacResult& result)
        {
            if (result.shape && result.error < finalResult.error)
            {
                finalResult = result;
            }
        };
        
        keepBestResult(std::get<0>(ransacResults));
        keepBestResult(std::get<1>(ransacResults));
        keepBestResult(std::get<2>(ransacResults));
        
        if (finalResult.error >= modelErrorThreshold)
        {
            // "no shape found"
            finalResult.shape = nullptr;
        }
        
        if (finalResult.shape)
        {
            finalResult.shape->setID(ShapeID(label));
        }
        
        // store result
        result.extractedShapes[label] = finalResult;
        
        SR_LOG_VERBOSE << "Segment " << label << ": error: " << finalResult.error << ", shape: " 
                       << (finalResult.shape ? finalResult.shape->str() : "--");
    }
    
    SR_LOG_INFO << "=== SHAPE EXTRACTION FINISHED ===";
    
    SR_LOG_VERBOSE << "Extracted shapes:";
    for (auto segmentResults : result.extractedShapes)
    {
        uint32_t label = segmentResults.first;
        RansacResult& result = segmentResults.second;
        SR_LOG_VERBOSE << "Segment " << label << ": \n"
                       << "| error: " << result.error << "\n"
                       << "| cover: " << result.coverage << "\n"
                       << "| shape: " << (result.shape ? result.shape->str() : "--");
    }
    
    return result;
}

void ShapeExtraction::setMaxIterations(int iterations)
{
    for (RansacBase& ransac : allRansacs)
    {
        ransac.setMaxIterations(iterations);
    }
}

void ShapeExtraction::setDistanceThreshold(float distanceThreshold)
{
    for (RansacBase& ransac : allRansacs)
    {
        ransac.setDistanceThreshold(distanceThreshold);
    }
}

void ShapeExtraction::setDistanceThresholdBox(float distanceThreshold)
{
    protoBoxRansac.setDistanceThreshold(distanceThreshold);
}

void ShapeExtraction::setDistanceThresholdPCL(float distanceThreshold)
{
    protoCylinderRansac.setDistanceThreshold(distanceThreshold);
    protoSphereRansac.setDistanceThreshold(distanceThreshold);
}

void ShapeExtraction::setOutlierRate(float outlierRate)
{
    for (RansacBase& ransac : allRansacs)
    {
        ransac.setOutlierRate(outlierRate);
    }
}

void ShapeExtraction::setMinInlierRate(float minInlierRate)
{
    protoBoxRansac.setMinInlierRate(minInlierRate);
}

void ShapeExtraction::setSizePenalty(float factor, float exponent)
{
    for (RansacBase& ransac : allRansacs)
    {
        ransac.setSizePenalty(factor, exponent);
    }
}

void ShapeExtraction::setBoxExtractionEnabled(bool enabled)
{
    enabledBoxExtraction = enabled;
}

void ShapeExtraction::setCylinderExtractionEnabled(bool enabled)
{
    enabledCylinderExtraction = enabled;
}

void ShapeExtraction::setSphereExtractionEnabled(bool enabled)
{
    enabledSphereExtraction = enabled;
}

void ShapeExtraction::setConcurrencyEnabled(bool enabled)
{
    enabledConcurrency = enabled;
}

ShapeSet ShapeExtractionResult::getShapeSet() const
{
    ShapeSet shapeSet;
    for (auto entry : extractedShapes)
    {
        uint32_t label = entry.first;
        ShapePtr shape = entry.second.shape;
        if (shape)
        {
            // ensure that the shapes are labeled correctly
            shape->setID(ShapeID(label));
            shapeSet.insert(shape);
        }
    }
    return shapeSet;
}
