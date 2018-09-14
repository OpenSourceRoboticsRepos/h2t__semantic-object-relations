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

static double calculateLimitFactor(double value, double min, double max)
{
    if (value < min)
    {
        double maxs = (-value) / max;
        double wholeMaxs = 0.0;
        std::modf(maxs, &wholeMaxs);
        double new_value = value + wholeMaxs * max + max;
        // new_value is now between [0, 2 * pi]
        double factor = new_value / value;
        return factor;
    }
    else if (value > max)
    {
        // Subtract something to bring phi int [0, 2 * pi]
        // How many 2 * pi to add?
        double maxs = value / max;
        double wholeMaxs = 0.0;
        std::modf(maxs, &wholeMaxs);
        double new_value = value - wholeMaxs * max;
        // new_value is now between [0, 2 * pi]
        double factor = new_value / value;
        return factor;
    }
    else
    {
        return 1.0;
    }
}

static void assign(BFL::SymmetricMatrix& out, Covariance6D const& in)
{
    for (unsigned int i = 0; i < 6; i++)
    {
        for (unsigned int j = 0; j < 6; j++)
        {
            out(i + 1, j + 1) = in(i, j);
        }
    }
}


template <int N>
static Eigen::Matrix<double, N, 1> toEigen(BFL::ColumnVector const& in)
{
    Eigen::Matrix<double, N, 1> result;
    for (int i = 0; i < N; ++i)
    {
        result[i] = in(i + 1);
    }
    return result;
}

template <int N>
static Eigen::Matrix<double, N, N> toEigen(BFL::SymmetricMatrix const& in)
{
    Eigen::Matrix<double, N, N> result;
    for (int row = 0; row < N; ++row)
    {
        for (int col = 0; col < N; ++col)
        {
            result(row, col) = in(row + 1, col + 1);
        }
    }
    return result;
}

template <int N>
static void makeSymmetric(Eigen::Matrix<double, N, N>& in)
{
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j <= i; j++)
        {
            in(i, j) = in(j, i);
        }
    }
}

static double limitAngle(double value, double max, double tolerance)
{
    if (value < -tolerance)
    {
        while (value < 0.0)
            value += max;
    }
    if (value > max + tolerance)
    {
        while (value > max)
            value -= max;
    }
    return value;
}


// Dimensions of the system state of the filter that tracks a prismatic joint: orientation (2 values), joint variable, and joint velocity
#define PRISM_STATE_DIM 4
#define MEAS_DIM 6

typedef Eigen::Matrix<double, PRISM_STATE_DIM, 1> StateVector;
typedef Eigen::Matrix<double, PRISM_STATE_DIM, PRISM_STATE_DIM> StateCovariance;
typedef Eigen::Matrix<double, MEAS_DIM, 1> MeasurementVector;
typedef Eigen::Matrix<double, MEAS_DIM, MEAS_DIM> MeasurmentCovariance;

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

class BFLPrismaticFilter : public PrismaticFilterImpl
{
public:
    BFLPrismaticFilter()
    {

    }

