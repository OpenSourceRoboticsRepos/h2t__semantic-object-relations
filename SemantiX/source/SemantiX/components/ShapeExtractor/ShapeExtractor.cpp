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


using namespace armarx;


void ShapeExtractor::onInitPointCloudProcessor()
{
    auto getFloatParam = [this](const std::string & name) -> float
    {
        return getProperty<float>(name).getValue();
    };

    providerName = getProperty<std::string>("LabeledPointCloudName").getValue();

    extractOnDemand = getProperty<bool>("ExtractOnDemand").getValue();
    enableLifeVisualization = getProperty<bool>("EnableLifeVisualization").getValue();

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
    debugDrawerPrx = getTopic<DebugDrawerInterfacePrx>(
                         getProperty<std::string>("DebugDrawerTopicName").getValue());

    shapeListener = getTopic<ShapeExtractorListenerPrx>(
                        getProperty<std::string>("ExtractedShapesTopicName").getValue());

    // visualizer: todo
    //semrel::ShapeExtraction::setVisualizer();
}


void ShapeExtractor::onExitPointCloudProcessor()
{

}

void ShapeExtractor::process()
{

}


ShapeBaseListPtr ShapeExtractor::getLatestObjectHypotheses(const Ice::Current&)
{

}

ShapeBaseListPtr ShapeExtractor::getCurrentObjectHypotheses(const Ice::Current&)
{

}


armarx::PropertyDefinitionsPtr ShapeExtractor::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new ShapeExtractorPropertyDefinitions(
            getConfigIdentifier()));
}

