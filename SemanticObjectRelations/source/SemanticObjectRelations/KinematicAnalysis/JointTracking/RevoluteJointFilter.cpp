#include "RevoluteJointFilter.h"

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <bfl/pdf/linearanalyticconditionalgaussian.h>
#include <bfl/pdf/analyticconditionalgaussian.h>
#include <bfl/pdf/analyticconditionalgaussian_additivenoise.h>
#include <bfl/wrappers/matrix/matrix_wrapper.h>
#include <bfl/filter/extendedkalmanfilter.h>
#include <bfl/model/linearanalyticsystemmodel_gaussianuncertainty.h>
#include <bfl/model/analyticmeasurementmodel_gaussianuncertainty.h>
#include <bfl/model/measurementmodel.h>
#include "pdf/NonLinearRevoluteMeasurementPdf.h"

#include <boost/math/special_functions/round.hpp>

namespace kinrel
{


// Dimensions of the system state of the filter that tracks a revolute joint: orientation (2 values), position (3 values), joint variable, and joint velocity
#define REV_STATE_DIM 7
#define MEAS_DIM 6

/**
 * EKF internal state:
 *
 * x(1) =  RevJointOrientation_phi
 * x(2) =  RevJointOrientation_theta
 * RevJointOrientation is represented in spherical coords
 * x(3) = RevJointPosition_x
 * x(4) = RevJointPosition_y
 * x(5) = RevJointPosition_z
 * x(6) = RevJointVariable
 * x(7) = RevJointVariable_d
 *
 * EKF measurement:
 *
 * m(1) = TwistLinearPart_x
 * m(2) = TwistLinearPart_y
 * m(3) = TwistLinearPart_z
 * m(4) = TwistAngularPart_x
 * m(5) = TwistAngularPart_y
 * m(6) = TwistAngularPart_z
 */

RevoluteJointFilter::RevoluteJointFilter()
{
}

RevoluteJointFilter::~RevoluteJointFilter()
{
}

RevoluteJointFilter& RevoluteJointFilter::operator = (RevoluteJointFilter&& other)
{
    JointFilter::operator=(std::move(other));

    sys_PDF = std::move(other.sys_PDF);
    sys_MODEL = std::move(other.sys_MODEL);
    meas_PDF = std::move(other.meas_PDF);
    meas_MODEL = std::move(other.meas_MODEL);
    ekf = std::move(other.ekf);

    accumulated_rotation = other.accumulated_rotation;
    initial_joint_orientation = other.initial_joint_orientation;
    linear_part = other.linear_part;
    ori_cross_linear = other.ori_cross_linear;
    initial_joint_state = other.initial_joint_state;

    return *this;
}

RevoluteJointFilter::RevoluteJointFilter(RevoluteJointFilter&& other)
{
    *this = std::move(other);
}

void RevoluteJointFilter::initialize()
{
    try
    {

    JointFilter::initialize();

    joint_orientation = Eigen::Vector3d(current_delta_pose_in_rrbf.rx(),
                                        current_delta_pose_in_rrbf.ry(),
                                        current_delta_pose_in_rrbf.rz());
    joint_state = joint_orientation.norm();
    //this->_joint_velocity = this->_joint_state/(this->_loop_period_ns/1e9);
    // Setting it to 0 is better.
    // The best approximation would be to (this->_joint_state/num_steps_to_joint_state)/(this->_loop_period_ns/1e9)
    // but we don't know how many steps passed since we estimated the first time the joint variable
    joint_velocity = 0.0;

    joint_states_all.push_back(joint_state);

#if 1
    Eigen::Matrix4d ht = current_delta_pose_in_rrbf.exp().toHomogeneousMatrix();
    joint_position = ht.block<3,1>(0,3) - ht.block<3,3>(0,0)*ht.block<3,1>(0,3);
//#else
    linear_part = Eigen::Vector3d(current_delta_pose_in_rrbf.vx(),
                                  current_delta_pose_in_rrbf.vy(),
                                  current_delta_pose_in_rrbf.vz());
    initial_joint_state = joint_state;
    double joint_state2 = joint_state * joint_state;
    ori_cross_linear = joint_orientation.cross(linear_part);
    joint_position = (1.0 / joint_state2) * joint_orientation.cross(linear_part);
#endif
    initial_joint_orientation = joint_orientation;
    joint_orientation.normalize();

    //this->_initializeSystemModel();
    {
        // create SYSTEM MODEL
        BFL::Matrix A(REV_STATE_DIM, REV_STATE_DIM);
        A = 0.;
        for (unsigned int i = 1; i <= REV_STATE_DIM; i++)
        {
            A(i, i) = 1.0;
        }
        double deltaTime = params->loop_period;
        // Adding the velocity to the position of the joint variable
        A(6, 7) = deltaTime;

        BFL::ColumnVector sys_noise_MU(REV_STATE_DIM);
        sys_noise_MU = 0;

        BFL::SymmetricMatrix sys_noise_COV(REV_STATE_DIM);
        sys_noise_COV = 0.0;
        double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;
        sys_noise_COV(1, 1) = params->rev_sigma_sys_noise_phi * deltaTime3; // PHI
        sys_noise_COV(2, 2) = params->rev_sigma_sys_noise_theta * deltaTime3; // THETA
        sys_noise_COV(3, 3) = params->rev_sigma_sys_noise_px * deltaTime3; // Px
        sys_noise_COV(4, 4) = params->rev_sigma_sys_noise_py * deltaTime3; // Py
        sys_noise_COV(5, 5) = params->rev_sigma_sys_noise_pz * deltaTime3; // Pz
        sys_noise_COV(6, 6) = params->rev_sigma_sys_noise_rv * deltaTime3; // pv
        sys_noise_COV(7, 7) = params->rev_sigma_sys_noise_rvd * deltaTime; // d(pv)/dt

        // Initialize System Model
        BFL::Gaussian system_uncertainty_PDF(sys_noise_MU, sys_noise_COV);
        sys_PDF.reset(new BFL::LinearAnalyticConditionalGaussian(A, system_uncertainty_PDF));
        sys_MODEL.reset(new BFL::LinearAnalyticSystemModelGaussianUncertainty(sys_PDF.get()));
    }
    //this->_initializeMeasurementModel();
    {
        // create MEASUREMENT MODEL
        BFL::ColumnVector meas_noise_MU(MEAS_DIM);
        meas_noise_MU = 0.0;
        BFL::SymmetricMatrix meas_noise_COV(MEAS_DIM);
        meas_noise_COV = 0.0;
        for (unsigned int i = 1; i <= MEAS_DIM; i++)
            meas_noise_COV(i, i) = params->rev_sigma_meas_noise;

        BFL::Gaussian meas_uncertainty_PDF(meas_noise_MU, meas_noise_COV);

        meas_PDF.reset(new BFL::NonLinearRevoluteMeasurementPdf(meas_uncertainty_PDF));
        meas_MODEL.reset(new BFL::AnalyticMeasurementModelGaussianUncertainty(meas_PDF.get()));
    }
    //this->_initializeEKF();
    {
        BFL::ColumnVector prior_MU(REV_STATE_DIM);
        prior_MU = 0.0;

        BFL::SymmetricMatrix prior_COV(REV_STATE_DIM);
        prior_COV = 0.0;

        // This is weird but happens when working with synthetic data
        // We don't want to divide by 0!
        if (joint_orientation.x() == 0.0)
        {
            joint_orientation.x() = 1.0e-6;
        }

        prior_MU(1) = std::atan2(joint_orientation.y(), joint_orientation.x());
        prior_MU(2) = std::acos(joint_orientation.z());
        prior_MU(3) = joint_position.x();
        prior_MU(4) = joint_position.y();
        prior_MU(5) = joint_position.z();
        prior_MU(6) = joint_state;
        prior_MU(7) = joint_velocity;


        for (int i = 1; i <= REV_STATE_DIM; i++)
        {
            prior_COV(i, i) = params->rev_prior_cov_vel;
        }

        BFL::Gaussian prior_PDF(prior_MU, prior_COV);

        ekf.reset(new BFL::ExtendedKalmanFilter(prior_PDF.Clone()));
    }

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in RevoluteJointFilter::initialize()";
        throw ex;
    }
}

void RevoluteJointFilter::predictState(double time_interval)
{
    try
    {
    // Estimate the new cov matrix depending on the time elapsed between the previous and the current measurement
    BFL::SymmetricMatrix sys_noise_COV(REV_STATE_DIM);
    sys_noise_COV = 0.0;

    double deltaTime = time_interval;
    double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;

    // CHECK: Why are some covariance values scaled with the cubic time?
    sys_noise_COV(1, 1) = params->rev_sigma_sys_noise_phi * deltaTime3; // PHI
    sys_noise_COV(2, 2) = params->rev_sigma_sys_noise_theta * deltaTime3; // THETA
    sys_noise_COV(3, 3) = params->rev_sigma_sys_noise_px * deltaTime3; // Px
    sys_noise_COV(4, 4) = params->rev_sigma_sys_noise_py * deltaTime3; // Py
    sys_noise_COV(5, 5) = params->rev_sigma_sys_noise_pz * deltaTime3; // Pz
    sys_noise_COV(6, 6) = params->rev_sigma_sys_noise_rv * deltaTime3; // pv
    sys_noise_COV(7, 7) = params->rev_sigma_sys_noise_rvd * deltaTime; // d(pv)/dt

    // Estimate the new updating matrix which also depends on the time elapsed between the previous and the current measurement
    // x(t+1) = x(t) + v(t) * delta_t
    BFL::Matrix A(REV_STATE_DIM, REV_STATE_DIM);
    A = 0.;
    for (unsigned int i = 1; i <= REV_STATE_DIM; i++)
    {
        A(i, i) = 1.0;
    }
    // Adding the velocity (times the time) to the position of the joint variable
    A(6, 7) = deltaTime;

    sys_PDF->MatrixSet(0, A);
    sys_PDF->AdditiveNoiseSigmaSet(sys_noise_COV);
    //The system update
    ekf->Update(sys_MODEL.get());

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in RevoluteJointFilter::predictState()";
        throw ex;
    }
}

void RevoluteJointFilter::predictMeasurement()
{
    try
    {

    BFL::ColumnVector empty;
    BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();

    BFL::ColumnVector predicted_delta_pose_in_rrbf = meas_MODEL->PredictionGet(empty, state_updated_state);

    this->predicted_delta_pose_in_rrbf = Eigen::Twistd(
                predicted_delta_pose_in_rrbf(4),
                predicted_delta_pose_in_rrbf(5),
                predicted_delta_pose_in_rrbf(6),
                predicted_delta_pose_in_rrbf(1),
                predicted_delta_pose_in_rrbf(2),
                predicted_delta_pose_in_rrbf(3));

    Eigen::Displacementd predicted_delta = this->predicted_delta_pose_in_rrbf.exp(1e-20);
    Eigen::Displacementd T_rrbf_srbf_t0 = this->srb_initial_pose_in_rrbf;
    Eigen::Displacementd T_rrbf_srbf_t_next = predicted_delta * T_rrbf_srbf_t0;

    srb_predicted_pose_in_rrbf = T_rrbf_srbf_t_next.log(1.0e-20);

    bool change = false;
    srb_predicted_pose_in_rrbf = unwrapTwist(srb_predicted_pose_in_rrbf, T_rrbf_srbf_t_next, srb_previous_predicted_pose_in_rrbf, change);

    srb_previous_predicted_pose_in_rrbf = srb_predicted_pose_in_rrbf;

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in RevoluteJointFilter::predictMeasurement()";
        throw ex;
    }
}

void RevoluteJointFilter::correctState()
{
    try
    {

    BFL::ColumnVector updated_state = ekf->PostGet()->ExpectedValueGet();
    BFL::ColumnVector rb2_measured_delta_relative_pose_cv(MEAS_DIM);
    rb2_measured_delta_relative_pose_cv = 0.;
    rb2_measured_delta_relative_pose_cv(1) = current_delta_pose_in_rrbf.vx();
    rb2_measured_delta_relative_pose_cv(2) = current_delta_pose_in_rrbf.vy();
    rb2_measured_delta_relative_pose_cv(3) = current_delta_pose_in_rrbf.vz();
    rb2_measured_delta_relative_pose_cv(4) = current_delta_pose_in_rrbf.rx();
    rb2_measured_delta_relative_pose_cv(5) = current_delta_pose_in_rrbf.ry();
    rb2_measured_delta_relative_pose_cv(6) = current_delta_pose_in_rrbf.rz();

    // Update the uncertainty on the measurement
    // The uncertainty on the measurement (the delta motion of the second rigid body wrt the reference rigid body) will be large if the measurement
    // is small and small if the measurement is large
    // Also at 2PI the uncertainty should be high (rotational periodicity of the exponential map)
    Eigen::Vector3d angular_component(current_delta_pose_in_rrbf.rx(), current_delta_pose_in_rrbf.ry(), current_delta_pose_in_rrbf.rz());
    double meas_uncertainty_factor = 1 / (1.0 - std::exp(
                                              -std::sin(angular_component.norm()/2.0)
                                              /params->sigma_delta_meas_uncertainty_angular));

    // Truncate the factor
    meas_uncertainty_factor = std::min(meas_uncertainty_factor, 1.0e6);

    BFL::SymmetricMatrix current_delta_pose_cov_in_rrbf(6);
    for (unsigned int i = 0; i < 6; i++)
    {
        for (unsigned int j = 0; j < 6; j++)
        {
            current_delta_pose_cov_in_rrbf(i + 1, j + 1) = this->current_delta_pose_cov_in_rrbf(i, j);
        }
    }

    meas_PDF->AdditiveNoiseSigmaSet(current_delta_pose_cov_in_rrbf * meas_uncertainty_factor);

    try {
        ekf->Update(meas_MODEL.get(), rb2_measured_delta_relative_pose_cv);
    } catch (std::exception const& ex)
    {
        ekf->Update(meas_MODEL.get(), rb2_measured_delta_relative_pose_cv);
        std::cerr << "Exception during EKF update\n";
        throw ex;
    }

    updated_state = ekf->PostGet()->ExpectedValueGet();

    joint_orientation(0) = std::sin(updated_state(2)) * std::cos(updated_state(1));
    joint_orientation(1) = std::sin(updated_state(2)) * std::sin(updated_state(1));
    joint_orientation(2) = std::cos(updated_state(2));

    BFL::SymmetricMatrix updated_uncertainty = ekf->PostGet()->CovarianceGet();

    for (int i=0; i < 3; i++)
    {
        joint_position(i) = updated_state(i+3);
        for (int j=0; j < 3; j++)
        {
            uncertainty_joint_position(i, j) = updated_uncertainty(i+3, j+3);
        }
    }

    double joint_state_before = joint_state;

    // This jump should happen if we are close to 2PI or -2PI rotation
    if (from_inverted_to_non_inverted)
    {
        accumulated_rotation = std::round(joint_state_before/(2*M_PI))*2*M_PI;
    }

    // This jump should happen if we are close to PI or -PI rotation
    if (from_non_inverted_to_inverted)
    {
        accumulated_rotation = std::round(joint_state_before/(M_PI))*2*M_PI;
    }

    joint_state = updated_state(6);

    // If we are inverting the twist is because we are in the interval (PI, 2PI) or (-PI, -2PI)
    if (inverted_delta_srb_pose_in_rrbf)
    {
        joint_state = accumulated_rotation - joint_state;
    }
    else
    {
        joint_state = accumulated_rotation + joint_state;
    }


    uncertainty_joint_state = updated_uncertainty(6,6);
    joint_velocity = updated_state(7);
    uncertainty_joint_velocity = updated_uncertainty(7,7);

    joint_orientation_phi = updated_state(1);
    joint_orientation_theta = updated_state(2);
    uncertainty_joint_orientation_phitheta(0,0) = updated_uncertainty(1, 1);
    uncertainty_joint_orientation_phitheta(0,1) = updated_uncertainty(1, 2);
    uncertainty_joint_orientation_phitheta(1,0) = updated_uncertainty(1, 2);
    uncertainty_joint_orientation_phitheta(1,1) = updated_uncertainty(2, 2);

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in RevoluteJointFilter::correctState()";
        throw ex;
    }
}

RigidBodyState RevoluteJointFilter::getPredictedStateInSensorFrame() const
{
    RigidBodyState result;

    double deltaTime = params->loop_period;

    {
        Eigen::Twistd delta_rrb_in_sf = rrb_current_vel_in_sf * deltaTime;
        Eigen::Displacementd T_sf_rrbf_next = (delta_rrb_in_sf.exp(1e-12) * rrb_current_pose_in_sf);

        Eigen::Displacementd T_rrbf_srbf_next = srb_predicted_pose_in_rrbf.exp(1e-12);

        Eigen::Displacementd T_sf_srbf_next = T_rrbf_srbf_next * T_sf_rrbf_next;

        result.pose = T_sf_srbf_next;


        // This call gives me the covariance of the predicted measurement: the relative pose between RBs
        BFL::ColumnVector empty;
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
        BFL::SymmetricMatrix measurement_cov = meas_MODEL->CovarianceGet(empty, state_updated_state);
        Covariance6D measurement_cov_eigen;
        for (int i = 0; i < 6; i++)
        {
            for (int j = 0; j < 6; j++)
            {
                measurement_cov_eigen(i, j) = measurement_cov(i+1, j+1);
            }
        }
        // I need the covariance of the absolute pose of the second RB, so I add the cov of the relative pose to the
        // cov of the reference pose. I need to "move" the second covariance to align it to the reference frame (see Barfoot)
        Covariance6D tranformed_cov = adjointXcovXadjointT(rrb_current_pose_in_sf, measurement_cov_eigen);
        Covariance6D new_pose_covariance = rrb_pose_cov_in_sf + tranformed_cov;

        result.poseCovariance = new_pose_covariance;
    }

    {
        Covariance6D adjoint = computeAdjoint(rrb_current_pose_in_sf);
        Eigen::Twistd predicted_delta_pose_in_sf = adjoint * (predicted_delta_pose_in_rrbf / deltaTime);

        result.velocity = predicted_delta_pose_in_sf;

        // This call gives me the covariance of the predicted measurement: the relative pose between RBs
        BFL::ColumnVector empty;
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
        BFL::SymmetricMatrix measurement_cov = meas_MODEL->CovarianceGet(empty, state_updated_state);
        for (int i=0; i < 6; i++)
        {
            for (int j=0; j < 6; j++)
            {
                 result.velocityCovariance(i, j) = measurement_cov(i+1, j+1);
            }
        }
    }

    return result;
}

}


