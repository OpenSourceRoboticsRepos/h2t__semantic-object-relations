#pragma once

#include <pcl/point_types.h>
#include <Eigen/Core>
#include <Eigen/Geometry>

namespace kinrel
{

typedef Eigen::Matrix<double, 6, 1> Vector6d;
typedef Eigen::Matrix<double, 6, 6> Matrix6d;

struct Displacement;

struct Twist
{
    Twist() = default;

    Twist(double rx, double ry, double rz,
               double vx, double vy, double vz)
    {
        angular() = Eigen::Vector3d(rx, ry, rz);
        linear() = Eigen::Vector3d(vx, vy, vz);
    }

    Twist(Eigen::Vector3d const& lin,
               Eigen::Vector3d const& ang)
    {
        linear() = lin;
        angular() = ang;
    }

    static Twist Zero()
    {
        return Twist(Eigen::Vector3d::Zero(), Eigen::Vector3d::Zero());
    }

    Vector6d vector() const
    {
        Vector6d result;
        result << linear(), angular();
        return result;
    }

    Eigen::VectorBlock<const Vector6d, 3> linear() const
    {
        return data.head<3>();
    }

    Eigen::VectorBlock<Vector6d, 3> linear()
    {
        return data.head<3>();
    }

    Eigen::VectorBlock<const Vector6d, 3> angular() const
    {
        return data.tail<3>();
    }

    Eigen::VectorBlock<Vector6d, 3> angular()
    {
        return data.tail<3>();
    }

    Twist operator - () const
    {
        Eigen::Vector3d negLinear = -linear();
        Eigen::Vector3d negAngular = -angular();
        return Twist(negLinear, negAngular);
    }

    double norm() const
    {
        return data.norm();
    }

    Displacement exp() const;

    Twist& operator *= (double scalar)
    {
        data *= scalar;
        return *this;
    }

private:
    Vector6d data;
};

inline Twist operator * (double scalar, Twist twist)
{
    return twist *= scalar;
}

static const double PRECISION = 1.0e-6;
static const double PRECISION2 = 1.0e-2;

struct Displacement
{
    Displacement() = default;

    explicit Displacement(Eigen::Vector3d const& translation,
                               Eigen::Quaterniond const& rotation)
        : trans(translation)
        , rot(rotation)
    { }

    explicit Displacement(Eigen::Matrix4d const& pose)
    {
        trans = pose.col(3).head<3>();
        rot = Eigen::Quaterniond(pose.block<3, 3>(0, 0));
    }

    static Displacement Identity()
    {
        return Displacement(Eigen::Vector3d::Zero(),
                                 Eigen::Quaterniond::Identity());
    }

    Eigen::Vector3d translation() const
    {
        return trans;
    }

    Eigen::Quaterniond rotation() const
    {
        return rot;
    }

    void setTranslation(Eigen::Vector3d position)
    {
        trans = position;
    }

    void setRotation(Eigen::Quaterniond const& rot)
    {
        this->rot = rot;
    }

    Displacement inverse() const
    {
        Eigen::Quaterniond invRot = rot.conjugate();
        return Displacement(-(invRot * trans), invRot);
    }

    Displacement operator * (Displacement const& right) const
    {
        return Displacement(rot * right.trans + trans, rot * right.rot);
    }

    // Transform a 3D vector
    Eigen::Vector3d operator * (Eigen::Vector3d const& vector) const
    {
        Eigen::Vector3d result = rot * vector + trans;
        return result;
    }

    Twist log() const
    {
        // SO(3) log
        Eigen::Vector3d ang;
        {
            double n2 = rot.vec().squaredNorm();
            double n = std::sqrt(n2);

            double w = rot.w();
            if (n < PRECISION)
            {
                ang = (2.0 / w) * rot.vec();
            }
            else
            {
                ang = std::atan2(2 * n * w, w * w - n2) / n * rot.vec();
            }
        }

        // SE(3) log
        double n2 = ang.squaredNorm();  // ||wtidle||^2
        if(n2 < PRECISION)
        {
            return Twist(trans, ang);
        }
        else
        {
            double n = std::sqrt(n2);
            double sn = std::sin(n);
            double cn = std::cos(n);

            double val = (2.0 * sn - n * (1.0 + cn)) / (2.0 * n2 * sn);

            Eigen::Vector3d lin = -0.5 * ang.cross(trans);
            lin += (1.0 - val * n2) * trans;
            lin += val * ang.dot(trans) * ang;

            return Twist(lin, ang);
        }
    }

    Matrix6d adjoint() const
    {
        Matrix6d result;

        // Adjoint structure:
        // ( R (t x R))
        // ( 0    R   )

        Eigen::Matrix3d R = rot.toRotationMatrix();

        result.block<3, 3>(0, 0) = R;
        result.block<3, 3>(3, 3) = R;


        result.block<3, 3>(0, 3) = (Eigen::Matrix3d() <<
                                    0, -trans.z(), trans.y(), //  0 -z  y
                                    trans.z(), 0, -trans.x(), //  z  0 -x
                                    -trans.y(), trans.x(), 0) // -y  x  0
                               .finished() * R;

        result.block<3, 3>(3, 0).setZero();

        return result;
    }

