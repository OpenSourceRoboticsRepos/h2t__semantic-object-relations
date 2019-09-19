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
 * @package    SemantiX::ArmarXObjects::AABBShapeExtractor
 * @author     Rainer Kartmann ( rainer dot kartmann at kit dot edu )
 * @date       2019
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "AABBShapeExtractor.h"

// #include <Eigen/Core>

// #include <pcl/filters/filter.h>

#include <RobotAPI/libraries/core/Pose.h>


namespace armarx
{

    AABBShapeExtractorPropertyDefinitions::AABBShapeExtractorPropertyDefinitions(std::string prefix) :
        PointCloudProviderPropertyDefinitions(prefix)
    {
    }

    std::string AABBShapeExtractor::getDefaultName() const
    {
        return "AABBShapeExtractor";
    }


    void AABBShapeExtractor::onInitPointCloudProcessor()
    {
        offeringTopicFromProperty("DebugObserverName");
        debugDrawer.offeringTopic(*this);
    }


    void AABBShapeExtractor::onConnectPointCloudProcessor()
    {
        getTopicFromProperty(debugObserver, "DebugObserverName");
        debugDrawer.getTopic(*this);
    }


    void AABBShapeExtractor::onDisconnectPointCloudProcessor()
    {
    }

    void AABBShapeExtractor::onExitPointCloudProcessor()
    {
    }


    void AABBShapeExtractor::process()
    {
        // Fetch input point cloud.
        pcl::PointCloud<PointT>::Ptr inputCloud(new pcl::PointCloud<PointT>());
        if (waitForPointClouds())
        {
            getPointClouds<PointT>(inputCloud);
        }
        else
        {
            ARMARX_VERBOSE << "Timeout or error while waiting for point cloud data";
            return;
        }

        // Do processing.

        StringVariantBaseMap debugValues;
        debugValues["debug_value"] = new Variant(static_cast<int>(inputCloud->header.stamp));
        debugObserver->setDebugChannel(getName(), debugValues);


        // Publish result point cloud.

    }


    armarx::PropertyDefinitionsPtr AABBShapeExtractor::createPropertyDefinitions()
    {
        return armarx::PropertyDefinitionsPtr(new AABBShapeExtractorPropertyDefinitions(
                                                  getConfigIdentifier()));
    }

}
