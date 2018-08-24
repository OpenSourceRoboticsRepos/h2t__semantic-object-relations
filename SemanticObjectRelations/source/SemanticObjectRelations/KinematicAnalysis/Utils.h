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

inline Eigen::Matrix<double, 6, 6> adjointXcovXadjointT(const Eigen::Twistd& pose_ec, const Eigen::Matrix<double, 6, 6>& cov)
{
    Eigen::Matrix<double, 6, 6> adjoint = computeAdjoint(pose_ec);
    Eigen::Matrix<double, 6, 6> transformed_cov = adjoint * cov * adjoint.transpose();
    return transformed_cov;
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

}