    void initialize(const JointTrackerParameters &params,
                    Eigen::Vector3d joint_orientation,
                    double joint_velocity,
                    double joint_state) override
    {
        // Initialize system model
        {
            // create SYSTEM MODEL
            BFL::Matrix A(PRISM_STATE_DIM, PRISM_STATE_DIM);
            A = 0.;
            for (unsigned int i = 1; i <= PRISM_STATE_DIM; i++)
            {
                A(i, i) = 1.0;
            }
            // Adding the velocity (times the time) to the position of the joint variable
            double deltaTime = params.loop_period;
            A(3, 4) = deltaTime;

            BFL::ColumnVector sys_noise_MU(PRISM_STATE_DIM);
            sys_noise_MU = 0;

            BFL::SymmetricMatrix sys_noise_COV(PRISM_STATE_DIM);
            sys_noise_COV = 0.0;
            double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;
            sys_noise_COV(1, 1) = params.prism_sigma_sys_noise_phi * deltaTime3;
            sys_noise_COV(2, 2) = params.prism_sigma_sys_noise_theta * deltaTime3;
            sys_noise_COV(3, 3) = params.prism_sigma_sys_noise_pv * deltaTime3;
            sys_noise_COV(4, 4) = params.prism_sigma_sys_noise_pvd * deltaTime;

            // Initialize System Model
            BFL::Gaussian system_uncertainty_PDF(sys_noise_MU, sys_noise_COV);
            sys_PDF.reset(new BFL::LinearAnalyticConditionalGaussian(A, system_uncertainty_PDF));
            sys_MODEL.reset(new BFL::LinearAnalyticSystemModelGaussianUncertainty(sys_PDF.get()));
        }
        // Initialize measurement model
        {
            // create MEASUREMENT MODEL
            BFL::ColumnVector meas_noise_MU(MEAS_DIM);
            meas_noise_MU = 0.0;
            BFL::SymmetricMatrix meas_noise_COV(MEAS_DIM);
            meas_noise_COV = 0.0;
            for (unsigned int i = 1; i <= MEAS_DIM; i++)
                meas_noise_COV(i, i) = params.prism_sigma_meas_noise;

            BFL::Gaussian meas_uncertainty_PDF(meas_noise_MU, meas_noise_COV);

            meas_PDF.reset(new BFL::NonLinearPrismaticMeasurementPdf(meas_uncertainty_PDF));
            meas_MODEL.reset(new BFL::AnalyticMeasurementModelGaussianUncertainty(meas_PDF.get()));
        }
        // Initialize EKF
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

            for (int i = 1; i <= PRISM_STATE_DIM; i++)
            {
                prior_COV(i, i) = params.prism_prior_cov_vel;
            }

            BFL::Gaussian prior_PDF(prior_MU, prior_COV);

            ekf.reset(new BFL::ExtendedKalmanFilter(prior_PDF.Clone()));
        }
    }

    void predictState(JointTrackerParameters const& params,
                      double deltaTime,
                      double joint_orientation_phi,
                      double joint_orientation_theta) override
    {
        // Estimate the new cov matrix depending on the time elapsed between the previous and the current measurement
        BFL::SymmetricMatrix sys_noise_COV(PRISM_STATE_DIM);
        sys_noise_COV = 0.0;

        double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;

        sys_noise_COV(1, 1) = params.prism_sigma_sys_noise_phi * deltaTime3;
        sys_noise_COV(2, 2) = params.prism_sigma_sys_noise_theta * deltaTime3;
        sys_noise_COV(3, 3) = params.prism_sigma_sys_noise_pv * deltaTime3;
        sys_noise_COV(4, 4) = params.prism_sigma_sys_noise_pvd * deltaTime;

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
        double tolerance = 0.2;
        A(1, 1) = calculateLimitFactor(joint_orientation_phi,
                                       0.0 - tolerance, 2 * M_PI + tolerance);
        A(2, 2) = calculateLimitFactor(joint_orientation_theta,
                                       0.0 - tolerance, M_PI + tolerance);

        sys_PDF->MatrixSet(0, A);
        sys_PDF->AdditiveNoiseSigmaSet(sys_noise_COV);
        ekf->Update(sys_MODEL.get());
    }

    Eigen::Twistd predictMeasurement() override
    {
        BFL::ColumnVector empty;
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();

        BFL::ColumnVector predicted_delta_pose_in_rrbf = meas_MODEL->PredictionGet(empty, state_updated_state);

        // Switcheroo between translation and orientation
        return Eigen::Twistd(
                    predicted_delta_pose_in_rrbf(4),
                    predicted_delta_pose_in_rrbf(5),
                    predicted_delta_pose_in_rrbf(6),
                    predicted_delta_pose_in_rrbf(1),
                    predicted_delta_pose_in_rrbf(2),
                    predicted_delta_pose_in_rrbf(3));
    }

    PrismaticFilterState correctState(Eigen::Twistd deltaPose,
                                      Covariance6D delta_pose_cov) override
    {
        PrismaticFilterState result;

        BFL::ColumnVector rb2_measured_delta_relative_pose_cv(MEAS_DIM);
        rb2_measured_delta_relative_pose_cv = 0.;
        rb2_measured_delta_relative_pose_cv(1) = deltaPose.vx();
        rb2_measured_delta_relative_pose_cv(2) = deltaPose.vy();
        rb2_measured_delta_relative_pose_cv(3) = deltaPose.vz();
        rb2_measured_delta_relative_pose_cv(4) = deltaPose.rx();
        rb2_measured_delta_relative_pose_cv(5) = deltaPose.ry();
        rb2_measured_delta_relative_pose_cv(6) = deltaPose.rz();

        BFL::SymmetricMatrix current_delta_pose_cov_in_rrbf(6);
        assign(current_delta_pose_cov_in_rrbf, delta_pose_cov);

        meas_PDF->AdditiveNoiseSigmaSet(current_delta_pose_cov_in_rrbf);

        ekf->Update(meas_MODEL.get(), rb2_measured_delta_relative_pose_cv);

        BFL::ColumnVector updated_state = ekf->PostGet()->ExpectedValueGet();
        BFL::SymmetricMatrix updated_uncertainty = ekf->PostGet()->CovarianceGet();

        result.mean = toEigen<4>(updated_state);
        result.covariance = toEigen<4>(updated_uncertainty);

        return result;
    }

    MeasurmentCovariance getMeasurementCovariance() override
    {
        BFL::ColumnVector empty;
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
        BFL::SymmetricMatrix measurement_cov = meas_MODEL->CovarianceGet(empty, state_updated_state);
        return toEigen<MEAS_DIM>(measurement_cov);
    }

    Eigen::Vector4d getMean() override
    {
        BFL::ColumnVector state_updated_state = ekf->PostGet()->ExpectedValueGet();
        return toEigen<4>(state_updated_state);
    }

