#pragma once

#include <pcl/point_types.h>
#include <Eigen/Core>
#include <Eigen/Lgsm>

namespace kinrel
{


// Accuracy for exponential approximation
static const double ACC = 1e-12;

inline Eigen::Twistd toTwist(Eigen::Matrix4d const& transformation)
{
    Eigen::Displacementd displacement(transformation);
    return displacement.log(1e-12);
}

inline Eigen::Twistd invertTwist(Eigen::Twistd current_twist, Eigen::Twistd& previous_twist, bool& inverted)
{
    Eigen::Vector3d current_angular_component = Eigen::Vector3d(current_twist.rx(), current_twist.ry(), current_twist.rz());
    double current_rotation_angle = current_angular_component.norm();
    Eigen::Vector3d current_angular_direction = current_angular_component / current_rotation_angle;
    Eigen::Vector3d previous_angular_component = Eigen::Vector3d(previous_twist.rx(), previous_twist.ry(), previous_twist.rz());
    double previous_rotation_angle = previous_angular_component.norm();
    Eigen::Vector3d previous_angular_direction = previous_angular_component / previous_rotation_angle;
    // The difference should be around 2PI (a little bit less)
    if (Eigen::Vector3d(current_twist.rx()-previous_twist.rx(), current_twist.ry()-previous_twist.ry(), current_twist.rz()-previous_twist.rz()).norm() > M_PI
            || current_angular_direction.dot(previous_angular_direction) < -0.8)
    {
        inverted = true;
        return -current_twist;
    }
    else
    {
        inverted = false;
        return current_twist;
    }
}

// We should somehow describe what the purpose of this function si
Eigen::Twistd unwrapTwist(Eigen::Twistd current_twist, Eigen::Displacementd const& current_displacement, Eigen::Twistd previous_twist, bool& changed);

inline Eigen::Matrix<double, 6, 6> computeAdjoint(const Eigen::Twistd &pose_ec)
{
    Eigen::Displacementd pose_disp = pose_ec.exp(ACC);
    Eigen::Matrix<double, 6, 6> adjoint_rot_trans = pose_disp.adjoint();

    // Careful, the LGSM lib assumes first rotation then translation, and we assume the opposite
    //LGSM adjoint:
    // (   R    0 )
    // ((t x R) R )
    //Desired adjoint:
    // ( R (t x R))
    // ( 0    R   )
    Eigen::Matrix<double, 6, 6> adjoint_out = adjoint_rot_trans;
    adjoint_out.block<3,3>(0,3) = adjoint_rot_trans.block<3,3>(3,0);
    adjoint_out.block<3,3>(3,0) = adjoint_rot_trans.block<3,3>(0,3);
    return adjoint_out;
}

inline Eigen::Matrix<double, 6, 6> computeAdjoint(const Eigen::Displacementd &pose_disp)
{
    Eigen::Matrix<double, 6, 6> adjoint_rot_trans = pose_disp.adjoint();

    // Careful, the LGSM lib assumes first rotation then translation, and we assume the opposite
    //LGSM adjoint:
    // (   R    0 )
    // ((t x R) R )
    //Desired adjoint:
    // ( R (t x R))
    // ( 0    R   )
    Eigen::Matrix<double, 6, 6> adjoint_out = adjoint_rot_trans;
    adjoint_out.block<3,3>(0,3) = adjoint_rot_trans.block<3,3>(3,0);
    adjoint_out.block<3,3>(3,0) = adjoint_rot_trans.block<3,3>(0,3);
    return adjoint_out;
}

inline Eigen::Matrix<double, 6, 6> adjointXcovXadjointT(const Eigen::Twistd& pose_ec, const Eigen::Matrix<double, 6, 6>& cov)
{
    Eigen::Matrix<double, 6, 6> adjoint = computeAdjoint(pose_ec);
    Eigen::Matrix<double, 6, 6> transformed_cov = adjoint * cov * adjoint.transpose();
    return transformed_cov;
}

inline Eigen::Matrix<double, 6, 6> adjointXcovXadjointT(const Eigen::Displacementd& pose_ec, const Eigen::Matrix<double, 6, 6>& cov)
{
    Eigen::Matrix<double, 6, 6> adjoint = computeAdjoint(pose_ec);
    Eigen::Matrix<double, 6, 6> transformed_cov = adjoint * cov * adjoint.transpose();
    return transformed_cov;
}

inline Eigen::Matrix<double, 6, 6> adjointXinvAdjointXcovXinvAdjointTXadjointT(
        const Eigen::Displacementd& pose_disp1,
        const Eigen::Displacementd& pose_disp2,
        const Eigen::Matrix<double, 6, 6>& cov)
{
    //T_rrbf_srbf.adjoint()*T_rrbf_srbf_t0.inverse().adjoint()*_srb_initial_pose_cov_in_rrbf*T_rrbf_srbf_t0.inverse().adjoint().transpose()*T_rrbf_srbf.adjoint().transpose()
    Eigen::Matrix<double, 6, 6> adjoint1 = computeAdjoint(pose_disp1);
    Eigen::Matrix<double, 6, 6> adjoint2 = computeAdjoint(pose_disp2.inverse());

    return adjoint1*adjoint2*cov*adjoint2.transpose()*adjoint1.transpose();
}

inline Eigen::Vector3f transformLocation(Eigen::Vector3f const& origin, Eigen::Matrix4d const& transformation)
{
    Eigen::Affine3d motion_matrix(transformation);
    Eigen::Vector3d origin_vector(origin.x(), origin.y(), origin.z());
    Eigen::Vector3d destination = motion_matrix * origin_vector;
    return destination.cast<float>();
}

inline pcl::PointXYZL toPoint(Eigen::Vector3f location, int id)
{
    pcl::PointXYZL result;
    result.getVector3fMap() = location;
    result.label = id;
    return result;
}

inline pcl::PointXYZ toXYZ(Eigen::Vector3f location)
{
    pcl::PointXYZ result;
    result.getArray3fMap() = location;
    return result;
}

inline Eigen::Vector4d toHomogenous(Eigen::Vector3f location)
{
    Eigen::Vector4d result(location.x(), location.y(), location.z(), 1.0);
    return result;
}

inline float distanceL2(Eigen::Vector3f a, Eigen::Vector3f b)
{
    return (a - b).norm();
}

template <int N>
inline void makeSymmetric(Eigen::Matrix<double, N, N>& in)
{
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j <= i; j++)
        {
            in(i, j) = in(j, i);
        }
    }
}

inline double limitAngle(double value, double max, double tolerance)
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


}
