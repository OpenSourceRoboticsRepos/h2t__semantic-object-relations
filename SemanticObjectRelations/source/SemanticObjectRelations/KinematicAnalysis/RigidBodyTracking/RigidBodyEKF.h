#pragma once

#include "RigidBodyState.h"

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureTypes.h>
#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <Eigen/Core>
#include <Eigen/Lgsm>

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

class RigidBodyEKF
{
public:
    typedef std::vector<Eigen::Matrix4d> Trajectory;

    RigidBodyEKF(Trajectory const& trajectory,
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
                                       Eigen::Matrix4d const& predicted_pose,
                                       bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const;

    void addPredictedFeatureLocation(FeaturePosition predicted_location_velocity, FeaturePosition predicted_location_brake, int feature_id);

    RigidBodyState getState() const;

    void setPredictedState(RigidBodyState const& state);

public:
    FeaturePointCloud::Ptr predicted_measurement;
    std::set<int> supporting_features_ids;
    Eigen::Matrix4d pose;
    int id = 0;

    FeaturePosition initial_location_of_centroid;
    Trajectory trajectory;

private:

    FeaturePosition getLocationOfFeatureAtBirthOfRB(Feature const& feature,
                                                    bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const;

    // Uh, we need to make this protected, in order to implement the StaticEnvironmentFilter
protected:

    // Current pose of the rigid body

    Eigen::Matrix<double, 6, 6> pose_covariance;
    // First derivative of the pose
    Twist velocity;
    Eigen::Matrix<double, 6, 6> velocity_covariance;

    Eigen::Matrix4d predicted_pose;
    Eigen::Matrix<double, 6, 6> predicted_pose_covariance;
    // First derivative of the pose
    Twist predicted_velocity;
    Eigen::Matrix<double, 6, 6> predicted_velocity_covariance;

    double currentTimeDelta = 0.0;

    // Predicted poses in exponential coordinates
    Eigen::Matrix4d predicted_pose_vh;   // Predicted pose based on the velocity hypothesis/model
    Eigen::Matrix4d predicted_pose_bh;   // Predicted pose based on the brake-event hypothesis/model
    Eigen::Matrix4d predicted_delta_pose_kh;   // Predicted change in pose based on the kinematic hypothesis/model
    Eigen::Matrix4d predicted_pose_kh;   // Predicted pose based on the kinematic hypothesis/model

    Eigen::Matrix<double, 6, 6> predicted_pose_cov_vh; // Predicted pose covariance based on the velocity hypothesis/model
    Eigen::Matrix<double, 6, 6> predicted_pose_cov_bh; // Predicted pose covariance based on the brake hypothesis/model
    Eigen::Matrix<double, 6, 6> predicted_pose_cov_kh; // Predicted pose covariance based on the kinematic hypothesis/model

    Twist predicted_velocity_vh;   // Predicted pose based on the velocity hypothesis/model
    Twist predicted_velocity_bh;   // Predicted pose based on the brake-event hypothesis/model
    Twist predicted_velocity_kh;   // Predicted pose based on the kinematic hypothesis/model

    Eigen::Matrix<double, 6, 6> predicted_velocity_cov_vh; // Predicted velocity covariance based on the velocity hypothesis/model
    Eigen::Matrix<double, 6, 6> predicted_velocity_cov_bh; // Predicted velocity covariance based on the brake hypothesis/model
    Eigen::Matrix<double, 6, 6> predicted_velocity_cov_kh; // Predicted velocity covariance based on the kinematic hypothesis/model

    // Do these need to be shared_ptr? Can we store some as value?
    FeaturePointCloud::Ptr features_predicted;
    FeaturePointCloud::Ptr features_at_birth;

    FeaturePointCloud::Ptr predicted_measurement_pc_vh;
    FeaturePointCloud::Ptr predicted_measurement_pc_bh;
    FeaturePointCloud::Ptr predicted_measurement_pc_kh;

    std::map<int, FeaturePosition> predicted_measurement_map_vh;
    std::map<int, FeaturePosition> predicted_measurement_map_bh;
    std::map<int, FeaturePosition> predicted_measurement_map_kh;


    std::map<int, FeaturePosition> predicted_measurement_map;

    bool use_predicted_state_from_kh = false;
    bool use_predicted_measurement_from_kh = false;


    Eigen::MatrixXd G_t_memory;
    Eigen::VectorXd R_inv_times_innovation_memory;

    Eigen::Matrix<double, 3, 6> D_T_p0_circle;

    RigidBodyEKFParameters const* params;
    FeatureDatabase const* featureDb;
};

}
