#include "SphereError.h"


using namespace semrel;

SphereError::SphereError()
{
}

float SphereError::error(const Eigen::Vector3f& point, const ShapePtr& model) const
{
    SpherePtr sphere = shapeToSphere(model);

    // distance center <-> point minus radius
    float distance = (point - sphere->getPosition()).norm() - sphere->getRadius();
    return distance * distance;
}
