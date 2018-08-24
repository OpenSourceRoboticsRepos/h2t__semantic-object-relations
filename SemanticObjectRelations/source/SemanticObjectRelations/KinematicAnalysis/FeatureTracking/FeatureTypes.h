#pragma once

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <Eigen/Core>
#include <vector>

namespace kinrel
{

/**
 * @brief A FeaturePosition describes the 3D position of a feature in camera coordinates.
 */
typedef Eigen::Vector3f FeaturePosition;

typedef std::vector<FeaturePosition> FeatureTrajectory;

// We represent the state as labeled point cloud
// FIXME: Is this the best format?
typedef pcl::PointCloud<pcl::PointXYZL> FeaturePointCloud;

// Forward declarations
struct Feature;
struct FeatureDatabase;
struct FeatureTracker;

}
