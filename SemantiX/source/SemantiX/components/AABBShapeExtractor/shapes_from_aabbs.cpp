#include "shapes_from_aabbs.h"

#include <VisionX/components/pointcloud_core/PCLUtilities.h>


namespace semrel
{

    template <class PointT>
    ShapeList getShapesFromAABBs(const pcl::PointCloud<PointT>& pointCloud)
    {
        const std::map<uint32_t, pcl::PointIndices> segmentIndices = visionx::tools::getLabelMap(pointCloud, false);
        const std::map<uint32_t, Eigen::Matrix32f> aabbs = visionx::tools::getSegmentAABBs(pointCloud, segmentIndices);
        return getShapesFromAABBs(aabbs);
    }

    ShapeList getShapesFromAABBs(const pcl::PointCloud<pcl::PointXYZL>& pointCloud)
    {
        return getShapesFromAABBs<pcl::PointXYZL>(pointCloud);
    }

    ShapeList getShapesFromAABBs(const pcl::PointCloud<pcl::PointXYZRGBL>& pointCloud)
    {
        return getShapesFromAABBs<pcl::PointXYZRGBL>(pointCloud);
    }

    ShapeList getShapesFromAABBs(const std::map<uint32_t, Eigen::Matrix<float, 3, 2>>& segmentAABBs)
    {
        semrel::ShapeList shapes;
        shapes.reserve(segmentAABBs.size());
        for (const auto& [label, aabb] : segmentAABBs)
        {
            shapes.push_back(std::make_unique<semrel::Box>(aabb, semrel::ShapeID(label)));
        }
        return shapes;
    }

}
