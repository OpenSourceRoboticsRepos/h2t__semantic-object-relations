#pragma once

#include <pcl/point_types.h>
#include <Eigen/Core>
#include <Eigen/Lgsm>

namespace kinrel
{

typedef Eigen::Matrix<double, 6, 1> Vector6d;
typedef Eigen::Matrix<double, 6, 6> Matrix6d;

struct LgsmDisplacement;

struct LgsmTwist
{
    LgsmTwist() = default;

    template <typename T>
    explicit LgsmTwist(T const& data)
        : data(data)
    { }

    LgsmTwist(double rx, double ry, double rz,
              double vx, double vy, double vz)
        : data(rx, ry, rz, vx, vy, vz)
    { }

    static LgsmTwist Zero()
    {
        return LgsmTwist(Eigen::Twistd::Zero());
    }

    Vector6d vector() const
    {
        return data.derived();
    }

    Eigen::Vector3d angular() const
    {
        return data.getAngularVelocity();
    }

    Eigen::Vector3d linear() const
    {
        return data.getLinearVelocity();
    }

    LgsmTwist operator - () const
    {
        return LgsmTwist(-data);
    }

    double norm() const
    {
        return data.norm();
    }

    LgsmDisplacement exp() const;

    LgsmTwist& operator *= (double scalar)
    {
        data *= scalar;
        return *this;
    }

private:
    Eigen::Twistd data;
};

inline LgsmTwist operator * (double scalar, LgsmTwist twist)
{
    return twist *= scalar;
}

struct LgsmDisplacement
{
    LgsmDisplacement() = default;

    explicit LgsmDisplacement(Eigen::Displacementd const& data)
        : data(data)
    { }

    explicit LgsmDisplacement(Eigen::Matrix4d const& pose)
        : data(pose)
    {
    }

    LgsmDisplacement(Eigen::Vector3d const& position,
                     Eigen::Quaterniond const& orientation)
        : data(position, orientation)
    { }

    static LgsmDisplacement Identity()
    {
        return LgsmDisplacement(Eigen::Displacementd::Identity());
    }

    Eigen::Vector3d translation() const
    {
        return data.getTranslation();
    }

    Eigen::Quaterniond rotation() const
    {
        return data.getSO3Element().get();
    }

    void setTranslation(Eigen::Vector3d position)
    {
        data.getR3Element() = position;
    }

    void setRotation(Eigen::Quaterniond const& rot)
    {
        data.getSO3Element().get() = rot;
    }

    LgsmDisplacement inverse() const
    {
        return LgsmDisplacement(data.inverse());
    }

    LgsmDisplacement operator * (LgsmDisplacement const& right) const
    {
        return LgsmDisplacement(data * right.data);
    }

    LgsmTwist log() const
    {
        return LgsmTwist(data.log());
    }

    Matrix6d adjoint() const
    {
        Matrix6d adjoint_rot_trans = data.adjoint();

        // Careful, the LGSM lib assumes first rotation then translation, and we assume the opposite
        //LGSM adjoint:
        // (   R    0 )
        // ((t x R) R )
        //Desired adjoint:
        // ( R (t x R))
        // ( 0    R   )
        Matrix6d adjoint_out = adjoint_rot_trans;
        adjoint_out.block<3,3>(0,3) = adjoint_rot_trans.block<3,3>(3,0);
        adjoint_out.block<3,3>(3,0) = adjoint_rot_trans.block<3,3>(0,3);
        return adjoint_out;
    }

    Eigen::Matrix4d toHomogeneousMatrix() const
    {
        return data.toHomogeneousMatrix();
    }

private:
    Eigen::Displacementd data;
};

inline LgsmDisplacement LgsmTwist::exp() const
{
    return LgsmDisplacement(data.exp());
}

inline LgsmTwist operator * (Matrix6d const& adjoint, LgsmTwist const& twist)
{
    return LgsmTwist(adjoint * twist.vector());
}

typedef LgsmTwist Twist;
typedef LgsmDisplacement Displacement;


// Accuracy for exponential approximation
static const double ACC = 1e-12;

inline Twist toTwist(Eigen::Matrix4d const& transformation)
{
    Displacement displacement(transformation);
    return displacement.log();
}

inline Twist invertTwist(Twist current_twist, Twist& previous_twist, bool& inverted)
{
    Eigen::Vector3d current_angular_component = current_twist.angular();
    double current_rotation_angle = current_angular_component.norm();
    Eigen::Vector3d current_angular_direction = current_angular_component / current_rotation_angle;
    Eigen::Vector3d previous_angular_component = previous_twist.angular();
    double previous_rotation_angle = previous_angular_component.norm();
    Eigen::Vector3d previous_angular_direction = previous_angular_component / previous_rotation_angle;
    // The difference should be around 2PI (a little bit less)
    Eigen::Vector3d angular_diff = current_angular_component - previous_angular_component;
    if (angular_diff.norm() > M_PI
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

inline Matrix6d adjointXcovXadjointT(Displacement const& pose_ec, Eigen::Matrix<double, 6, 6> const& cov)
{
    Matrix6d adjoint = pose_ec.adjoint();
    Matrix6d transformed_cov = adjoint * cov * adjoint.transpose();
    return transformed_cov;
}

inline Matrix6d adjointXinvAdjointXcovXinvAdjointTXadjointT(
        const Displacement& pose_disp1,
        const Displacement& pose_disp2,
        const Eigen::Matrix<double, 6, 6>& cov)
{
    //T_rrbf_srbf.adjoint()*T_rrbf_srbf_t0.inverse().adjoint()*_srb_initial_pose_cov_in_rrbf*T_rrbf_srbf_t0.inverse().adjoint().transpose()*T_rrbf_srbf.adjoint().transpose()
    Matrix6d adjoint1 = pose_disp1.adjoint();
    Matrix6d adjoint2 = pose_disp2.inverse().adjoint();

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

typedef Eigen::Matrix<double, 6, 1> Vector6f;


}
