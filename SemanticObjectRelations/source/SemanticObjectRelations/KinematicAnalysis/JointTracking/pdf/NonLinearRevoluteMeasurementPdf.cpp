#include "NonLinearRevoluteMeasurementPdf.h"

#include <Eigen/Geometry>
#include <Eigen/Lgsm>

using namespace BFL;

#define REV_PDF_DIM 6
#define REV_CONDITIONAL_VAR_DIM 7
#define REV_NUM_CONDITIONAL_ARGS 2

NonLinearRevoluteMeasurementPdf::NonLinearRevoluteMeasurementPdf(const Gaussian& additiveNoise) :
    AnalyticConditionalGaussianAdditiveNoise(additiveNoise,REV_NUM_CONDITIONAL_ARGS),
    dfx(REV_PDF_DIM, REV_CONDITIONAL_VAR_DIM)
{

}

NonLinearRevoluteMeasurementPdf::~NonLinearRevoluteMeasurementPdf()
{

}

MatrixWrapper::ColumnVector NonLinearRevoluteMeasurementPdf::ExpectedValueGet() const
{
    ColumnVector state = ConditionalArgumentGet(0);

    double phi = state(1);
    double theta = state(2);
    double sp = sin(phi);
    double cp = cos(phi);
    double st = sin(theta);
    double ct = cos(theta);

    // FIXME: Actually, there is one degree of freedom less!
    //  Let w = rv * (cos(phi)*sin(theta), sin(phi)*sin(theta), cos(theta))^T
    //      p = (px, py, pz)

    //  Then:
    //      Twist of the revolute joint t
    //      t = (w, (- w) x p) = (w, p x w)
    //  Now consider a different point q = p + a * w, then
    //      q x w = (p + a * w) x w = p x w + a * w x w = p x w (since w x w = 0)
    //  Therefore, it should be enough to store px, py and assume pz = 0
    //  This may allow the Kalman filter to get better results
    //  ERROR: z = 0  is not a sensible way to restrict the DoF!
    //         The position can be freely chosen on the plane defined by dot(w, p) = 0
    //  This is more difficult than we thought: A line has 4-dof but not straightforward
    //  parametrization consisting of 4 parameters.
    //  We can use the following schema:
    //  - Let alpha and beta define a point on sphere centered at the origin with radius r
    //  - We can define this point p = r * (cos(alpha)*sin(beta), sin(alpha)*sin(beta), cos(beta))^T = (x, y, z)^T
    //  - Then, we can choose a direction tangentially to this point on the sphere (gamma).
    //  - This defines the line (x, y, z, gamma)
    //  How to compute the standard definition: y = p + a * d
    //  - Obviously, p = p is a point on the line. But how to get d from (x, y, z, gamma)?
    // Not fixable, because it is too complicated, I guess ...
    // The advantage of this representation is that the derivative is easy to compute

    double px = state(3);
    double py = state(4);
    double pz = state(5);

    Eigen::Vector3d rev_joint_orientation = Eigen::Vector3d(cp * st, sp * st, ct);
    Eigen::Vector3d rev_joint_position = Eigen::Vector3d(px, py, pz);

    double rv = state(6);

    Eigen::Vector3d joint_translation = (-rv * rev_joint_orientation).cross(rev_joint_position);

    Eigen::Twistd joint_pose = Eigen::Twistd(rv * rev_joint_orientation.x(),
                                             rv * rev_joint_orientation.y(),
                                             rv * rev_joint_orientation.z(),
                                             joint_translation.x(),
                                             joint_translation.y(),
                                             joint_translation.z());

    ColumnVector expected_pose(REV_PDF_DIM);
    expected_pose(1) = joint_pose.vx();
    expected_pose(2) = joint_pose.vy();
    expected_pose(3) = joint_pose.vz();
    expected_pose(4) = joint_pose.rx();
    expected_pose(5) = joint_pose.ry();
    expected_pose(6) = joint_pose.rz();

    return expected_pose + this->AdditiveNoiseMuGet();
}

MatrixWrapper::Matrix NonLinearRevoluteMeasurementPdf::dfGet(unsigned int i) const
{
    if (i == 0) //derivative to the first conditional argument (x)
    {
        double phi = ConditionalArgumentGet(0)(1);
        double theta = ConditionalArgumentGet(0)(2);
        double sp = sin(phi);
        double cp = cos(phi);
        double st = sin(theta);
        double ct = cos(theta);

        double px = ConditionalArgumentGet(0)(3);
        double py = ConditionalArgumentGet(0)(4);
        double pz = ConditionalArgumentGet(0)(5);
        double rv = ConditionalArgumentGet(0)(6);

        dfx = 0;

        // df/d(phi)
        dfx(1, 1) = -rv * cp * st * pz; // CHECKED
        dfx(2, 1) = -rv * sp * st * pz; // CHECKED
        dfx(3, 1) = rv * st * (cp * px + sp * py); // CHECKED
        dfx(4, 1) = -rv * sp * st; // CHECKED
        dfx(5, 1) = rv * cp * st; // CHECKED
        dfx(6, 1) = 0; // CHECKED

        // df/d(theta)
        dfx(1, 2) = -rv * (st * py + sp * ct * pz);
        dfx(2, 2) = rv * (cp * ct * pz + st * px);
        dfx(3, 2) = rv * ct * (sp * px - cp * py);
        dfx(4, 2) = rv * cp * ct;
        dfx(5, 2) = rv * sp * ct;
        dfx(6, 2) = -rv * st;

        // df/d(px)
        dfx(2, 3) = -rv * ct;
        dfx(3, 3) = rv * sp * st;

        // df/d(py)
        dfx(1, 4) = rv * ct;
        dfx(3, 4) = -rv * cp * st;

        // df/d(pz)
        dfx(1, 5) = -rv * sp * st;
        dfx(2, 5) = rv * cp * st;

        // df/d(q)
        dfx(1, 6) = ct * py - sp * st * pz;
        dfx(2, 6) = cp * st * pz - ct * px;
        dfx(3, 6) = st * (sp * px - cp * py);
        dfx(4, 6) = cp * st;
        dfx(5, 6) = sp * st;
        dfx(6, 6) = ct;

        // df/d(q_vel)
        dfx(1, 7) = 0;
        dfx(2, 7) = 0;
        dfx(3, 7) = 0;
        dfx(4, 7) = 0;
        dfx(5, 7) = 0;
        dfx(6, 7) = 0;
        return dfx;
    }
    else
    {
        std::cout << "NonLinearRevoluteMeasurementPdf::dfGet: "
                  << "The derivative is not implemented for the " << i << "th conditional argument"
                  << std::endl;
        exit(BFL_ERRMISUSE);
    }
}

