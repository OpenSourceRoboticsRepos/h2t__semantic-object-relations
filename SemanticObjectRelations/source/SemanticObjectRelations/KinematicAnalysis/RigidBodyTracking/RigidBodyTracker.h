#pragma once

#include "RigidBodyTracker.h"

#include "RigidBodyEKF.h"
#include "RigidBodyEnvironmentEKF.h"

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureDatabase.h>
#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureTypes.h>

#include <Eigen/Core>

#include <boost/optional.hpp>
#include <map>
#include <set>

namespace kinrel
{

struct ShapeBasedTrackingParameters
{
    int min_num_points_in_segment = 300;
    double min_probabilistic_value = 0.9;
    double max_fitness_score = 0.005;
};

struct RigidBodyTrackerParameters
{
    RigidBodyEKFParameters ekf;
    ShapeBasedTrackingParameters shape;

    int max_num_rb = 10000;
    int ransac_iterations = 500;
    double static_motion_threshold = 0.03;
    double new_rbm_error_threshold = 0.006;
    double max_error_to_reassign_feats = 0.005;
    int supporting_features_threshold = 5;

    int min_num_feats_for_new_rb = 30;
    double min_amount_translation_for_new_rb = 0.03;
    double min_amount_rotation_for_new_rb = 6.0;
};

struct RigidBodyTrackerResult
{
    MultiRigidBodyState state;
    FeatureTrackerState measurementPrediction;
};


class RigidBodyTracker
{
public:
    RigidBodyTracker(RigidBodyTrackerParameters const& params = RigidBodyTrackerParameters());

    RigidBodyTrackerResult process(FeatureTrackerState const& measurement,
                                   boost::optional<MultiRigidBodyState> const& prediction);

    Feature const* getFeature(int id) const;

public:
    double measurement_timestamp = 0.0;
    double previous_measurement_timestamp = 0.0;

    std::vector<std::unique_ptr<RigidBodyEKF>> kalman_filters;

private:
    void setMeasurement(FeaturePointCloud::Ptr const& measurement, double timestamp);

    void predictState(double deltaTime);

    void predictMeasurement();

    void correctState();

    MultiRigidBodyState getState();

    void setHigherLevelPrediction(MultiRigidBodyState const& state);

private:
    std::set<int> estimateFreeFeatures(std::set<int> const& features);

    std::set<int> reassignFreeFeatures(std::set<int> const& free_feat_ids);

    std::set<int> estimateBestPredictionsAndSupportingFeatures();

    void tryToCreateNewFilter(std::set<int> const& really_free_feat_ids);

    Eigen::Matrix4d estimateRigidTransformation(std::map<int, std::pair<FeaturePosition, FeaturePosition>> const& last2locations);

    void createNewFilter(const std::vector<Eigen::Matrix4d>& initial_trajectory,
                         const Twist &initial_velocity,
                         const std::set<int>& initial_supporting_feats);

private:
    RigidBodyTrackerParameters params;

    RigidBodyEnvironmentEKF* static_environment_filter;

    FeaturePointCloud::Ptr predicted_measurement;
    FeatureDatabase featureDb;
};


}
