#include "JointFilter.h"

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

namespace kinrel
{

const char* toString(JointType type)
{
    switch (type)
    {
    case JointType::Disconnected: return "Disconnected";
    case JointType::Rigid: return "Rigid";
    case JointType::Prismatic: return "Prismatic";
    case JointType::Revolute: return "Revolute";
    default: return "Unknown";
    }
}


JointFilter::JointFilter()
{
    srb_initial_pose_in_rrbf = Eigen::Displacementd(
                Eigen::Vector3d::Zero(),
                Eigen::Quaterniond::Identity());
}

void JointFilter::initialize()
{

}

void JointFilter::setMeasurement(const JointMeasurement &measurement, double timestamp)
{
    measurement_timestamp = timestamp;

    // Extract RB ids
    rrb_id = measurement.r.id;
    // FIXME: srb_id is never used?
    //int srb_id = measurement.s.id;

    // Store the previous pose of the rrb
    rrb_previous_pose_in_sf = rrb_current_pose_in_sf;
    // Extract pose of the reference RB in sensor frame
    rrb_current_pose_in_sf = measurement.r.pose;
    // Extract velocity of the reference RB in sensor frame
    rrb_current_vel_in_sf = measurement.r.velocity;
    // Extract pose of the second RB in sensor frame
    srb_current_pose_in_sf = measurement.s.pose;
    // Extract velocity of the reference RB in sensor frame
    srb_current_vel_in_sf = measurement.s.velocity;
    // Extract covariance of the reference and the second RB wrt sensor frame
    rrb_pose_cov_in_sf = measurement.r.poseCovariance;
    rrb_vel_cov_in_sf = measurement.r.velocityCovariance;
    srb_pose_cov_in_sf = measurement.s.poseCovariance;

    Eigen::Displacementd T_sf_rrbf = rrb_current_pose_in_sf;
    Eigen::Displacementd T_sf_srbf = srb_current_pose_in_sf;
    Eigen::Displacementd T_rrbf_sf = T_sf_rrbf.inverse();
    Eigen::Displacementd T_rrbf_srbf = T_rrbf_sf * T_sf_srbf;
    srb_current_pose_in_rrbf = T_rrbf_srbf.log(1e-20);

    // If the rigid body makes a turn of n x PI/2 the twist changes abruptly
    // We try to avoid this by comparing to the previous delta and enforcing a smooth change
    bool inverted = false;
    srb_current_pose_in_rrbf = invertTwist(srb_current_pose_in_rrbf, srb_previous_pose_in_rrbf, inverted);

    //ROS_ERROR_STREAM("After unwrapping pose of second in ref: " << this->_srb_current_pose_in_rrbf);
    srb_previous_pose_in_rrbf = srb_current_pose_in_rrbf;

    // See: http://ieeexplore.ieee.org/stamp/stamp.jsp?arnumber=6727494 (48,55)
    // See http://ethaneade.com/lie.pdf 8.3
    Covariance6D rrb_pose_cov_in_rrbf = adjointXcovXadjointT(T_rrbf_sf, rrb_pose_cov_in_sf);
    Covariance6D srb_pose_cov_in_rrbf = adjointXcovXadjointT(T_rrbf_sf, srb_pose_cov_in_sf);
    // Second-order approximation to the combined covariance
    srb_current_pose_cov_in_rrbf = rrb_pose_cov_in_rrbf + srb_pose_cov_in_rrbf;

    Eigen::Displacementd T_rrbf_srbf_t0 = srb_initial_pose_in_rrbf;
    Eigen::Displacementd delta_displ = T_rrbf_srbf * (T_rrbf_srbf_t0.inverse());

    current_delta_pose_in_rrbf = delta_displ.log(1.0e-20);

    // If the rigid body makes a turn of n x PI/2 the twist changes abruptly
    // We try to avoid this by comparing to the previous delta and enforcing a smooth change
    bool inverted_before = inverted_delta_srb_pose_in_rrbf;
    current_delta_pose_in_rrbf = invertTwist(current_delta_pose_in_rrbf, previous_delta_pose_in_rrbf, inverted_delta_srb_pose_in_rrbf);
    previous_delta_pose_in_rrbf = current_delta_pose_in_rrbf;

    from_inverted_to_non_inverted = false;
    from_non_inverted_to_inverted = false;
    if (inverted_before != inverted_delta_srb_pose_in_rrbf)
    {
        if (inverted_before && !inverted_delta_srb_pose_in_rrbf)
        {
            from_inverted_to_non_inverted = true;
        }
        else
        {
            from_non_inverted_to_inverted = true;
        }
    }

    delta_poses_in_rrbf.push_back(delta_displ);

    // See: http://ieeexplore.ieee.org/stamp/stamp.jsp?arnumber=6727494 (48,55)
    // See http://ethaneade.com/lie.pdf 8.3
    Covariance6D transformed_cov = adjointXinvAdjointXcovXinvAdjointTXadjointT(T_rrbf_srbf, T_rrbf_srbf_t0, srb_initial_pose_cov_in_rrbf);
    current_delta_pose_cov_in_rrbf = srb_current_pose_cov_in_rrbf + transformed_cov;
    if (current_delta_pose_cov_in_rrbf(0,0) < 0.0
            || current_delta_pose_cov_in_rrbf(1,1) < 0.0
            || current_delta_pose_cov_in_rrbf(2,2) < 0.0
            || current_delta_pose_cov_in_rrbf(3,3) < 0.0
            || current_delta_pose_cov_in_rrbf(4,4) < 0.0
            || current_delta_pose_cov_in_rrbf(5,5) < 0.0
            )
    {
        std::cerr << "Negative covariance diagonals!" << std::endl;
        transformed_cov = adjointXinvAdjointXcovXinvAdjointTXadjointT(T_rrbf_srbf, T_rrbf_srbf_t0, srb_initial_pose_cov_in_rrbf);
    }

    // Extract centroid of the reference RB in sensor frame
    if (rrb_id == 0)
    {
        rrb_centroid_in_sf = Eigen::Vector3d::Zero();
    }
    else
    {
        rrb_centroid_in_sf = measurement.r.centroid;
    }

    // Extract centroid of the second RB in sensor frame
    srb_centroid_in_sf = measurement.s.centroid;
}

double JointFilter::getProbabilityOfJointFilter() const
{
    return unnormalized_model_probability / normalizing_term;
}

void JointFilter::setParams(const JointTrackerParameters &params)
{
    this->params = &params;
}

void JointFilter::setInitialMeasurement(const JointMeasurement &measurement,
                                        Eigen::Displacementd rrb_pose_at_srb_birth_in_sf,
                                        Eigen::Displacementd srb_pose_at_srb_birth_in_sf)
{
    // Extract current pose of the reference RB frame relative to the current sensor frame expressed in current sensor frame coordinates
    // PoseCoord({rrbf}|RRB,{sf}|S,[sf])(t)
    rrb_current_pose_in_sf = measurement.r.pose;
    rrb_previous_pose_in_sf = rrb_current_pose_in_sf;


    // Extract current velocity of the reference RB frame relative to the current sensor frame expressed in current sensor frame coordinates
    // TwistCoord({rrbf}|RRB,{sf}|S,[sf])(t)
    rrb_current_vel_in_sf = measurement.r.velocity;

    // Extract current pose of the second RB frame relative to the current sensor frame expressed in current sensor frame coordinates
    // TwistCoord({sfbf}|SRB,{sf}|S,[sf])(t)
    srb_current_pose_in_sf = measurement.s.pose;

    // Extract current velocity of the second RB frame relative to the current sensor frame expressed in current sensor frame coordinates
    // TwistCoord({sfbf}|SRB,{sf}|S,[sf])(t)
    srb_current_vel_in_sf = measurement.s.velocity;

    // Extract covariance of the reference and the second RB wrt sensor frame
    rrb_pose_cov_in_sf = measurement.r.poseCovariance;
    rrb_vel_cov_in_sf = measurement.r.velocityCovariance;
    srb_pose_cov_in_sf = measurement.s.poseCovariance;
    // FIXME: Why no srb_vel_cov_in_sf??

    // Estimate the initial pose of the second RB frame relative to the initial reference RB frame in initial reference RB frame coordinates
    // TwistCoord({srbf}|SRB,{rrbf}|RRB,[rrbf])(0)
    Eigen::Displacementd T_sf_srbf_t0 = srb_pose_at_srb_birth_in_sf;
    Eigen::Displacementd T_sf_rrbf_t0 = rrb_pose_at_srb_birth_in_sf;
    Eigen::Displacementd T_rrbf_sf_t0 = T_sf_rrbf_t0.inverse();
    Eigen::Displacementd T_rrbf_srbf_t0 = T_rrbf_sf_t0 * T_sf_srbf_t0;
    srb_initial_pose_in_rrbf = T_rrbf_srbf_t0;

    //See: http://ieeexplore.ieee.org/stamp/stamp.jsp?arnumber=6727494 (48,55)
    //See http://ethaneade.com/lie.pdf 8.3
    // Transform the uncertainty (covariance) to the rrb frame
    Eigen::Matrix<double, 6, 6> rrb_pose_cov_in_rrbf = adjointXcovXadjointT(T_rrbf_sf_t0, rrb_pose_cov_in_sf);
    Eigen::Matrix<double, 6, 6> srb_pose_cov_in_rrbf = adjointXcovXadjointT(T_rrbf_sf_t0, srb_pose_cov_in_sf);

    srb_initial_pose_cov_in_rrbf = rrb_pose_cov_in_rrbf + srb_pose_cov_in_rrbf;

    // Estimate the current pose of the second RB frame relative to the current reference RB frame in current reference RB frame coordinates
    // TwistCoord({srbf}|SRB,{rrbf}|RRB,[rrbf])(t)
    Eigen::Displacementd T_sf_rrbf_t = rrb_current_pose_in_sf;
    Eigen::Displacementd T_sf_srbf_t = srb_current_pose_in_sf;
    Eigen::Displacementd T_rrbf_sf_t = T_sf_rrbf_t.inverse();
    Eigen::Displacementd T_rrbf_srbf_t = T_rrbf_sf_t * T_sf_srbf_t;
    srb_current_pose_in_rrbf = T_rrbf_srbf_t.log(1.0e-20);
    srb_previous_pose_in_rrbf = srb_current_pose_in_rrbf;

    // Estimate the transformation between the initial and the current pose of the second RB expressed in the coordinates of the reference RB frame
    Eigen::Displacementd current_delta_pose_in_rrbf_T = T_rrbf_srbf_t * (srb_initial_pose_in_rrbf.inverse());
    current_delta_pose_in_rrbf = current_delta_pose_in_rrbf_T.log(1e-12);

    previous_delta_pose_in_rrbf = current_delta_pose_in_rrbf;
    delta_poses_in_rrbf.push_back(current_delta_pose_in_rrbf_T);

    rrb_id = measurement.r.id;
    // Extract centroid of the reference RB in sensor frame
    if (rrb_id == 0)
    {
        rrb_centroid_in_sf = Eigen::Vector3d::Zero();
    }
    else
    {
        rrb_centroid_in_sf = measurement.r.centroid;
    }

    // Extract centroid of the second RB in sensor frame
    srb_centroid_in_sf = measurement.s.centroid;
}

void JointFilter::setNormalizingTerm(double normalizing_term)
{
    this->normalizing_term = normalizing_term;
}

}
