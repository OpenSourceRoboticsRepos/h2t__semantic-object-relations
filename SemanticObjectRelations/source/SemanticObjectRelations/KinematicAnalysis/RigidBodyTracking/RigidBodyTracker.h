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
    //double max_error_to_reassign_feats = 0.005;
    double max_error_to_reassign_feats = 0.01;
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
    std::vector<std::unique_ptr<RigidBodyEKF>> kalmanFilters;

private:
    void setMeasurement(FeaturePointCloud::Ptr const& measurement);

    FeaturePointCloud::Ptr predictMeasurement();

    void correctState(double deltaTime);

    MultiRigidBodyState getState();

    void setHigherLevelPrediction(MultiRigidBodyState const& allStates);

private:
    RigidBodyEKF* staticEnvironmentFilter();

    std::set<int> estimateFreeFeatures(std::set<int> const& featureIDs);

    std::set<int> reassignFreeFeatures(std::set<int> const& freeFeatureIDs);

    std::set<int> estimateBestPredictionsAndSupportingFeatures();

    void tryToCreateNewFilter(std::set<int> const& reallyFreeFeatureIDs, double deltaTime);

    void createNewFilter(std::vector<Displacement> const& initialTrajectory,
                         Twist const& initialVelocity,
                         std::vector<int> const& initialSupportingFeatures);

private:
    RigidBodyTrackerParameters params;


    FeatureDatabase featureDb;

    double previousMeasurementTimestamp = 0.0;

    int rigidBodyIDGenerator = 0;
};


}