private:
    std::unique_ptr<BFL::LinearAnalyticConditionalGaussian> sys_PDF;
    std::unique_ptr<BFL::LinearAnalyticSystemModelGaussianUncertainty> sys_MODEL;
    std::unique_ptr<BFL::NonLinearPrismaticMeasurementPdf> meas_PDF;
    std::unique_ptr<BFL::AnalyticMeasurementModelGaussianUncertainty> meas_MODEL;
    std::unique_ptr<BFL::ExtendedKalmanFilter> ekf;

};

class EigenPrismaticFilter : public PrismaticFilterImpl
{
public:
    EigenPrismaticFilter()
    {
        lastMeasurement = MeasurementVector::Zero();
    }

    void initialize(const JointTrackerParameters &params,
                    Eigen::Vector3d joint_orientation,
                    double joint_velocity,
                    double joint_state) override
    {
        mu(0) = std::atan2(joint_orientation.y() , joint_orientation.x());
        mu(1) = std::acos(joint_orientation.z());
        mu(2) = joint_state;
        mu(3) = joint_velocity;

        sigma.setZero();
        for (int i = 0; i < PRISM_STATE_DIM; i++)
        {
            sigma(0, 0) = params.prism_prior_cov_vel;
        }

        measurementCov.setZero();
        for (int i = 0; i < MEAS_DIM; i++)
            measurementCov(i, i) = params.prism_sigma_meas_noise;
    }

    void predictState(JointTrackerParameters const& params,
                      double deltaTime,
                      double joint_orientation_phi,
                      double joint_orientation_theta) override
    {
        // System model
        // Estimate the new cov matrix depending on the time elapsed between the previous and the current measurement
        Eigen::Matrix4d sys_noise_COV = Eigen::Matrix4d::Zero();

        double deltaTime3 = deltaTime * deltaTime * deltaTime / 3.0;
        sys_noise_COV(0, 0) = params.prism_sigma_sys_noise_phi * deltaTime3;
        sys_noise_COV(1, 1) = params.prism_sigma_sys_noise_theta * deltaTime3;
        sys_noise_COV(2, 2) = params.prism_sigma_sys_noise_pv * deltaTime3;
        sys_noise_COV(3, 3) = params.prism_sigma_sys_noise_pvd * deltaTime;

        // Estimate the new updating matrix which also depends on the time elapsed between the previous and the current measurement
        // x(t+1) = x(t) + v(t) * delta_t
        Eigen::Matrix4d A = Eigen::Matrix4d::Zero();
        for (unsigned int i = 0; i < PRISM_STATE_DIM; i++)
        {
            A(i, i) = 1.0;
        }
        // Adding the velocity (times the time) to the position of the joint variable
        A(2, 3) = deltaTime;

        // Do an EKF update
        {
            Eigen::Vector4d x = mu;
            Eigen::Vector4d mu_new = A * x;
            // Jacobian of f = A * x, df/dx = A
            Eigen::Matrix4d F = A;

            Eigen::Matrix4d Q = sys_noise_COV;

            Eigen::Matrix4d sigma_new = F * sigma * F.transpose() + Q;
            makeSymmetric(sigma_new);

            // set new state gaussian
            mu = mu_new;
            mu[0] = limitAngle(mu[0], 2 * M_PI, 0.2);
            mu[1] = limitAngle(mu[1], M_PI, 0.2);
            sigma = sigma_new;
        }
    }

