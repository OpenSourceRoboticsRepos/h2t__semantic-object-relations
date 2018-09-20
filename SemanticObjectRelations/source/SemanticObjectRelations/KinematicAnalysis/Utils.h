#pragma once

#include <pcl/point_types.h>
#include <Eigen/Core>
#include <Eigen/Geometry>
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
        Vector6d result;
        result << linear(), angular();
        return result;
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

// Eigen implementation

struct EigenDisplacement;

struct EigenTwist
{
    EigenTwist() = default;

    EigenTwist(double rx, double ry, double rz,
               double vx, double vy, double vz)
    {
        angular() = Eigen::Vector3d(rx, ry, rz);
        linear() = Eigen::Vector3d(vx, vy, vz);
    }

    EigenTwist(Eigen::Vector3d const& lin,
               Eigen::Vector3d const& ang)
    {
        linear() = lin;
        angular() = ang;
    }

    static EigenTwist Zero()
    {
        return EigenTwist(Eigen::Vector3d::Zero(), Eigen::Vector3d::Zero());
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

    EigenTwist operator - () const
    {
        Eigen::Vector3d negLinear = -linear();
        Eigen::Vector3d negAngular = -angular();
        return EigenTwist(negLinear, negAngular);
    }

    double norm() const
    {
        return data.norm();
    }

    EigenDisplacement exp() const;

    EigenTwist& operator *= (double scalar)
    {
        data *= scalar;
        return *this;
    }

private:
    Vector6d data;
};

inline EigenTwist operator * (double scalar, EigenTwist twist)
{
    return twist *= scalar;
}

static const double PRECISION = 1.0e-6;
static const double PRECISION2 = 1.0e-2;

struct EigenDisplacement
{
    EigenDisplacement() = default;

    explicit EigenDisplacement(Eigen::Vector3d const& translation,
                               Eigen::Quaterniond const& rotation)
        : trans(translation)
        , rot(rotation)
    { }

    explicit EigenDisplacement(Eigen::Matrix4d const& pose)
    {
        trans = pose.col(3).head<3>();
        rot = Eigen::Quaterniond(pose.block<3, 3>(0, 0));
    }

    static EigenDisplacement Identity()
    {
        return EigenDisplacement(Eigen::Vector3d::Zero(),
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

    EigenDisplacement inverse() const
    {
        Eigen::Quaterniond invRot = rot.conjugate();
        return EigenDisplacement(-(invRot * trans), invRot);
    }

    EigenDisplacement operator * (EigenDisplacement const& right) const
    {
        return EigenDisplacement(rot * right.trans + trans, rot * right.rot);
    }

    EigenTwist log() const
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
            return EigenTwist(trans, ang);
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

            return EigenTwist(lin, ang);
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

inline EigenDisplacement EigenTwist::exp() const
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

    return EigenDisplacement(trans, rot);
}

inline EigenTwist operator * (Matrix6d const& adjoint, EigenTwist const& twist)
{
    Vector6d result = adjoint * twist.vector();
    return EigenTwist(result.head<3>(), result.tail<3>());
}



#if 0
typedef LgsmTwist Twist;
typedef LgsmDisplacement Displacement;
#else
typedef EigenTwist Twist;
typedef EigenDisplacement Displacement;
#endif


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

#if 0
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

#endif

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

}