    Eigen::Matrix4d toHomogeneousMatrix() const
    {
        Eigen::Matrix4d result = Eigen::Matrix4d::Identity();
        result.block<3, 3>(0, 0) = rot.toRotationMatrix();
        result.col(3).head<3>() = trans;
        return result;
    }

private:
    Eigen::Vector3d trans;
    Eigen::Quaterniond rot;
};

template<typename Scalar> inline Scalar ei_lie_algebra_so3_derivative_f2(Scalar n, Scalar n2, Scalar cos_n, Scalar precision){
  if(n2 < precision)
    return  (Scalar(0.5) + (Scalar(-1.) + n2 / Scalar(30.)) * n2 / Scalar(24.) );
  else
    return (Scalar(1.0) - cos_n)/n2;
}

template<typename Scalar> inline Scalar ei_lie_algebra_so3_derivative_f3(Scalar n, Scalar n2, Scalar sin_n, Scalar precision){
  if(n2 < precision)
    return (Scalar(20.)+(Scalar(-1.)+n2/Scalar(42.))*n2)/Scalar(120.);
  else
    return (n - sin_n)/(n2*n);
}

inline Displacement Twist::exp() const
{
    // dexp()
    Eigen::Vector3d angular = this->angular();
    Eigen::Matrix3d dexp;
    // dexp = dexp(angular)
    {
        double n2 = angular.squaredNorm();
        double n = ::sqrt(n2);
        double sin_n = ::sin(n);
        double cos_n = ::cos(n);

        double f2 = ei_lie_algebra_so3_derivative_f2(n, n2, cos_n, PRECISION);
        double f3 = ei_lie_algebra_so3_derivative_f3(n, n2, sin_n, PRECISION2);

        Eigen::Vector3d coeff = angular;
        dexp(0,0) = 1.0 - f3 * (n2 - coeff(0) * coeff(0));
        dexp(1,1) = 1.0 - f3 * (n2 - coeff(1) * coeff(1));
        dexp(2,2) = 1.0 - f3 * (n2 - coeff(2) * coeff(2));

        dexp(1, 0) = f3 * coeff(0) * coeff(1) - f2 * coeff(2);
        dexp(0, 1) = dexp(1,0) + 2 * f2 * coeff(2);

        dexp(2, 0) = f3 * coeff(0) * coeff(2) + f2 * coeff(1);
        dexp(0, 2) = dexp(2,0) - 2 * f2 * coeff(1);

        dexp(2, 1) = f3 * coeff(1) * coeff(2) - f2 * coeff(0);
        dexp(1, 2) = dexp(2,1) + 2 * f2 * coeff(0);
    }
    Eigen::Vector3d trans = dexp.transpose() * this->linear();

    Eigen::Quaterniond rot;
    // rot = exp(angular)
    {
        const double n2 = angular.squaredNorm();

        if (n2 < PRECISION)
        {
            const double w = 1.0 + (-1.0 + n2 / 48.0) * n2 / 8.0; // Series expansion of cos(n/2) O(4)
            rot.w() = w;
            // Series expansion of sin(n/2)/n O(4)
            rot.vec() = (1.0 + (-1.0 + 0.0125 * n2) * n2 / 24.0) / 2.0 * angular;
        }
        else
        {
            const double n = std::sqrt(n2);
            const double w = std::cos(n * 0.5);
            rot.w() = w;
            rot.vec() = std::sin(n * 0.5) / n * angular;
        }
    }

    return Displacement(trans, rot);
}

inline Twist operator * (Matrix6d const& adjoint, Twist const& twist)
{
    Vector6d result = adjoint * twist.vector();
    return Twist(result.head<3>(), result.tail<3>());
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

struct UncertainPose
{
    Displacement mean;
    Matrix6d covariance;

    static UncertainPose Identity()
    {
        UncertainPose result = { Displacement::Identity(), Matrix6d::Zero() };
        return result;
    }

    UncertainPose inverse() const
    {
        UncertainPose result;

        result.mean = mean.inverse();
        Matrix6d adj = result.mean.adjoint();
        result.covariance = adj * covariance * adj.transpose();
        makeSymmetric(result.covariance);

        return result;
    }
};

inline UncertainPose operator * (Displacement const& left, UncertainPose const& right)
{
    UncertainPose result;

    // Based on https://ieeexplore.ieee.org/stamp/stamp.jsp?arnumber=6727494&tag=1
    // Equation (26)
    result.mean = left * right.mean;
    Matrix6d leftAdj = left.adjoint();
    result.covariance = leftAdj * right.covariance * leftAdj.transpose();
    makeSymmetric(result.covariance);

    return result;
}


inline UncertainPose operator * (UncertainPose const& left, UncertainPose const& right)
{
    UncertainPose result;

    result.mean = left.mean * right.mean;

    Matrix6d leftAdj = left.mean.adjoint();
    Matrix6d const& sigma_1 = left.covariance;
    Matrix6d sigma_2_transformed = leftAdj * right.covariance * leftAdj.transpose();

    // FIXME: Replace this second order approximation with a better one!
    result.covariance = sigma_1 + sigma_2_transformed;
    makeSymmetric(result.covariance);

    return result;
}

struct UncertainVelocity
{
    Twist mean;
    Matrix6d covariance;

    static UncertainVelocity Zero()
    {
        UncertainVelocity result = { Twist::Zero(), Matrix6d::Zero() };
        return result;
    }
};

struct Time
{
    double seconds;

    static Time Seconds(double value)
    {
        Time result = { value };
        return result;
    }
};

inline UncertainPose operator * (Time duration, UncertainVelocity const& velocity)
{
    UncertainPose result;
    Twist deltaTwist = duration.seconds * velocity.mean;
    result.mean = deltaTwist.exp();
    result.covariance = duration.seconds * velocity.covariance;
    return result;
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

inline Matrix6d adjointXcovXadjointT(Displacement const& pose_ec, Eigen::Matrix<double, 6, 6> const& cov)
{
    Matrix6d adjoint = pose_ec.adjoint();
    Matrix6d transformed_cov = adjoint * cov * adjoint.transpose();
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
