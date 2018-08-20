/*
 * This file is part of ArmarX.
 *
 * ArmarX is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * ArmarX is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * @package    SemantiX::ArmarXObjects::ShapeExtractor
 * @author     Rainer Kartmann ( rainer dot kartmann at student dot kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "ShapeExtractor.h"

#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/Hooks/VisualizerInterface.h>

#include <SemantiX/libraries/SemanticObjectRelationsHooks/ArmarXLog.h>
#include <SemantiX/libraries/SemanticObjectRelationsHooks/ArmarXVisualizer.h>


using namespace armarx;


void ShapeExtractor::onInitPointCloudProcessor()
{
    semrel::LogInterface::setImplementation(std::make_shared<ArmarXLog>(getName()));
    // set log level to debug, ArmarXLog will filter to component's log level
    semrel::LogInterface::setMinimumLogLevel(semrel::LogLevel::DEBUG);
    
    auto getFloatParam = [this](const std::string & name) -> float
    {
        return getProperty<float>(name).getValue();
    };

    providerName = getProperty<std::string>("LabeledPointCloudName").getValue();

    extractOnDemand = getProperty<bool>("ExtractOnDemand").getValue();
    enableLiveVisualization = getProperty<bool>("EnableLiveVisualization").getValue();

    // published topics
    offeringTopic(getProperty<std::string>("DebugDrawerTopicName").getValue());
    offeringTopic(getProperty<std::string>("ExtractedShapesTopicName").getValue());

    // register to the provider
    usingPointCloudProvider(providerName);


    // initialize shapeExtraction with parameters
    shapeExtraction.setMaxModelError(getFloatParam("ransac.maxModelError"));
    shapeExtraction.setMaxIterations(getProperty<int>("ransac.maxIterations").getValue());

    shapeExtraction.setDistanceThresholdBox(getFloatParam("ransac.distanceThresholdBox"));
    shapeExtraction.setDistanceThresholdPCL(getFloatParam("ransac.distanceThresholdPCL"));

    shapeExtraction.setOutlierRate(getFloatParam("ransac.outlierRate"));

    shapeExtraction.setMinInlierRate(getFloatParam("ransac.minInlierRate"));

    shapeExtraction.setSizePenaltyFactor(getFloatParam("ransac.sizePenaltyFactor"));
    shapeExtraction.setSizePenaltyExponent(getFloatParam("ransac.sizePenaltyExponent"));
    
    // target shapes
    
    std::string targetShapes = getProperty<std::string>("TargetShapes").getValue();

    // make targetShapes all lowercase
    std::transform(targetShapes.begin(), targetShapes.end(), targetShapes.begin(), ::tolower);

    // find != npos <=> string contained
    shapeExtraction.setBoxExtractionEnabled(targetShapes.find("box") != std::string::npos);
    shapeExtraction.setCylinderExtractionEnabled(targetShapes.find("cylinder") != std::string::npos);
    shapeExtraction.setSphereExtractionEnabled(targetShapes.find("sphere") != std::string::npos);
    
}

void ShapeExtractor::onConnectPointCloudProcessor()
{
    // Topic proxies
    debugDrawer = getTopic<DebugDrawerInterfacePrx>(
                         getProperty<std::string>("DebugDrawerTopicName").getValue());

    shapeListener = getTopic<ShapeExtractorListenerPrx>(
                        getProperty<std::string>("ExtractedShapesTopicName").getValue());

    // set visualizer hook
    semrel::VisualizerInterface::setImplementation(std::make_shared<ArmarXVisualizer>(debugDrawer));
    
    semrel::VisuLevel visuLevel = enableLiveVisualization
            ? semrel::VisuLevel::LIVE_VISU
            : semrel::VisuLevel::RESULT;
    
    semrel::VisualizerInterface::setMinimumVisuLevel(visuLevel);
}


void ShapeExtractor::onExitPointCloudProcessor()
{

}

void ShapeExtractor::process()
{
    if (!waitForPointClouds(providerName, 10000))
    {
        ARMARX_WARNING << "Timeout or error in wait for pointclouds";
        return;
    }

    // retrieve pointclouds

    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr receivedPointCloud(new pcl::PointCloud<pcl::PointXYZRGBL>());
    if (!getPointClouds<pcl::PointXYZRGBL>(providerName, receivedPointCloud))
    {
        ARMARX_WARNING << "Unable to get point cloud data.";
        return;
    }

    // store new point cloud
    {
        std::lock_guard<std::mutex> lock(inputPointCloudMutex);
        inputPointCloud = receivedPointCloud;
        ARMARX_INFO << "Received point cloud (" << receivedPointCloud->size() << " points).";
    }
}

ShapeBaseListPtr ShapeExtractor::extractShapes(const Ice::Current&)
{
    if (!inputPointCloud)
    {
        ARMARX_WARNING << "No point cloud received. Aborting shape extraction.";
        return new ShapeVariantList();
    }

    
    if (!extractionMutex.try_lock())
    {
        ARMARX_WARNING << "A shape extraction is already running. Aborting.";
        return new ShapeVariantList();
    }
    
    std::lock_guard<std::mutex> lockInputPointCloud(inputPointCloudMutex);
    
    ARMARX_IMPORTANT << "Running shape extraction (" << inputPointCloud->size() << " points) ...";
    
    semrel::ShapeExtractionResult extractionResult = shapeExtraction.extract(*inputPointCloud);

    // increase table
    //increaseTableSize(shapes);

    // store the result
    {
        std::lock_guard<std::mutex> lock(extractedShapesMutex);
        
        extractedShapes = std::move(extractionResult.objects);
        extractedShapesVariant = new ShapeVariantList(extractedShapes);
    
        ARMARX_IMPORTANT << "Extracted " << extractedShapes.size() << " shapes. \n"
                         << extractedShapes;
        
        ARMARX_INFO << "Publishing shape collection ... ";
        shapeListener->reportExtractedShapes(extractedShapesVariant);

        // unlock extraction mutex
        extractionMutex.unlock();

        return extractedShapesVariant;
    }
}

ShapeBaseListPtr ShapeExtractor::getExtractedShapes(const Ice::Current&)
{
    std::lock_guard<std::mutex> lock(extractedShapesMutex);
    return extractedShapesVariant;
}


armarx::PropertyDefinitionsPtr ShapeExtractor::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new ShapeExtractorPropertyDefinitions(
                                              getConfigIdentifier()));
}
