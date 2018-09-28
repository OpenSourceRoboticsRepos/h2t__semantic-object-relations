#pragma once

#include "RigidBodyState.h"

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureTypes.h>
#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <Eigen/Core>

#include <vector>
#include <map>
#include <set>

namespace kinrel
{

class FeatureDatabase;

struct RigidBodyEKFParameters
{
    double estimation_error_threshold = 0.03;
    double prior_cov_pose = 0.05;
    double prior_cov_vel = 0.1;
    double min_cov_meas_x = 0.03;
    double min_cov_meas_y = 0.03;
    double min_cov_meas_z = 0.03;
    double meas_depth_factor = 100.0;
    double cov_sys_acc_tx = 0.02;
    double cov_sys_acc_ty = 0.02;
    double cov_sys_acc_tz = 0.02;
    double cov_sys_acc_ry = 0.2;
    double cov_sys_acc_rx = 0.2;
    double cov_sys_acc_rz = 0.2;

    int num_tracked_feats = 250; // We should get this from the FeatureTrackingParameters
    int min_num_supporting_feats_to_correct = 8;

    int min_num_frames_for_new_rb = 20;
};

namespace RigidBodyPredictionStrategies
{
enum RigidBodyPredictionStrategy
{
    Velocity,
    Brake,
    Kinematic,

    COUNT
};
}
using RigidBodyPredictionStrategies::RigidBodyPredictionStrategy;

struct RigidBodyPrediction
{
    UncertainPose pose = UncertainPose::Identity();
    UncertainVelocity velocity = UncertainVelocity::Zero();

    FeaturePointCloud::Ptr measurement_pc{new FeaturePointCloud()};
    std::map<int, FeaturePosition> measurement_map;
};

class RigidBodyEKF
{
public:
    typedef std::vector<Displacement> Trajectory;

    RigidBodyEKF(int id,
                 Trajectory const& initialTrajectory,
                 Twist initialVelocity,
                 RigidBodyEKFParameters const* params,
                 FeatureDatabase* featureDb);

    virtual ~RigidBodyEKF() = default;

    virtual void predictState(double timeDelta);

    void predictMeasurement();

    virtual void correctState();

    void estimateBestPredictionAndSupportingFeatures();

    virtual void addSupportingFeature(int supporting_feat_id);

    void doNotUsePredictionFromHigherLevel()
    {
        use_predicted_state_from_kh = false;
    }

    FeaturePosition predictFeatureLocation(Feature const& feature,
                                           Displacement const& predicted_pose,
                                           bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const;

    void addPredictedFeatureLocation(FeaturePosition predicted_location_velocity, FeaturePosition predicted_location_brake, int feature_id);

    RigidBodyState getState() const;

    void setPredictedState(RigidBodyState const& state);

    FeaturePointCloud::Ptr getBestPredictedMeasurement() const;

public:
    std::set<int> supporting_features_ids;
    // Current pose of the rigid body
    UncertainPose pose;

    int id = 0;

    Eigen::Vector3d initial_location_of_centroid;
    Trajectory trajectory;

private:

    Eigen::Vector3d getLocationOfFeatureAtBirthOfRB(Feature const& feature,
                                                    bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const;

    // Uh, we need to make this protected, in order to implement the StaticEnvironmentFilter
protected:

    // First derivative of the pose
    UncertainVelocity velocity;

    double currentTimeDelta = 0.0;

    RigidBodyPrediction predictions[RigidBodyPredictionStrategies::COUNT];
    int bestPredictionIndex = 0;

    bool use_predicted_state_from_kh = false;
    bool use_predicted_measurement_from_kh = false;

    Eigen::MatrixXd G_t_memory;
    Eigen::VectorXd R_inv_times_innovation_memory;

    RigidBodyEKFParameters const* params;
    FeatureDatabase const* featureDb;
};

}
