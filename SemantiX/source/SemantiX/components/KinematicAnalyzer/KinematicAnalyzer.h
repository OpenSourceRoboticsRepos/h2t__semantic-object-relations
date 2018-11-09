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
 * @package    SemantiX::ArmarXObjects::KinematicAnalyzer
 * @author     Fabian Paus ( fabian dot paus at kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#pragma once


#include <ArmarXCore/core/Component.h>

#include <VisionX/interface/core/PointCloudProcessorInterface.h>
#include <VisionX/core/ImageProcessor.h>
#include <VisionX/components/pointcloud_core/PointCloudAndImageProcessor.h>

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureTracker.h>
#include <SemanticObjectRelations/KinematicAnalysis/RigidBodyTracking/RigidBodyTracker.h>
#include <SemanticObjectRelations/KinematicAnalysis/JointTracking/MultiJointTracker.h>

#include <opencv2/core/core.hpp>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

namespace armarx
{

    /**
     * @class KinematicAnalyzerPropertyDefinitions
     * @brief
     */
    class KinematicAnalyzerPropertyDefinitions:
        public armarx::ComponentPropertyDefinitions
    {
    public:
        KinematicAnalyzerPropertyDefinitions(std::string prefix):
            armarx::ComponentPropertyDefinitions(prefix)
        {
            //defineRequiredProperty<std::string>("PropertyName", "Description");
            defineOptionalProperty<std::string>("ImageProviderName", "RBODatasetProvider", "Image[0]: RGB image, Image[1]: Depth image");

            defineOptionalProperty<std::string>("DebugDrawerTopicName", "DebugDrawerUpdates", "The name of the debug drawer topic.");
            defineOptionalProperty<std::string>("DebugObserverName", "DebugObserver", "Name of the topic the DebugObserver listens on");
        }
    };

    /**
     * @defgroup Component-KinematicAnalyzer KinematicAnalyzer
     * @ingroup SemantiX-Components
     * A description of the component KinematicAnalyzer.
     *
     * @class KinematicAnalyzer
     * @ingroup Component-KinematicAnalyzer
     * @brief Brief description of class KinematicAnalyzer.
     *
     * Detailed description of class KinematicAnalyzer.
     */
    class KinematicAnalyzer :
            public visionx::PointCloudAndImageProcessor
    {
    public:
        /**
         * @see armarx::ManagedIceObject::getDefaultName()
         */
        std::string getDefaultName() const override
        {
            return "KinematicAnalyzer";
        }

    protected:

        /**
         * @see PropertyUser::createPropertyDefinitions()
         */
        armarx::PropertyDefinitionsPtr createPropertyDefinitions() override;

        // PointCloudAndImageProcessor interface
    protected:
        void onInitPointCloudAndImageProcessor() override;
        void onConnectPointCloudAndImageProcessor() override;
        void onExitPointCloudAndImageProcessor() override { }

        void process() override;

    private:
        void onNextFrame(cv::Mat color, cv::Mat depthInMeters,
                         pcl::PointCloud<pcl::PointXYZRGBA>::Ptr const& pointCloud,
                         double timestamp);

        void visualizeState(kinrel::FeatureTrackerState const& featureTrackerState,
                            kinrel::RigidBodyTrackerResult const& rigidBodyResult,
                            kinrel::MultiJointTrackerResult const& jointResult);

        // VisionX stuff
    private:
        std::string imageProviderName;

        static const int RESULT_IMAGE_COUNT = 2;
        CByteImage resultImageData[RESULT_IMAGE_COUNT];
        CByteImage* resultImages[RESULT_IMAGE_COUNT];

        static const int INPUT_IMAGE_COUNT = 2;
        CByteImage inputImageData[INPUT_IMAGE_COUNT];
        CByteImage* inputImages[INPUT_IMAGE_COUNT];

        MetaInfoSizeBasePtr resultMetaInfo;

        pcl::PointCloud<pcl::PointXYZRGBA>::Ptr pointCloud;

        // ArmarX stuff
    private:
        DebugDrawerInterfacePrx debugDrawer;
        DebugObserverInterfacePrx debugObserver;

        // The relevant stuff
    private:
        kinrel::FeatureTrackingParameters featureTrackerParams;
        kinrel::FeatureTracker featureTracker;
        kinrel::RigidBodyTrackerParameters rigidBodyParams;
        kinrel::RigidBodyTracker rigidBodyTracker;
        kinrel::MultiJointTracker jointTracker;

        boost::optional<kinrel::FeatureTrackerState> rigidBodyPrediction;
        boost::optional<kinrel::MultiRigidBodyState> kinematicPrediction;
    };
}
