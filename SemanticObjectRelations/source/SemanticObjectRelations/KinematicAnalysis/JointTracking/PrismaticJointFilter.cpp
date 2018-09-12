#include "PrismaticJointFilter.h"

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <bfl/pdf/linearanalyticconditionalgaussian.h>
#include <bfl/pdf/analyticconditionalgaussian.h>
#include <bfl/pdf/analyticconditionalgaussian_additivenoise.h>
#include <bfl/wrappers/matrix/matrix_wrapper.h>
#include <bfl/filter/extendedkalmanfilter.h>
#include <bfl/model/linearanalyticsystemmodel_gaussianuncertainty.h>
#include <bfl/model/analyticmeasurementmodel_gaussianuncertainty.h>
#include <bfl/model/measurementmodel.h>
#include "pdf/NonLinearPrismaticMeasurementPdf.h"

#include <boost/math/special_functions/round.hpp>

namespace kinrel
{


// Dimensions of the system state of the filter that tracks a prismatic joint: orientation (2 values), joint variable, and joint velocity
#define PRISM_STATE_DIM 4
#define MEAS_DIM 6

/**
 * EKF internal state:
 *
 * x(1) =  PrismJointOrientation_phi
 * x(2) =  PrismJointOrientation_theta
 * PrismJointOrientation is represented in spherical coords
 * NOTE: I try to keep theta between 0 and pi and phi between 0 and two pi
 * x(4) = PrismJointVariable
 * x(5) = PrismJointVariable_d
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

PrismaticJointFilter::PrismaticJointFilter()
{
}

PrismaticJointFilter::~PrismaticJointFilter()
{
}

PrismaticJointFilter& PrismaticJointFilter::operator =(PrismaticJointFilter&& other)
{
    JointFilter::operator=(std::move(other));

    sys_PDF = std::move(other.sys_PDF);
    sys_MODEL = std::move(other.sys_MODEL);
    meas_PDF = std::move(other.meas_PDF);
    meas_MODEL = std::move(other.meas_MODEL);
    ekf = std::move(other.ekf);

    return *this;
}

PrismaticJointFilter::PrismaticJointFilter(PrismaticJointFilter&& other)
{
    *this = std::move(other);
}

void PrismaticJointFilter::initialize()
{
    try
    {
    JointFilter::initialize();


    joint_orientation = Eigen::Vector3d(
                current_delta_pose_in_rrbf.vx(),
                current_delta_pose_in_rrbf.vy(),
                current_delta_pose_in_rrbf.vz());
    joint_state = joint_orientation.norm();

    joint_states_all.push_back(joint_state);
    //this->_joint_velocity = this->_joint_state/(this->_loop_period_ns/1e9);
    // Setting it to 0 is better.
    // The best approximation would be to (this->_rev_variable/num_steps_to_rev_variable)/(this->_loop_period_ns/1e9)
    // but we don't know how many steps passed since we estimated the first time the joint variable
    joint_velocity = 0.0;
    joint_orientation.normalize();

    // The position of the prismatic joint is the centroid of the features that belong to the second rigid body (in RBF)
    Eigen::Displacementd current_ref_pose_displ = rrb_current_pose_in_sf;
    Eigen::Affine3d current_ref_pose;
    current_ref_pose.matrix() = current_ref_pose_displ.toHomogeneousMatrix();
    joint_position = current_ref_pose.inverse() * srb_centroid_in_sf;

    // this->_initializeSystemModel();
    {
        // create SYSTEM MODEL
        BFL::Matrix A(PRISM_STATE_DIM, PRISM_STATE_DIM);
        A = 0.;
        for (unsigned int i = 1; i <= PRISM_STATE_DIM; i++)
        {
            A(i, i) = 1.0;
        }
        // Adding the velocity (times the time) to the position of the joint variable
        double deltaTime = params->loop_period;
        A(3, 4) = deltaTime;

        BFL::ColumnVector sys_noise_MU(PRISM_STATE_DIM);
        sys_noise_MU = 0;

        BFL::SymmetricMatrix sys_noise_COV(PRISM_STATE_DIM);
        sys_noise_COV = 0.0;
        double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;
        sys_noise_COV(1, 1) = params->prism_sigma_sys_noise_phi * deltaTime3;
        sys_noise_COV(2, 2) = params->prism_sigma_sys_noise_theta * deltaTime3;
        sys_noise_COV(3, 3) = params->prism_sigma_sys_noise_pv * deltaTime3;
        sys_noise_COV(4, 4) = params->prism_sigma_sys_noise_pvd * deltaTime;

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
            meas_noise_COV(i, i) = params->prism_sigma_meas_noise;

        BFL::Gaussian meas_uncertainty_PDF(meas_noise_MU, meas_noise_COV);

        meas_PDF.reset(new BFL::NonLinearPrismaticMeasurementPdf(meas_uncertainty_PDF));
        meas_MODEL.reset(new BFL::AnalyticMeasurementModelGaussianUncertainty(meas_PDF.get()));


#if 0
        // create MEASUREMENT MODEL Force Torque sensor
        // FIXME: Nothing is done with the force torque sensor (???)
        BFL::ColumnVector meas_noise_ft_MU(6);
        meas_noise_ft_MU = 0;
        BFL::SymmetricMatrix meas_noise_ft_COV(6);
        meas_noise_ft_COV = 0;
        for (unsigned int i=1; i<=6; i++)
            meas_noise_ft_COV(i,i) = 1;
        BFL::Gaussian meas_uncertainty_ft_PDF(meas_noise_ft_MU, meas_noise_ft_COV);
#endif
    }
    // this->_initializeEKF();
    {
        BFL::ColumnVector prior_MU(PRISM_STATE_DIM);
        prior_MU = 0.0;

        BFL::SymmetricMatrix prior_COV(PRISM_STATE_DIM);
        prior_COV = 0.0;

        prior_MU(1) = std::atan2(joint_orientation.y() , joint_orientation.x());

        // NOTE: I make phi between 0 and 2pi
        //    if(prior_MU(1) < 0.0)
        //    {
        //        prior_MU(1) += 2*M_PI;
        //    }

        prior_MU(2) = std::acos(joint_orientation.z());
        prior_MU(3) = joint_state;
        prior_MU(4) = joint_velocity;

//        std::cout << "PrismaticJointFilter::_initializeEKF: "
//                  << "Prismatic initial state (phi, theta, jv, jv_dot): " << prior_MU(1) << " " << prior_MU(2) << " " << prior_MU(3) << " " << prior_MU(4)
//                  << std::endl;

        for (int i = 1; i <= PRISM_STATE_DIM; i++)
        {
            prior_COV(i, i) = params->prism_prior_cov_vel;
        }

        BFL::Gaussian prior_PDF(prior_MU, prior_COV);

        ekf.reset(new BFL::ExtendedKalmanFilter(prior_PDF.Clone()));
    }

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in PrismaticJointFilter::initialize()";
        throw ex;
    }
}

void PrismaticJointFilter::predictState(double time_interval)
{
    try
    {
    // Estimate the new cov matrix depending on the time elapsed between the previous and the current measurement
    BFL::SymmetricMatrix sys_noise_COV(PRISM_STATE_DIM);
    sys_noise_COV = 0.0;

    double deltaTime = time_interval;
    double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;

    sys_noise_COV(1, 1) = params->prism_sigma_sys_noise_phi * deltaTime3;
    sys_noise_COV(2, 2) = params->prism_sigma_sys_noise_theta * deltaTime3;
    sys_noise_COV(3, 3) = params->prism_sigma_sys_noise_pv * deltaTime3;
    sys_noise_COV(4, 4) = params->prism_sigma_sys_noise_pvd * deltaTime;

    // Estimate the new updating matrix which also depends on the time elapsed between the previous and the current measurement
    // x(t+1) = x(t) + v(t) * delta_t
    BFL::Matrix A(PRISM_STATE_DIM, PRISM_STATE_DIM);
    A = 0.;
    for (unsigned int i = 1; i <= PRISM_STATE_DIM; i++)
    {
        A(i, i) = 1.0;
    }
    A(3, 4) = deltaTime; //Adding the velocity (times the time) to the position of the joint variable

    // WARNING: This breaks the linear model, but should keep phi between [0, 2 * pi]
    if (joint_orientation_phi < 0.0)
    {
        // Add something to bring phi int [0, 2 * pi]
        // How many 2 * pi to add?
        double twoPIs = (-joint_orientation_phi) / (2.0 * M_PI);
        double wholeTwoPIs = 0.0;
        std::modf(twoPIs, &wholeTwoPIs);
        double new_value = joint_orientation_phi + wholeTwoPIs * 2.0 * M_PI + 2.0 * M_PI;
        // new_value is now between [0, 2 * pi]
        double factor = new_value / joint_orientation_phi;
        A(1, 1) = factor;
    }
    else if (joint_orientation_phi > 2 * M_PI)
    {
        // Subtract something to bring phi int [0, 2 * pi]
        // How many 2 * pi to add?
        double twoPIs = (joint_orientation_phi) / (2.0 * M_PI);
        double wholeTwoPIs = 0.0;
        std::modf(twoPIs, &wholeTwoPIs);
        double new_value = joint_orientation_phi - wholeTwoPIs * 2.0 * M_PI;
        // new_value is now between [0, 2 * pi]
        double factor = new_value / joint_orientation_phi;
        A(1, 1) = factor;
    }
    if (joint_orientation_theta < 0.0)
    {
        // Add something to bring phi int [0, pi]
        // How many 2 * pi to add?
        double twoPIs = (-joint_orientation_theta) / (M_PI);
        double wholeTwoPIs = 0.0;
        std::modf(twoPIs, &wholeTwoPIs);
        double new_value = joint_orientation_theta + wholeTwoPIs * M_PI + M_PI;
        // new_value is now between [0, pi]
        double factor = new_value / joint_orientation_theta;
        A(2, 2) = factor;
    }
    else if (joint_orientation_theta > M_PI)
    {
        // Subtract something to bring phi int [0, pi]
        // How many 2 * pi to add?
        double twoPIs = (joint_orientation_theta) / (M_PI);
        double wholeTwoPIs = 0.0;
        std::modf(twoPIs, &wholeTwoPIs);
        double new_value = joint_orientation_theta - wholeTwoPIs * M_PI;
        // new_value is now between [0, pi]
        double factor = new_value / joint_orientation_theta;
        A(2, 2) = factor;
    }


    sys_PDF->MatrixSet(0, A);
    sys_PDF->AdditiveNoiseSigmaSet(sys_noise_COV);
    ekf->Update(sys_MODEL.get());

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in PrismaticJointFilter::predictState()";
        throw ex;
    }
}

void PrismaticJointFilter::predictMeasurement()
{
    try
    {

    BFL::ColumnVector empty;
    BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();

    BFL::ColumnVector predicted_delta_pose_in_rrbf = meas_MODEL->PredictionGet(empty, state_updated_state);

    // Switcheroo between translation and orientation
    this->predicted_delta_pose_in_rrbf = Eigen::Twistd(
                predicted_delta_pose_in_rrbf(4),
                predicted_delta_pose_in_rrbf(5),
                predicted_delta_pose_in_rrbf(6),
                predicted_delta_pose_in_rrbf(1),
                predicted_delta_pose_in_rrbf(2),
                predicted_delta_pose_in_rrbf(3));

    Eigen::Displacementd predicted_delta = this->predicted_delta_pose_in_rrbf.exp(1e-20);
    Eigen::Displacementd T_rrbf_srbf_t0 = srb_initial_pose_in_rrbf;
    Eigen::Displacementd T_rrbf_srbf_t_next = predicted_delta * T_rrbf_srbf_t0;

    srb_predicted_pose_in_rrbf = T_rrbf_srbf_t_next;

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in PrismaticJointFilter::predictMeasurement()";
        throw ex;
    }
}

void PrismaticJointFilter::correctState()
{
    try
    {
    // New 26.8.2016 -> There is small rotations in the reference frame that cause the prismatic joint to rotate
    // We eliminate this: we search for the closest motion without rotation that resembles the relative motion
    Eigen::Displacementd srb_current_pose_in_rrbf = this->srb_current_pose_in_rrbf.exp(1.0e-20);
    //Eigen::Matrix4d srb_current_pose_in_rrbf_matrix = srb_current_pose_in_rrbf.toHomogeneousMatrix();
    Eigen::Displacementd srb_current_pose_in_rrbf_no_rot = srb_current_pose_in_rrbf;

    // Then set the rotation to the identity
    // srb_current_pose_in_rrbf_matrix.block<3,3>(0,0) = Eigen::Matrix3d::Identity();
    srb_current_pose_in_rrbf_no_rot.getSO3Element().get() = Eigen::Quaterniond::Identity();

    //Eigen::Twistd  srb_current_pose_in_rrbf_no_rot = toTwist(srb_current_pose_in_rrbf_matrix);

    Eigen::Twistd current_delta_pose_in_rrbf_no_rot =
            (srb_current_pose_in_rrbf_no_rot * srb_initial_pose_in_rrbf.inverse()).log(1e-12);

    BFL::ColumnVector rb2_measured_delta_relative_pose_cv(MEAS_DIM);
    rb2_measured_delta_relative_pose_cv = 0.;
    rb2_measured_delta_relative_pose_cv(1) = current_delta_pose_in_rrbf_no_rot.vx();
    rb2_measured_delta_relative_pose_cv(2) = current_delta_pose_in_rrbf_no_rot.vy();
    rb2_measured_delta_relative_pose_cv(3) = current_delta_pose_in_rrbf_no_rot.vz();
    rb2_measured_delta_relative_pose_cv(4) = current_delta_pose_in_rrbf_no_rot.rx();
    rb2_measured_delta_relative_pose_cv(5) = current_delta_pose_in_rrbf_no_rot.ry();
    rb2_measured_delta_relative_pose_cv(6) = current_delta_pose_in_rrbf_no_rot.rz();

    // Update the uncertainty on the measurement
    // NEW: The uncertainty on the measurement (the delta motion of the second rigid body wrt the reference rigid body) will be large if the measurement
    // is small and small if the measurement is large
    double meas_uncertainty_factor = 1.0 / (1.0 - std::exp(current_delta_pose_in_rrbf.norm()/params->sigma_delta_meas_uncertainty_linear));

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

    ekf->Update(meas_MODEL.get(), rb2_measured_delta_relative_pose_cv);

    BFL::ColumnVector updated_state = ekf->PostGet()->ExpectedValueGet();

    // The joint is defined in the space of the relative motion
    joint_orientation(0) = std::sin(updated_state(2)) * std::cos(updated_state(1));
    joint_orientation(1) = std::sin(updated_state(2)) * std::sin(updated_state(1));
    joint_orientation(2) = std::cos(updated_state(2));

    BFL::SymmetricMatrix updated_uncertainty = ekf->PostGet()->CovarianceGet();

    joint_state = updated_state(3);
    uncertainty_joint_state = updated_uncertainty(3,3);
    joint_velocity = updated_state(4);
    uncertainty_joint_velocity = updated_uncertainty(4,4);

    joint_orientation_phi = updated_state(1);
    joint_orientation_theta = updated_state(2);
    uncertainty_joint_orientation_phitheta(0,0) = updated_uncertainty(1, 1);
    uncertainty_joint_orientation_phitheta(0,1) = updated_uncertainty(1, 2);
    uncertainty_joint_orientation_phitheta(1,0) = updated_uncertainty(1, 2);
    uncertainty_joint_orientation_phitheta(1,1) = updated_uncertainty(2, 2);

    }
    catch (std::exception const& ex)
    {
        std::cerr << "Error in PrismaticJointFilter::predictMeasurement()";
        throw ex;
    }
}

RigidBodyState PrismaticJointFilter::getPredictedStateInSensorFrame() const
{
    RigidBodyState result;

    // Pose
    {
        Eigen::Twistd delta_rrb_in_sf = rrb_current_vel_in_sf * params->loop_period;
        Eigen::Displacementd T_sf_rrbf_next = (delta_rrb_in_sf.exp(1e-12) * rrb_current_pose_in_sf);

        //Eigen::Twistd rrb_next_pose_in_sf = this->_rrb_current_pose_in_sf + this->_rrb_current_vel_in_sf;
        Eigen::Displacementd T_rrbf_srbf_next = srb_predicted_pose_in_rrbf;

        Eigen::Displacementd T_sf_srbf_next = T_rrbf_srbf_next * T_sf_rrbf_next;

        //Eigen::Twistd srb_next_pose_in_sf = T_sf_srbf_next.log(1e-12);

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
                measurement_cov_eigen(i,j) = measurement_cov(i+1,j+1);
            }
        }
        // I need the covariance of the absolute pose of the second RB, so I add the cov of the relative pose to the
        // cov of the reference pose. I need to "move" the second covariance to align it to the reference frame (see Barfoot)
        Covariance6D transformed_cov = adjointXcovXadjointT(rrb_current_pose_in_sf, measurement_cov_eigen);

        result.poseCovariance = transformed_cov;
    }

    // Velocity
    {
        Covariance6D adjoint = computeAdjoint(rrb_current_pose_in_sf);
        Eigen::Twistd predicted_delta_pose_in_sf = adjoint * (predicted_delta_pose_in_rrbf / params->loop_period);

        result.velocity = predicted_delta_pose_in_sf;

        // This call gives me the covariance of the predicted measurement: the relative pose between RBs
        BFL::ColumnVector empty;
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
        BFL::SymmetricMatrix measurement_cov = meas_MODEL->CovarianceGet(empty, state_updated_state);

        // BFL Types use 1-based indices
        Covariance6D vel_cov;
        for(int i=0; i<6; i++)
        {
            for(int j = 0; j < 6; j++)
            {
                 vel_cov(i, j) = measurement_cov(i + 1, j + 1);
            }
        }

        result.velocityCovariance = vel_cov;
    }

    return result;
}

}


void kinrel::PrismaticJointFilter::estimateMeasurementHistoryLikelihood()
{
    double accumulated_error = 0.;

    double p_one_meas_given_model_params = 0;
    double p_all_meas_given_model_params = 0;

    double sigma_translation = 0.05;
    double sigma_rotation = 0.2;

    BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
    double phi = state_updated_state(1);
    double theta = state_updated_state(2);

    joint_states_all.push_back(state_updated_state(3));

    // This vector is in the ref RB with the initial relative transformation to the second RB
    Eigen::Vector3d prism_joint_translation_unitary = Eigen::Vector3d(cos(phi) * sin(theta), sin(phi) * sin(theta), cos(theta));
    prism_joint_translation_unitary.normalize();

    double frame_counter = 0.;
    size_t trajectory_length = delta_poses_in_rrbf.size();
    size_t amount_samples = std::min(trajectory_length, (size_t)params->likelihood_sample_num);
    double delta_idx_samples = (double)std::max(1., (double)trajectory_length/(double)params->likelihood_sample_num);
    size_t current_idx = 0;

    // Estimation of the quality of the parameters of the prismatic joint
    // If the joint is prismatic and the parameters are accurate, the joint axis orientation should not change over time
    // That means that the current orientation, multiplied by the amount of prismatic displacement at each time step, should provide the delta in the relative
    // pose between ref and second rb at each time step
    // We test amount_samples of the relative trajectory
    for (size_t sample_idx = 0; sample_idx < amount_samples; sample_idx++)
    {
        current_idx = boost::math::round(sample_idx*delta_idx_samples);
        Eigen::Displacementd rb2_last_delta_relative_displ = delta_poses_in_rrbf.at(current_idx);

        Eigen::Vector3d rb2_last_delta_relative_translation = rb2_last_delta_relative_displ.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation = Eigen::Quaterniond(rb2_last_delta_relative_displ.qw(),
                                                                                 rb2_last_delta_relative_displ.qx(),
                                                                                 rb2_last_delta_relative_displ.qy(),
                                                                                 rb2_last_delta_relative_displ.qz());

        Eigen::Vector3d prism_joint_translation = joint_states_all.at(current_idx) * prism_joint_translation_unitary;
        Eigen::Displacementd rb2_last_delta_relative_displ_prism_hyp = Eigen::Twistd(0.,
                                                                                     0.,
                                                                                     0.,
                                                                                     prism_joint_translation.x(),
                                                                                     prism_joint_translation.y(),
                                                                                     prism_joint_translation.z()).exp(1e-12);
        Eigen::Vector3d rb2_last_delta_relative_translation_prism_hyp = rb2_last_delta_relative_displ_prism_hyp.getTranslation();
        Eigen::Quaterniond rb2_last_delta_relative_rotation_prism_hyp = Eigen::Quaterniond(rb2_last_delta_relative_displ_prism_hyp.qw(),
                                                                                           rb2_last_delta_relative_displ_prism_hyp.qx(),
                                                                                           rb2_last_delta_relative_displ_prism_hyp.qy(),
                                                                                           rb2_last_delta_relative_displ_prism_hyp.qz());

        // Distance proposed by park and okamura in "Kinematic calibration using the product of exponentials formula"
        double translation_error = (rb2_last_delta_relative_translation - rb2_last_delta_relative_translation_prism_hyp).norm();
        // Actually both rotations should be zero because a prismatic joint constraints the rotation
        Eigen::Quaterniond rotation_error = rb2_last_delta_relative_rotation.inverse() * rb2_last_delta_relative_rotation_prism_hyp;
        double rotation_error_angle = Eigen::Displacementd(0., 0., 0., rotation_error.w(),rotation_error.x(), rotation_error.y(),rotation_error.z()).log(1e-12).norm();


        accumulated_error += translation_error + std::fabs(rotation_error_angle);

        p_one_meas_given_model_params = (1.0/(sigma_translation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(translation_error/sigma_translation, 2)) *
                (1.0/(sigma_rotation*sqrt(2.0*M_PI)))*exp((-1.0/2.0)*pow(rotation_error_angle/sigma_rotation, 2));

        p_all_meas_given_model_params += (p_one_meas_given_model_params/(double)amount_samples);

        frame_counter++;
    }

    if (frame_counter != 0)
    {
        measurements_likelihood = p_all_meas_given_model_params;
    }
    else
    {
        measurements_likelihood = 1.0e-5;
    }
}

void kinrel::PrismaticJointFilter::estimateUnnormalizedModelProbability()
{
    unnormalized_model_probability = model_prior_probability * measurements_likelihood;
}
