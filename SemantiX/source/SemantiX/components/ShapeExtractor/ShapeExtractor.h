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

#pragma once

#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>


#include <ArmarXCore/core/Component.h>
#include <VisionX/components/pointcloud_core/PointCloudProcessor.h>

#include <SemantiX/interface/ShapeExtractor.h>
#include <SemantiX/libraries/SemantiXVariants/ShapeVariants.h>


namespace armarx
{
    /**
     * @class ShapeExtractorPropertyDefinitions
     * @brief
     */
    class ShapeExtractorPropertyDefinitions:
        public armarx::ComponentPropertyDefinitions
    {
    public:
        ShapeExtractorPropertyDefinitions(std::string prefix):
            armarx::ComponentPropertyDefinitions(prefix)
        {

            // MODE

            defineOptionalProperty<bool>(
                "ExtractOnDemand", true,
                "Only start extraction when a result is requested. \n"
                "If false, extraction is done for each new incoming point cloud.")
            .map("true", true).map("false", false);


            // POINT CLOUDS

            defineOptionalProperty<std::string>(
                "LabeledPointCloudName", "SegmentFilterResult",
                "Name of the labeled input point cloud.");


            // TOPICS

            defineOptionalProperty<std::string>(
                "ExtractedShapesTopicName", "ExtractedShapesUpdates",
                "Name of the topic where extracted shapes are published.");
            defineOptionalProperty<std::string>(
                "DebugDrawerTopicName", "DebugDrawerUpdates",
                "Name of DebugDrawer topic");


            // EXTRACTION

            defineOptionalProperty<std::string>(
                "TargetShapes", "box, cylinder, sphere",
                "Shapes to be extracted (any combination of: box, cylinder, sphere).");

            defineOptionalProperty<float>(
                "ransac.maxModelError", 1000.,
                "Discard a model if its error is above this threshold.")
            .setMin(0.);

            defineOptionalProperty<int>(
                "ransac.maxIterations", 100,
                "Maximal number of iterations of each RANSAC run.")
            .setMin(0);

            defineOptionalProperty<float>(
                "ransac.distanceThresholdBox", 5.,
                "A point with a distance below this threshold is considererd an inlier. (Box)")
            .setMin(0.);
            defineOptionalProperty<float>(
                "ransac.distanceThresholdPCL", 0.5,
                "A point with a distance below this threshold is considererd an inlier. "
                "(PCL, i.e. cylinder and sphere)")
            .setMin(0.);
            defineOptionalProperty<float>(
                "ransac.outlierRate", 0.0125f,
                "The percentage of points that may be considered as outliers and may be ignored for fitting. "
                "This affects box extents, cylinder height, and error computation.")
            .setMin(0).setMax(1.);
            defineOptionalProperty<float>(
                "ransac.minInlierRate", 0.75,
                "A model is considered a good fit, if this fraction of all points are "
                "inliers for that model. (0.0 ... 1.0)")
            .setMin(0.).setMax(1.0);
            defineOptionalProperty<float>(
                "ransac.sizePenaltyFactor", 0.000125f,
                "Weight of the size penalty (relative to distance error). "
                "Size penalty inhibits shapes with huge radius (cyl, sph) or extents (box)."
                "Set to 0 to disable size penalty.")
            .setMin(0);
            defineOptionalProperty<float>(
                "ransac.sizePenaltyExponent", 2.0,
                "Exponent of the of the size penalty (as in s^x, with size measure s and exponent x). "
                "Size penalty inhibits shapes with huge radius (cyl, sph) or extents (box).")
            .setMin(0);


            // VISUALIZATION

            defineOptionalProperty<bool>(
                "EnableLiveVisualization", false,
                "True to enable visualization of the extraction process, false to disable.")
            .map("true", true).map("false", false);


        }
    };

    /**
     * @defgroup Component-ShapeExtractor ShapeExtractor
     * @ingroup SemantiX-Components
     * A description of the component ShapeExtractor.
     *
     * @class ShapeExtractor
     * @ingroup Component-ShapeExtractor
     * @brief Brief description of class ShapeExtractor.
     *
     * Detailed description of class ShapeExtractor.
     */
    class ShapeExtractor :
        virtual public ShapeExtractorInterface,
        virtual public visionx::PointCloudProcessor
    {

    public:

        /**
         * @see armarx::ManagedIceObject::getDefaultName()
         */
        std::string getDefaultName() const override
        {
            return "ShapeExtractor";
        }


        // ShapeExtractorInterface interface
        virtual ShapeBaseListPtr extractShapes(const Ice::Current&) override;
        virtual ShapeBaseListPtr getExtractedShapes(const Ice::Current&) override;


    protected:

        virtual void onInitPointCloudProcessor() override;
        virtual void onConnectPointCloudProcessor() override;
        virtual void onExitPointCloudProcessor() override;

        virtual void process() override;


        /// @see PropertyUser::createPropertyDefinitions()
        armarx::PropertyDefinitionsPtr createPropertyDefinitions() override;


    private:

        
        // INPUT

        /// The latest received point cloud.
        pcl::PointCloud<pcl::PointXYZRGBL>::Ptr inputPointCloud;
        std::mutex inputPointCloudMutex;

        
        // PROCESSING

        /// Locked if process is running.
        std::mutex extractionMutex;

        /// The shape extraction.
        semrel::ShapeExtraction shapeExtraction;


        // RESULT

        /**
         * @brief The result of the latest processed point cloud.
         *
         * Protected by latestObjectHypothesesMutex.
         * Use getObjectHypotheses() and setObjectHyspotheses() for access.
         */
        semrel::ShapeList extractedShapes;
        /// Serialized version of latest object hypotheses. Is kept up to date.
        ShapeVariantListPtr extractedShapesVariant = { new ShapeVariantList() };

        /// Protects extractedShapes and extractedShapesVariant.
        std::mutex extractedShapesMutex;

        

        // ICE

        // INPUT / OUTPUT

        /// The name of the point cloud provider.
        std::string providerName;
        
        /// The debug drawer proxy.
        DebugDrawerInterfacePrx debugDrawer;

        /// The shape listener proxy.
        ShapeExtractorListenerPrx shapeListener;


        // OPTIONS

        /// If true and in RPC mode, only store point cloud and start extraction on RPC call.
        bool extractOnDemand = false;

        /// If true, enable life visualization.
        bool enableLiveVisualization = false;

    };
}
