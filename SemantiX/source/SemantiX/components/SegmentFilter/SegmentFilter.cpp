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
 * @package    SemantiX::ArmarXObjects::SegmentFilter
 * @author     Rainer Kartmann ( rainer dot kartmann at student dot kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "SegmentFilter.h"

#include <queue>

#include <pcl/common/transforms.h>


using namespace armarx;


SegmentFilterPropertyDefinitions::SegmentFilterPropertyDefinitions(std::string prefix) :
    armarx::ComponentPropertyDefinitions(prefix)
{
    //defineRequiredProperty<std::string>("PropertyName", "Description");
    //defineOptionalProperty<std::string>("PropertyName", "DefaultValue", "Description");


    // ENABLING
    defineOptionalProperty<bool>(
                "Enable", true,
                "If false, does not register as point cloud processor and does not provide any point clouds.")
            .map("true", true).map("false", false).setCaseInsensitive(true);


    // TOPICS

    defineOptionalProperty<std::string>(
                "ResultTopicName", "FilteredSegmentsUpdates",
                "Name of topic where filtered segments (point cloud) are published.");


    // POINT CLOUDS

    defineOptionalProperty<std::string>(
                "InputPointCloudProvierName", "PointCloudFilterResult",
                "Name of the input segmented point cloud.");
    defineOptionalProperty<std::string>(
                "ResultCloudName", "SegmentFilterResult",
                "Name of the output point cloud with filtered segments cloud.");


    // OPTIONS


    defineOptionalProperty<std::string>(
                "SourceFrameName", "Platform",
                "Frame where the input point cloud is oriented.");
    defineOptionalProperty<std::string>(
                "TargetFrameName", "Global",
                "Frame to which the point cloud shall be transformed. "
                "Leave empty to disable.");

    defineOptionalProperty<std::string>(
                "RobotStateComponentName", "RobotStateComponent",
                "Name of the robot state component.");


    defineOptionalProperty<bool>(
                "EnableFiltering", true,
                "If false, no points will be discarded.")
            .map("true", true).map("false", false);

    defineOptionalProperty<long>(
                "KeepBiggestSegmentsNum", 0,
                "If > 0, keep only this number of segments with the most points.")
            .setMin(0);

    defineOptionalProperty<long>(
                "SegmentSizeThreshold", 0,
                "If > 0, discard all segments with less than this amount of points.")
            .setMin(0);

    defineOptionalProperty<int>(
                "PickSegmentLabel", -1,
                "If >= 0, pick the segment with the given ID. "
                "To disable, set to -1. (Used for testing.)");

}


std::string SegmentFilter::getDefaultName() const
{
    return "SegmentFilter";
}


void SegmentFilter::onInitPointCloudProcessor()
{
    enabled = getProperty<bool>("Enable").getValue();

    if (!enabled)
    {
        return;
    }

    // input + output
    providerName = getProperty<std::string>("InputPointCloudProvierName").getValue();
    resultPointCloudName = getProperty<std::string>("ResultCloudName").getValue();
    offeredTopicName = getProperty<std::string>("ResultTopicName").getValue();

    sourceFrame = getProperty<std::string>("SourceFrameName").getValue();
    targetFrame = getProperty<std::string>("TargetFrameName").getValue();

    enableFiltering = getProperty<bool>("EnableFiltering").getValue();
    keepBiggestSegmentsNum = getProperty<long>("KeepBiggestSegmentsNum").getValue();
    segmentSizeThreshold = getProperty<long>("SegmentSizeThreshold").getValue();
    pickSegmentLabel = getProperty<int>("PickSegmentLabel").getValue();



    // registering

    usingPointCloudProvider(providerName);

    usingProxy(getProperty<std::string>("RobotStateComponentName").getValue());

    offeringTopic(offeredTopicName);
}

void SegmentFilter::onConnectPointCloudProcessor()
{
    if (!enabled)
    {
        return;
    }

    enableResultPointClouds<pcl::PointXYZRGBL>(resultPointCloudName);

    robotStateComponent = getProxy<RobotStateComponentInterfacePrx>(getProperty<std::string>("RobotStateComponentName").getValue());
    robot = RemoteRobot::createLocalClone(robotStateComponent->getSynchronizedRobot());

    segmentFilterListenerPrx = getTopic<armarx::SegmentFilterListenerPrx>(offeredTopicName);
}

void SegmentFilter::onExitPointCloudProcessor()
{

}

void SegmentFilter::process()
{
    if (!enabled)
    {
        return;
    }

    if (!waitForPointClouds(providerName, 10000))
    {
        ARMARX_WARNING << "Timeout or error in wait for pointclouds";
        return;
    }

    // retrieve pointclouds

    pcl::PointCloud<pcl::PointXYZRGBL>::Ptr pointCloudPtr(new pcl::PointCloud<pcl::PointXYZRGBL>());
    if (!getPointClouds<pcl::PointXYZRGBL>(providerName, pointCloudPtr))
    {
        ARMARX_WARNING << "Unable to get point cloud data.";
        return;
    }

    ARMARX_INFO << deactivateSpam(5)
                << "Received point cloud with " << pointCloudPtr->size() << " points.";


    // PROCESS

    // filter
    LabeledPointCloudPtr outputPointCloud = filterSegments(pointCloudPtr);
    outputPointCloud = pickSegment(outputPointCloud);

    // transform
    transformPointCloud(outputPointCloud);

    // PROCESS END


    ARMARX_INFO << deactivateSpam(5)
                << "Publishing point cloud of filtered segments ... ("
                << outputPointCloud->size() << " points)";

    provideResultPointClouds<pcl::PointXYZRGBL>(outputPointCloud, resultPointCloudName);

    publishOutputPointCloud(outputPointCloud);

}

void SegmentFilter::publishOutputPointCloud(LabeledPointCloudPtr pointCloud)
{
    visionx::ColoredLabeledPointCloud cloud;
    cloud.reserve(pointCloud->size());

    auto pclToVisionX = [](const pcl::PointXYZRGBL & p)
    {
        return visionx::ColoredLabeledPoint3D
        {
            visionx::Point3D { p.x, p.y, p.z },
            visionx::RGBA { p.r, p.g, p.b, p.a },
            (int) p.label
        };
    };

    std::transform(pointCloud->begin(), pointCloud->end(), std::back_inserter(cloud), pclToVisionX);

    segmentFilterListenerPrx->reportFilteredSegments(cloud);
}


LabeledPointCloudPtr SegmentFilter::filterSegments(LabeledPointCloudPtr pointCloud)
{
    LabeledPointCloudPtr filtered(new LabeledPointCloud());

    if (!enableFiltering)
    {
        ARMARX_INFO << "Not applying filtering (disabled).";
        return pointCloud;
    }

    // filter

    std::vector<std::vector<int>> segmentIndices = getSegmentIndices(*pointCloud);
    bool appliedFilter = false;

    if (segmentSizeThreshold > 0)
    {
        ARMARX_INFO << "Filtering segments per size (threshold: " << segmentSizeThreshold << ")";
        std::vector<std::size_t> segmentsToKeep;
        std::stringstream ss;
        ss << "Segment sizes: \n";

        for (std::size_t seg = 0; seg < segmentIndices.size(); ++seg)
        {
            ss << seg << ": " << segmentIndices[seg].size();
            if (segmentIndices[seg].size() >= segmentSizeThreshold)
            {
                ss << " => KEPT";
                segmentsToKeep.push_back(seg);
            }
            else
            {
                ss << " => discarded";
            }
            ss << "\n";
        }

        ARMARX_VERBOSE << ss.str();

        std::vector<int> indicesToKeep;
        std::vector<std::vector<int>> newSegmentIndices;

        for (std::size_t seg : segmentsToKeep)
        {
            indicesToKeep.insert(indicesToKeep.end(), segmentIndices[seg].begin(),
                                 segmentIndices[seg].end());
            newSegmentIndices.push_back(segmentIndices[seg]);
        }

        // replace filtered by reduced pc
        LabeledPointCloudPtr keptPC(new LabeledPointCloud(*pointCloud, indicesToKeep));
        filtered = keptPC;
        appliedFilter = true;
        segmentIndices = newSegmentIndices;
    }

    if (keepBiggestSegmentsNum > 0 && keepBiggestSegmentsNum < segmentIndices.size())
    {
        ARMARX_INFO << "Filtering to keep the " << keepBiggestSegmentsNum << " biggest segments.";

        // find biggest segments using priority queue

        // we need a min-queue (to compare to the min element and keep greater elements)
        // default is max-qeue with less comparator, so we use greater
        using SizeIndex = std::pair<std::size_t, std::size_t>; // (size[seg], seg)
        using Container = std::vector<SizeIndex>;
        using Compare = std::greater<SizeIndex>;

        std::priority_queue<SizeIndex, Container, Compare> queue;

        auto addToQueue = [&](std::size_t seg)
        {
            queue.push(std::make_pair(segmentIndices[seg].size(), seg));
        };

        // populate queue with first k elements
        for (std::size_t seg = 0; seg < keepBiggestSegmentsNum; seg++)
        {
            addToQueue(seg);
        }

        // check the rest
        for (std::size_t seg = keepBiggestSegmentsNum; seg < segmentIndices.size(); seg++)
        {
            // check whether seg is bigger than smallest element
            // queue.top() is the smallest current segment
            if (queue.top().first < segmentIndices[seg].size())
            {
                queue.pop(); // pop min element
                addToQueue(seg);
            }
        }

        // queue now containts indices of biggest segments
        std::vector<int> indicesToKeep;
        std::vector<std::vector<int>> newSegmentIndices;

        while (!queue.empty())
        {
            std::size_t seg = queue.top().second;
            indicesToKeep.insert(indicesToKeep.end(), segmentIndices[seg].begin(),
                                 segmentIndices[seg].end());
            newSegmentIndices.push_back(segmentIndices[seg]);
            queue.pop();
        }

        // replace filtered by reduced pc
        LabeledPointCloudPtr keptPC(new LabeledPointCloud(*pointCloud, indicesToKeep));
        filtered = keptPC;
        appliedFilter = true;
        segmentIndices = newSegmentIndices;
    }

    if (!appliedFilter)
    {
        filtered = pointCloud;
    }

    return filtered;
}

LabeledPointCloudPtr SegmentFilter::pickSegment(LabeledPointCloudPtr pointCloud)
{
    if (pickSegmentLabel >= 0)
    {
        ARMARX_INFO << "Picking segment " << pickSegmentLabel;
        // find indices
        std::vector<int> indices;
        for (std::size_t i = 0; i < pointCloud->size(); ++i)
        {
            pcl::PointXYZRGBL p = pointCloud->at(i);
            if ((long) p.label == pickSegmentLabel)
            {
                indices.push_back(i);
            }
        }

        LabeledPointCloudPtr segment(new LabeledPointCloud(*pointCloud, indices));
        return segment;
    }
    else
    {
        return pointCloud;
    }
}

void SegmentFilter::transformPointCloud(LabeledPointCloudPtr pointCloud)
{
    if (targetFrame == "" || sourceFrame == "" || targetFrame == sourceFrame)
    {
        return;
    }

    ARMARX_INFO << "Transforming point cloud from frame " << sourceFrame
                << " to frame " << targetFrame;

    RemoteRobot::synchronizeLocalClone(robot, robotStateComponent);

    Eigen::Matrix4f sourceToRoot = Eigen::Matrix4f::Identity();
    Eigen::Matrix4f rootToTarget = Eigen::Matrix4f::Identity();

    if (sourceFrame == GlobalFrame)
    {
        sourceToRoot = robot->getRootNode()->getGlobalPose().inverse();
    }
    else if (robot->hasRobotNode(sourceFrame))
    {
        sourceToRoot = robot->getRobotNode(sourceFrame)->getPoseInRootFrame();
    }
    else
    {
        ARMARX_ERROR << "Invalid source frame: Robot has no node " << sourceFrame;
        return;
    }

    if (targetFrame == GlobalFrame)
    {
        rootToTarget = robot->getRootNode()->getGlobalPose();
    }
    else if (robot->hasRobotNode(targetFrame))
    {
        rootToTarget = robot->getRobotNode(targetFrame)->getPoseInRootFrame().inverse();
    }
    else
    {
        ARMARX_ERROR << "Invalid target frame: Robot has no node " << targetFrame;
        return;
    }

    Eigen::Matrix4f sourceToTarget = rootToTarget * sourceToRoot;

    ARMARX_VERBOSE << "Transformation matrix (source -> root -> target): \n" << sourceToTarget;

    pcl::transformPointCloud(*pointCloud, *pointCloud, sourceToTarget);
}


std::vector<std::vector<int>> SegmentFilter::getSegmentIndices(const LabeledPointCloud& pc)
{
    std::vector<std::vector<int>> segmentIndices;

    for (std::size_t i = 0; i < pc.size(); ++i)
    {
        pcl::PointXYZRGBL p = pc[i];
        std::size_t segment = p.label;

        if (segment >= segmentIndices.size())
        {
            segmentIndices.resize(segment + 1);
        }

        segmentIndices[segment].push_back((int) i);
    }

    return segmentIndices;
}

void SegmentFilter::setNumSegments(Ice::Int numSegments, const Ice::Current&)
{
    keepBiggestSegmentsNum = numSegments >= 0 ? numSegments : 0;
}



armarx::PropertyDefinitionsPtr SegmentFilter::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new SegmentFilterPropertyDefinitions(
            getConfigIdentifier()));
}

