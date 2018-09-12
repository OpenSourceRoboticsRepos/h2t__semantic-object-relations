#pragma once

#include <SemanticObjectRelations/KinematicAnalysis/RigidBodyTracking/RigidBodyState.h>

#include <Eigen/Core>
#include <Eigen/Lgsm>

#include <vector>

namespace kinrel
{

struct JointTrackerParameters
{
    // FIXME: The loop period is used when predicting the next delta state-
    //        Why is knowledge about this parameter required?
    double loop_period = 1.0 / 30.0;

    // We always do a full analysis
    //int ks_analysis_type = 3;

    double disconnected_j_ne = 0.1;

    int likelihood_sample_num = 100;
    double sigma_delta_meas_uncertainty_linear = 0.03;
    double sigma_delta_meas_uncertainty_angular = 1.0;

    double prism_prior_cov_vel = 0.5;
    double prism_sigma_sys_noise_phi = 2.55;
    double prism_sigma_sys_noise_theta = 2.55;
    double prism_sigma_sys_noise_pv = 0.9;
    double prism_sigma_sys_noise_pvd = 75.0;
    double prism_sigma_meas_noise = 0.9;

    double rev_prior_cov_vel = 1.0;
    double rev_sigma_sys_noise_phi = 2.55;
    double rev_sigma_sys_noise_theta = 2.55;
    double rev_sigma_sys_noise_px = 0.3;
    double rev_sigma_sys_noise_py = 0.3;
    double rev_sigma_sys_noise_pz = 0.3;
    double rev_sigma_sys_noise_rv = 5.1;
    double rev_sigma_sys_noise_rvd = 75.0;
    double rev_sigma_meas_noise = 0.05;

    double rev_min_rot_for_ee = 0.045;
    double rev_max_joint_distance_for_ee = 0.5;

    double rig_max_translation = 0.05;
    double rig_max_rotation = 0.1;

    int min_joint_age_for_ee = 3;

    // From the RigidBodyTrackerParameters
    int min_num_frames_for_new_rb = 20;
};

namespace JointTypes
{
enum JointType_
{
    Disconnected,
    Rigid,
    Prismatic,
    Revolute,

    COUNT
};
}
typedef JointTypes::JointType_ JointType;

const char* toString(JointType type);

struct JointMeasurement
{
    RigidBodyState r;
    RigidBodyState s;
};

class JointFilter
{
public:
    JointFilter();

    virtual ~JointFilter() = default;

    virtual void initialize();

    virtual void predictState(double time_interval) = 0;

    virtual void predictMeasurement() = 0;

    virtual void correctState() = 0;

    virtual void setMeasurement(JointMeasurement const& measurement, double timestamp);

    /**
     * @brief Return the normalized joint filter probability as p(Model|Data) = p(Data|Model) x p(Model) / p(Data)
     * where SUM_all_models( p(Model|Data) ) = 1
     *
     * @return double Normalized probability of this joint filter
     */
    virtual double getProbabilityOfJointFilter() const;

    virtual JointType getType() const = 0;

    virtual RigidBodyState getPredictedStateInSensorFrame() const = 0;

    virtual void estimateMeasurementHistoryLikelihood() = 0;

    virtual void estimateUnnormalizedModelProbability() = 0;

public:
    void setParams(JointTrackerParameters const& params);

    void setID(int id) { joint_id = id; }

    void setInitialMeasurement(JointMeasurement const& measurement,
                               Eigen::Displacementd rrb_pose_at_srb_birthday_in_sf,
                               Eigen::Displacementd srb_pose_at_srb_birthday_in_sf);

    void setNormalizingTerm(double normalizing_term);

    double getUnnormalizedProbabilityOfJointFilter() const
    {
        return unnormalized_model_probability;
    }

public:
    Eigen::Vector3d joint_position = Eigen::Vector3d::Zero();
    Eigen::Vector3d joint_orientation = Eigen::Vector3d::UnitX();
    double joint_state = 0.0;
    int joint_id = -1;

    double joint_orientation_phi = 0.0;
    double joint_orientation_theta = 0.0;
    Eigen::Matrix2d uncertainty_joint_orientation_phitheta = Eigen::Matrix2d::Identity();

protected:
    JointTrackerParameters const* params;

    double unnormalized_model_probability = 0.0;

    double uncertainty_joint_state = 0.0;
    double joint_velocity = 0.0;
    double uncertainty_joint_velocity = 0.0;

    double measurements_likelihood = 0.0;
    double model_prior_probability = 1.0/4.0;

    Eigen::Matrix3d uncertainty_joint_position = Eigen::Matrix3d::Identity();


    Eigen::Displacementd rrb_current_pose_in_sf = Eigen::Displacementd::Identity();
    Eigen::Displacementd rrb_previous_pose_in_sf = Eigen::Displacementd::Identity();
    Eigen::Twistd rrb_current_vel_in_sf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Eigen::Displacementd srb_current_pose_in_sf = Eigen::Displacementd::Identity();
    Eigen::Twistd srb_current_vel_in_sf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);

    //Eigen::Twistd srb_initial_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Eigen::Displacementd srb_initial_pose_in_rrbf;
    Covariance6D srb_initial_pose_cov_in_rrbf;
    Eigen::Twistd srb_current_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Covariance6D srb_current_pose_cov_in_rrbf;
    Eigen::Twistd srb_previous_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Eigen::Displacementd srb_predicted_pose_in_rrbf = Eigen::Displacementd::Identity();
    //Eigen::Twistd srb_previous_predicted_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Eigen::Twistd current_delta_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Covariance6D current_delta_pose_cov_in_rrbf;
    Eigen::Twistd previous_delta_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);
    Eigen::Twistd predicted_delta_pose_in_rrbf = Eigen::Twistd(0.,0.,0.,0.,0.,0.);

    Covariance6D rrb_pose_cov_in_sf =  Eigen::Matrix<double, 6, 6>::Zero();
    Covariance6D rrb_vel_cov_in_sf =  Eigen::Matrix<double, 6, 6>::Zero();
    Covariance6D srb_pose_cov_in_sf =  Eigen::Matrix<double, 6, 6>::Zero();
    Covariance6D srb_vel_cov_in_sf = Eigen::Matrix<double, 6, 6>::Zero();

    std::vector<Eigen::Displacementd> delta_poses_in_rrbf;

    double normalizing_term = 1.0;

    // To have a memory of the turns in the revolute joint
    bool inverted_delta_srb_pose_in_rrbf = false;
    bool from_inverted_to_non_inverted = false;
    bool from_non_inverted_to_inverted = false;

    // Memory of all joint states so far
    std::vector<double> joint_states_all;

    Eigen::Vector3d rrb_centroid_in_sf;
    Eigen::Vector3d srb_centroid_in_sf;

    double measurement_timestamp = 0.0;
    int rrb_id = 0;
};

}