    Eigen::Twistd predictMeasurement() override
    {
        Eigen::Twistd result;

        Eigen::Vector4d state_updated_state = mu;

        Eigen::Matrix<double, 6, 1> predicted_delta_pose_in_rrbf;
        {
            // Measurement prediction
            Eigen::Vector4d state = state_updated_state;

            double phi = state(0);
            double theta = state(1);
            double pv = state(2);

            Eigen::Matrix<double, 6, 1> expected_pose;
            expected_pose(0) = pv * cos(phi) * sin(theta);
            expected_pose(1) = pv * sin(phi) * sin(theta);
            expected_pose(2) = pv * cos(theta);
            expected_pose(3) = 0.0;
            expected_pose(4) = 0.0;
            expected_pose(5) = 0.0;

            predicted_delta_pose_in_rrbf = expected_pose;
        }

        // Switcheroo between translation and orientation
        return Eigen::Twistd(
                    predicted_delta_pose_in_rrbf(3),
                    predicted_delta_pose_in_rrbf(4),
                    predicted_delta_pose_in_rrbf(5),
                    predicted_delta_pose_in_rrbf(0),
                    predicted_delta_pose_in_rrbf(1),
                    predicted_delta_pose_in_rrbf(2));

        return result;
    }

    PrismaticFilterState correctState(Eigen::Twistd deltaPose,
                                      Covariance6D delta_pose_cov) override
    {
        PrismaticFilterState result;

        MeasurementVector rb2_measured_delta_relative_pose_cv;
        rb2_measured_delta_relative_pose_cv(0) = deltaPose.vx();
        rb2_measured_delta_relative_pose_cv(1) = deltaPose.vy();
        rb2_measured_delta_relative_pose_cv(2) = deltaPose.vz();
        rb2_measured_delta_relative_pose_cv(3) = deltaPose.rx();
        rb2_measured_delta_relative_pose_cv(4) = deltaPose.ry();
        rb2_measured_delta_relative_pose_cv(5) = deltaPose.rz();

        measurementCov = delta_pose_cov;

#if 0
        // This does not help! The uncertainty is created by the system update!
        MeasurementVector currentMeasurement = rb2_measured_delta_relative_pose_cv;
        MeasurementVector diffMeasurement = currentMeasurement - lastMeasurement;
        lastMeasurement = currentMeasurement;
        std::cout << "Diff: " << diffMeasurement.norm() << std::endl;
        if (diffMeasurement.norm() < 0.001)
        {
            // If the measurement is not "new" enough, we ignore it
            result.mean = mu;
            result.covariance = sigma;
            return result;
        }
#endif

        // Measurement update
        {
            StateVector x = mu;
            MeasurementVector z = rb2_measured_delta_relative_pose_cv;
            MeasurementVector Z;
            //= ((AnalyticMeas*)measmodel)->PredictionGet(s,_x);
            double phi = x(0);
            double theta = x(1);
            double pv = x(2);
            {
                // Measurement prediction based on x

                MeasurementVector expected_pose;
                expected_pose(0) = pv * cos(phi) * sin(theta);
                expected_pose(1) = pv * sin(phi) * sin(theta);
                expected_pose(2) = pv * cos(theta);
                expected_pose(3) = 0.;
                expected_pose(4) = 0.;
                expected_pose(5) = 0.;

                Z = expected_pose;
            }
            Eigen::Matrix<double, 6, 4> H;
            {
                // dh/dx, measurement model jacobian
                H.setZero();
                H(0, 0) = -pv*sin(theta)*sin(phi);
                H(1, 0) = pv*sin(theta)*cos(phi);
                H(0, 1) = pv*cos(theta)*cos(phi);
                H(1, 1) = pv*cos(theta)*sin(phi);
                H(2, 1) = -pv*sin(theta);
                H(0, 2) = sin(theta)*cos(phi);
                H(1, 2) = sin(theta)*sin(phi);
                H(2, 2) = cos(theta);
            }
            MeasurmentCovariance R = measurementCov;

            Eigen::Matrix<double, 4, 6> postHT = sigma * H.transpose();
            MeasurmentCovariance S_Matrix =  H * postHT + R;

            // K = covariance * H^T * S(-1)
            Eigen::Matrix<double, 4, 6> K =  postHT * S_Matrix.inverse();

            // calcutate new state gaussian
            // Mu = expectedValue + K*(z-Z)
            MeasurementVector innov = z - Z;
            StateVector delta_mu = K * innov;
            StateVector mu_new = x + delta_mu;

            // Sigma = post - K * H * post
            StateCovariance deltaSigma = - K * H * sigma;
            StateCovariance sigma_new = sigma + deltaSigma;
            if (sigma_new(0, 0) < 0.0 || sigma_new(1,1) < 0.0
                    || sigma_new(2,2) < 0.0 || sigma_new(3,3) < 0.0)
            {
                std::cerr << "Negative entry on main diagonal!" << std::endl;
            }
            makeSymmetric(sigma_new);

            // set new state gaussian
            mu = mu_new;
            mu[0] = limitAngle(mu[0], 2 * M_PI, 0.2);
            mu[1] = limitAngle(mu[1], M_PI, 0.2);
            sigma = sigma_new;
        }

        result.mean = mu;
        result.covariance = sigma;
        return result;
    }

