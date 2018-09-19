#include "Utils.h"

namespace kinrel
{

#if 0

Eigen::Twistd unwrapTwist(Eigen::Twistd current_twist, Eigen::Displacementd const& current_displacement, Eigen::Twistd previous_twist, bool& changed)
{
    Eigen::Vector3d current_angular_component = Eigen::Vector3d(current_twist.rx(), current_twist.ry(), current_twist.rz());
    double current_rotation_angle = current_angular_component.norm();
    Eigen::Vector3d current_angular_direction = current_angular_component / current_rotation_angle;
    Eigen::Vector3d previous_angular_component = Eigen::Vector3d(previous_twist.rx(), previous_twist.ry(), previous_twist.rz());
    double previous_rotation_angle = previous_angular_component.norm();
    Eigen::Vector3d previous_angular_direction = previous_angular_component / previous_rotation_angle;

    // FIXME: What does the following statement mean?
    //  "The difference should be around 2PI (a little bit less)"
    Eigen::Vector3d diff = current_angular_component - previous_angular_component;
    if (diff.norm() > M_PI
            || current_angular_direction.dot(previous_angular_direction) < -0.8)
    {

        Eigen::Vector3d new_angular_component;

        Eigen::Twistd unwrapped_twist;
        // Two cases:
        // 1) Jump from PI to -PI or vice versa
        // 1) Jump from 2*PI to 0 or from -2*PI to zero
        if (previous_rotation_angle + 0.3 < 2*M_PI)
        {
            // If previous and current are looking in opposite directions -> scalar product will be close to -1
            if (current_angular_direction.dot(previous_angular_direction) < 0)
            {
                new_angular_component = M_PI*previous_angular_direction -(M_PI - current_rotation_angle)*current_angular_direction;
            }
            else // If both are looking in the same direction -> scalar product is close to +1
            {
                new_angular_component = M_PI*previous_angular_direction +(M_PI - current_rotation_angle)*current_angular_direction;
            }
        }
        else
        {
            //std::cout << "Numeric instability in the logarithm of a homogeneous transformation!" << std::endl;

            // If previous and current are looking in opposite directions -> scalar product will be close to -1
            if(current_angular_direction.dot(previous_angular_direction) < 0)
            {
                new_angular_component= std::min(2*M_PI, previous_rotation_angle)*previous_angular_direction +current_rotation_angle*current_angular_direction;
            }// If both are looking in the same direction -> scalar product is close to +1
            else{
                new_angular_component= std::min(2*M_PI, previous_rotation_angle)*previous_angular_direction +current_rotation_angle*current_angular_direction;
            }
        }

        double n2 = new_angular_component.squaredNorm();  // ||wtilde||^2
        double n = sqrt(n2);
        double sn = sin(n);
        double val = (double(2.0) * sn - n * (double(1.0) + std::cos(n))) / (double(2.0) *n2 * sn);

        Eigen::Vector3d RE3Element = current_displacement.getR3Element();
        Eigen::Vector3d lin = -0.5 * new_angular_component.cross(RE3Element);
        lin += (double(1.0) - val * n2 ) * RE3Element;
        lin += val * new_angular_component.dot(RE3Element) * new_angular_component;

        unwrapped_twist = Eigen::Twistd(new_angular_component.x(), new_angular_component.y(), new_angular_component.z(), lin.x(), lin.y(), lin.z());

        if (std::fabs(val) > 10)
        {
            std::cout << "Numeric instability in the logarithm of a homogeneous transformation. Val: " << val << std::endl;
        }

        changed = true;
        return unwrapped_twist;
    }
    else
    {
        changed = false;
        return current_twist;
    }
}

#endif

}
