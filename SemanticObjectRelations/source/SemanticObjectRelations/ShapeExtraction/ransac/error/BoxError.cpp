#include "BoxError.h"

using namespace semrel;
using namespace Eigen;

semrel::BoxError::BoxError()
{
}


float BoxError::error(const Vector3f& point, const ShapePtr& model) const
{
    BoxPtr box = shapeToBox(model);

    /* Cases:
     *
     * 0) behind all six faces => inside Box => error =
     * 1) outside exactly one face => distance to this face
     * 2) outside exactly two faces (orthogonal) => distance to intersection line
     * 3) outside exactly three faces => distance to corner
     *
     * In (1-3), the distance can be computed
     * by Pythagoras over the single distances as kathetes
     */

    std::vector<float> signedDistances;

    for (Hyperplane3f face : box->getFaces())
    {
        signedDistances.push_back(face.signedDistance(point));
    }

    float sumSquaredDistances = 0;

    for (float signedDistance : signedDistances)
    {
        // check whether at least one signedDistance is positive (=> point outside box)
        if (signedDistance > 0)
        {
            // sum up squared distances
            sumSquaredDistances += signedDistance * signedDistance;
        }
    }

    float squaredDistance = 0;
    if (sumSquaredDistances > 0)
    {
        // at least one distance indicated outside
        squaredDistance = sumSquaredDistances;
    }
    else
    {
        // inside => return smallest distance
        float minDistance = std::numeric_limits<float>::max();
        for (float d : signedDistances)
        {
            minDistance = std::min(minDistance, std::abs(d));
        }
        squaredDistance = minDistance * minDistance;
    }

    return squaredDistance;
}

