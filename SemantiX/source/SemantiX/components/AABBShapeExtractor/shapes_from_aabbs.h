#pragma once

#include <map>

#include <Eigen/Core>

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>

#include <SemanticObjectRelations/Shapes/Shapes.h>


namespace semrel
{
    /// Return the AABBs of each point cloud segment in a ShapeList.
    ShapeList getShapesFromAABBs(const pcl::PointCloud<pcl::PointXYZL>& pointCloud);
    /// Return the AABBs of each point cloud segment in a ShapeList.
    ShapeList getShapesFromAABBs(const pcl::PointCloud<pcl::PointXYZRGBL>& pointCloud);
    /// Return the given AABBs as a ShapeList.
    ShapeList getShapesFromAABBs(const std::map<uint32_t, Eigen::Matrix<float, 3, 2>>& segmentAABBs);
}