    MeasurmentCovariance getMeasurementCovariance() override
    {
        return measurementCov;
    }

    Eigen::Vector4d getMean() override
    {
        return mu;
    }

private:
    // Current state
    Eigen::Vector4d mu;
    Eigen::Matrix4d sigma;

    MeasurementVector lastMeasurement;
    MeasurmentCovariance measurementCov;

};

PrismaticJointFilter::PrismaticJointFilter()
{
    //impl.reset(new BFLPrismaticFilter);
    impl.reset(new EigenPrismaticFilter);
}

void PrismaticJointFilter::initialize()
{
    JointFilter::initialize();
    try
    {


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

        impl->initialize(*params, joint_orientation, joint_state, joint_velocity);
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
        impl->predictState(*params, time_interval, joint_orientation_phi, joint_orientation_theta);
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
        predicted_delta_pose_in_rrbf = impl->predictMeasurement();

        Eigen::Displacementd predicted_delta = predicted_delta_pose_in_rrbf.exp(1e-20);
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

        Eigen::Displacementd srb_current_pose_in_rrbf_no_rot = srb_current_pose_in_rrbf;

        // Then set the rotation to the identity
        srb_current_pose_in_rrbf_no_rot.getSO3Element().get() = Eigen::Quaterniond::Identity();

        Eigen::Twistd current_delta_pose_in_rrbf_no_rot =
                (srb_current_pose_in_rrbf_no_rot * srb_initial_pose_in_rrbf.inverse()).log(1e-12);

        // Update the uncertainty on the measurement
        // NEW: The uncertainty on the measurement (the delta motion of the second rigid body wrt the reference rigid body) will be large if the measurement
        // is small and small if the measurement is large
        double meas_uncertainty_factor = 1.0 / (1.0 - std::exp(current_delta_pose_in_rrbf.norm()/params->sigma_delta_meas_uncertainty_linear));
        // FIXME: The factor can get negative! This breaks the assumption of positive-definite covariance matrices
        meas_uncertainty_factor = 1.0;

        // Truncate the factor
        meas_uncertainty_factor = std::min(meas_uncertainty_factor, 1.0e6);
        Covariance6D delta_pose_cov_in_rrbf = meas_uncertainty_factor * this->current_delta_pose_cov_in_rrbf;

        PrismaticFilterState state = impl->correctState(current_delta_pose_in_rrbf_no_rot, delta_pose_cov_in_rrbf);
        double phi = state.mean[0];
        double theta = state.mean[1];

        // The joint is defined in the space of the relative motion
        joint_orientation(0) = std::sin(theta) * std::cos(phi);
        joint_orientation(1) = std::sin(theta) * std::sin(phi);
        joint_orientation(2) = std::cos(theta);

        joint_state = state.mean(2);
        uncertainty_joint_state = state.covariance(2, 2);
        joint_velocity = state.mean(3);
        uncertainty_joint_velocity = state.covariance(3, 3);

        joint_orientation_phi = phi;
        joint_orientation_theta = theta;
        uncertainty_joint_orientation_phitheta = state.covariance.block<2, 2>(0, 0);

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

    // This call gives me the covariance of the predicted measurement: the relative pose between RBs
    Covariance6D measurement_cov_eigen = impl->getMeasurementCovariance();

    // Pose
    {
        Eigen::Twistd delta_rrb_in_sf = rrb_current_vel_in_sf * params->loop_period;
        Eigen::Displacementd T_sf_rrbf_next = (delta_rrb_in_sf.exp(1e-12) * rrb_current_pose_in_sf);

        //Eigen::Twistd rrb_next_pose_in_sf = this->_rrb_current_pose_in_sf + this->_rrb_current_vel_in_sf;
        Eigen::Displacementd T_rrbf_srbf_next = srb_predicted_pose_in_rrbf;

        Eigen::Displacementd T_sf_srbf_next = T_rrbf_srbf_next * T_sf_rrbf_next;

        //Eigen::Twistd srb_next_pose_in_sf = T_sf_srbf_next.log(1e-12);

        result.pose = T_sf_srbf_next;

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

        // BFL Types use 1-based indices
        // FIXME: Why do we use the pose covariance also for the velocity?
        result.velocityCovariance = measurement_cov_eigen;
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

    Eigen::Vector4d state_updated_state = impl->getMean();
    double phi = state_updated_state(0);
    double theta = state_updated_state(1);

    joint_states_all.push_back(state_updated_state(2));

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
