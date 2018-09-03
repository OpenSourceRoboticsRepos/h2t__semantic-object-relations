#include "RigidJointFilter.h"

#include <boost/math/special_functions/round.hpp>

namespace kinrel
{

RigidJointFilter::RigidJointFilter()
{
    // JointFilter state
    measurements_likelihood = 1.0;

    // RigidJointFilter state
    motion_memory_prior = 1.0;
}

void RigidJointFilter::initialize()
{
    // FIXME: This call should not be necessary! Split into parent initialize() and initializeImpl()
    JointFilter::initialize();

    // Initially the most probable joint type is rigid
    measurements_likelihood = 1.0;
}

void RigidJointFilter::predictState(double time_interval)
{
    // Do nothing
}

void RigidJointFilter::predictMeasurement()
{
    // We predict no motion
    predicted_delta_pose_in_rrbf = Eigen::Twistd::Zero();

    static const double ACCURACY = 1.0e-20;
    Eigen::Displacementd predicted_delta = predicted_delta_pose_in_rrbf.exp(ACCURACY);
    Eigen::Displacementd T_rrbf_srbf_t0 = srb_initial_pose_in_rrbf.exp(ACCURACY);
    Eigen::Displacementd T_rrbf_srbf_t_next = predicted_delta * T_rrbf_srbf_t0;

    srb_predicted_pose_in_rrbf = T_rrbf_srbf_t_next.log(ACCURACY);
}

void RigidJointFilter::correctState()
{
    // Do nothing
}

RigidBodyState RigidJointFilter::getPredictedStateInSensorFrame() const
{
    RigidBodyState result;

    // The delta in the pose of the SRB is the delta in the pose of the RRB (its velocity!)
    result.velocity = rrb_current_vel_in_sf;
    result.velocityCovariance = rrb_vel_cov_in_sf;

    {
        Eigen::Twistd delta_rrb_in_sf = rrb_current_vel_in_sf * params->loop_period;
        Eigen::Twistd rrb_next_pose_in_sf = (delta_rrb_in_sf.exp(1e-12)*rrb_current_pose_in_sf.exp(1e-12)).log(1e-12);

        //Eigen::Twistd rrb_next_pose_in_sf = this->_rrb_current_pose_in_sf + this->_rrb_current_vel_in_sf;
        // FIXME: This has already been calculated above!
        Eigen::Displacementd T_sf_rrbf_next = rrb_next_pose_in_sf.exp(1e-12);
        Eigen::Displacementd T_rrbf_srbf_next = srb_predicted_pose_in_rrbf.exp(1e-12);

        Eigen::Displacementd T_sf_srbf_next = T_rrbf_srbf_next * T_sf_rrbf_next;

        Eigen::Twistd srb_next_pose_in_sf = T_sf_srbf_next.log(1e-12);

        result.pose = srb_next_pose_in_sf;
        result.poseCovariance = rrb_pose_cov_in_sf;
    }

    return result;
}

}


void kinrel::RigidJointFilter::estimateMeasurementHistoryLikelihood()
{
    double p_one_meas_given_model_params = 0;
    double p_all_meas_given_model_params = 0;

    double sigma_translation = 0.05;
    double sigma_rotation = 0.2;

    double accumulated_error = 0.;

    double frame_counter = 0.;

    // Estimate the number of samples used for likelihood estimation
    size_t trajectory_length = delta_poses_in_rrbf.size();
    size_t amount_samples = std::min(trajectory_length, (size_t)params->likelihood_sample_num);

    // Estimate the delta for the iterator over the number of samples
    // This makes that we take _likelihood_sample_num uniformly distributed over the whole trajectory, instead of the last _likelihood_sample_num
    double delta_idx_samples = (double)std::max(1., (double)trajectory_length/(double)params->likelihood_sample_num);

    size_t current_idx = 0;

    // We test the last window_length motions
    for (size_t sample_idx = 0; sample_idx < amount_samples; sample_idx++)
    {
        current_idx = boost::math::round(sample_idx*delta_idx_samples);
        Eigen::Displacementd rb2_last_delta_relative_displ = delta_poses_in_rrbf.at(current_idx).exp(1e-12);
        Eigen::Vector3d rb2_last_delta_relative_translation = rb2_last_delta_relative_displ.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation = Eigen::Quaterniond(rb2_last_delta_relative_displ.qw(),
                                                                                 rb2_last_delta_relative_displ.qx(),
                                                                                 rb2_last_delta_relative_displ.qy(),
                                                                                 rb2_last_delta_relative_displ.qz());

        Eigen::Vector3d rigid_joint_translation = Eigen::Vector3d(0.,0.,0.);
        Eigen::Displacementd rb2_last_delta_relative_displ_rigid_hyp = Eigen::Twistd(0.,
                                                                                     0.,
                                                                                     0.,
                                                                                     rigid_joint_translation.x(),
                                                                                     rigid_joint_translation.y(),
                                                                                     rigid_joint_translation.z()).exp(1e-12);
        Eigen::Vector3d rb2_last_delta_relative_translation_rigid_hyp = rb2_last_delta_relative_displ_rigid_hyp.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation_rigid_hyp = Eigen::Quaterniond(rb2_last_delta_relative_displ_rigid_hyp.qw(),
                                                                                           rb2_last_delta_relative_displ_rigid_hyp.qx(),
                                                                                           rb2_last_delta_relative_displ_rigid_hyp.qy(),
                                                                                           rb2_last_delta_relative_displ_rigid_hyp.qz());

        // Distance proposed by park and okamura in "Kinematic calibration using the product of exponentials formula"
        double translation_error = (rb2_last_delta_relative_translation - rb2_last_delta_relative_translation_rigid_hyp).norm();

        if (translation_error > params->rig_max_rotation)
        {
            motion_memory_prior = 0.0;
        }

        Eigen::Quaterniond rotation_error = rb2_last_delta_relative_rotation.inverse() * rb2_last_delta_relative_rotation_rigid_hyp;
        double rotation_error_angle = Eigen::Displacementd(0., 0., 0., rotation_error.w(),rotation_error.x(), rotation_error.y(),rotation_error.z()).log(1e-12).norm();


        if (rotation_error_angle > params->rig_max_rotation)
        {
            motion_memory_prior = 0.0;
        }

        accumulated_error += translation_error + std::fabs(rotation_error_angle);

        p_one_meas_given_model_params = (1.0/(sigma_translation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(translation_error/sigma_translation, 2)) *
                (1.0/(sigma_rotation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(rotation_error_angle/sigma_rotation, 2));

        p_all_meas_given_model_params += (p_one_meas_given_model_params/(double)amount_samples);

        frame_counter++;
    }

    measurements_likelihood = p_all_meas_given_model_params;
}

void kinrel::RigidJointFilter::estimateUnnormalizedModelProbability()
{
    unnormalized_model_probability = model_prior_probability * measurements_likelihood * motion_memory_prior;
}