void kinrel::RevoluteJointFilter::estimateMeasurementHistoryLikelihood()
{
    double accumulated_error = 0.;

    double p_one_meas_given_model_params = 0;
    double p_all_meas_given_model_params = 0;

    double sigma_translation = 0.05;
    double sigma_rotation = 0.2;

    BFL::ColumnVector updated_state = ekf->PostGet()->ExpectedValueGet();
    double phi = updated_state(1);
    double theta = updated_state(2);
    double sp = sin(phi);
    double cp = cos(phi);
    double st = sin(theta);
    double ct = cos(theta);

    double px = updated_state(3);
    double py = updated_state(4);
    double pz = updated_state(5);

    joint_states_all.push_back(updated_state(6));

    Eigen::Vector3d rev_joint_rotation_unitary = Eigen::Vector3d(cp * st, sp * st, ct);
    rev_joint_rotation_unitary.normalize();

    // Convert the screw attributes (line description) to a twist
    Eigen::Vector3d rev_joint_position = Eigen::Vector3d(px, py, pz);
    Eigen::Vector3d rev_joint_translation_unitary = (-rev_joint_rotation_unitary).cross(rev_joint_position);

    double counter = 0.;
    std::size_t trajectory_length = delta_poses_in_rrbf.size();
    std::size_t amount_samples = std::min(trajectory_length, (std::size_t)params->likelihood_sample_num);
    double delta_idx_samples = std::max(1.0, (double)trajectory_length / params->likelihood_sample_num);
    size_t current_idx = 0;

    double max_norm_of_deltas = 0;

    // Estimation of the quality of the parameters of the revolute joint
    // If the joint is revolute and the parameters are accurate, the joint axis orientation and position should not change over time
    // That means that the current orientation/position, multiplied by the amount of revolute displacement at each time step, should provide the delta in the relative
    // pose between ref and second rb at each time step
    // We test amount_samples of the relative trajectory
    // I check if the joint is too young or if there is too few rotation and the axis is very far away (a prismatic joint can be seen as a revolute joint where the
    // joint is far away)
    // We need to have memory here: if the rotation was once larger than the this->_rev_min_rot_for_ee could be that we returned to the starting relative pose

    for (size_t sample_idx = 0; sample_idx < amount_samples; sample_idx++)
    {
        current_idx = boost::math::round(sample_idx * delta_idx_samples);
        Eigen::Displacementd rb2_last_delta_relative_displ = delta_poses_in_rrbf.at(current_idx).exp(1e-12);

        max_norm_of_deltas = std::max(delta_poses_in_rrbf.at(current_idx).norm(), max_norm_of_deltas);

        Eigen::Vector3d rb2_last_delta_relative_translation = rb2_last_delta_relative_displ.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation = Eigen::Quaterniond(rb2_last_delta_relative_displ.qw(),
                                                                                 rb2_last_delta_relative_displ.qx(),
                                                                                 rb2_last_delta_relative_displ.qy(),
                                                                                 rb2_last_delta_relative_displ.qz());

        Eigen::Vector3d rev_joint_translation = joint_states_all.at(current_idx) * rev_joint_translation_unitary;
        Eigen::Vector3d rev_joint_rotation = joint_states_all.at(current_idx) * rev_joint_rotation_unitary;
        Eigen::Displacementd rb2_last_delta_relative_displ_rev_hyp = Eigen::Twistd( rev_joint_rotation.x(),
                                                                                    rev_joint_rotation.y(),
                                                                                    rev_joint_rotation.z(),
                                                                                    rev_joint_translation.x(),
                                                                                    rev_joint_translation.y(),
                                                                                    rev_joint_translation.z()).exp(1e-12);
        Eigen::Vector3d rb2_last_delta_relative_translation_rev_hyp = rb2_last_delta_relative_displ_rev_hyp.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation_rev_hyp = Eigen::Quaterniond(rb2_last_delta_relative_displ_rev_hyp.qw(),
                                                                                         rb2_last_delta_relative_displ_rev_hyp.qx(),
                                                                                         rb2_last_delta_relative_displ_rev_hyp.qy(),
                                                                                         rb2_last_delta_relative_displ_rev_hyp.qz());

        // Distance proposed by park and okamura in "Kinematic calibration using the product of exponentials formula"
        double translation_error = (rb2_last_delta_relative_translation - rb2_last_delta_relative_translation_rev_hyp).norm();
        Eigen::Quaterniond rotation_error = rb2_last_delta_relative_rotation.inverse() * rb2_last_delta_relative_rotation_rev_hyp;
        double rotation_error_angle = Eigen::Displacementd(0., 0., 0., rotation_error.w(), rotation_error.x(), rotation_error.y(), rotation_error.z()).log(1e-12).norm();

        accumulated_error += translation_error + std::fabs(rotation_error_angle);

        p_one_meas_given_model_params = (1.0/(sigma_translation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(translation_error/sigma_translation, 2)) *
                (1.0/(sigma_rotation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(rotation_error_angle/sigma_rotation, 2));

        p_all_meas_given_model_params += (p_one_meas_given_model_params/(double)amount_samples);

        counter++;
    }

    if(counter != 0)
    {
        measurements_likelihood = p_all_meas_given_model_params;
    }
    else
    {
        measurements_likelihood = 1.0e-5;
    }
}

void kinrel::RevoluteJointFilter::estimateUnnormalizedModelProbability()
{
    Eigen::Vector3d point1_in_rrbf = joint_position + 100 * joint_orientation;
    Eigen::Vector3d point2_in_rrbf = joint_position - 100 * joint_orientation;

    // The joint position and orientation are in rrb frame.

    double p_params_given_model = 1;
    double max_joint_distance_for_ee = params->rev_max_joint_distance_for_ee;

    // We only measure the distance to the reference rb if it is not the static environment!
    double distance_to_rrb = 0;
    if(rrb_id != 0)
    {
        distance_to_rrb = (point2_in_rrbf- point1_in_rrbf).cross(point1_in_rrbf).norm()/((point2_in_rrbf - point1_in_rrbf).norm());
        p_params_given_model *= (1.0/(max_joint_distance_for_ee*sqrt(2.0*M_PI))) *
                exp((-1.0/2.0)*pow(distance_to_rrb/max_joint_distance_for_ee, 2));
    }

    Eigen::Vector4d point1_in_rrbf_homo(point1_in_rrbf.x(), point1_in_rrbf.y(), point1_in_rrbf.z(), 1.0);
    Eigen::Vector4d point1_in_sf_homo = rrb_current_pose_in_sf.toHomogeneousMatrix()*point1_in_rrbf_homo;
    Eigen::Vector3d point1_in_sf(point1_in_sf_homo[0],point1_in_sf_homo[1],point1_in_sf_homo[2]);

    Eigen::Vector4d point2_in_rrbf_homo(point2_in_rrbf.x(), point2_in_rrbf.y(), point2_in_rrbf.z(), 1.0);
    Eigen::Vector4d point2_in_sf_homo = rrb_current_pose_in_sf.toHomogeneousMatrix()*point2_in_rrbf_homo;
    Eigen::Vector3d point2_in_sf(point2_in_sf_homo[0],point2_in_sf_homo[1],point2_in_sf_homo[2]);

    double distance_to_srb = ((point2_in_sf - point1_in_sf).cross(point1_in_sf - srb_centroid_in_sf)).norm()/((point2_in_sf - point1_in_sf).norm());

    p_params_given_model *= (1.0/(max_joint_distance_for_ee*sqrt(2.0*M_PI))) *
            exp((-1.0/2.0)*pow(distance_to_srb/max_joint_distance_for_ee, 2));

    unnormalized_model_probability = model_prior_probability * measurements_likelihood * p_params_given_model;
}
