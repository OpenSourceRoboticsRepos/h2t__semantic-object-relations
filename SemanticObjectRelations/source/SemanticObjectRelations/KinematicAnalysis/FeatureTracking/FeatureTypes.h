#pragma once

#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <opencv2/core/core.hpp>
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
typedef pcl::PointCloud<pcl::PointXYZL> FeaturePointCloud;
typedef pcl::PointCloud<pcl::PointXYZRGBA> ColoredPointCloud;

struct FeatureTrackerMeasurement
{
    cv::Mat rgb;
    cv::Mat depth;
    ColoredPointCloud::Ptr pointCloud;
    double timestamp = 0.0;
};

struct FeatureTrackerState
{
    FeaturePointCloud::Ptr features;
    double timestamp = 0.0;
};

// Forward declarations
struct Feature;
struct FeatureDatabase;
struct FeatureTracker;

}
