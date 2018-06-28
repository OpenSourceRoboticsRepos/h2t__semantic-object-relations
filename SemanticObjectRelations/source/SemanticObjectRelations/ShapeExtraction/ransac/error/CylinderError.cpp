#include "CylinderError.h"

using namespace semrel;
using namespace Eigen;


CylinderError::CylinderError()
{
}

float CylinderError::error(const Vector3f& point, const ShapePtr& model) const
{
    CylinderPtr cylinder = shapeToCylinder(model);
    
    if (!cylinder->hasHeight())
    {
        // just compute distance to infinite mantle
        float distance = cylinder->getAxis().distance(point) - cylinder->getRadius();
        return distance * distance;
    }
    
    // source: http://liris.cnrs.fr/Documents/Liris-1297.pdf

    /*
     * Visualization:
     *
     *       Side (CASE 1) o p     Circle (CASE 3)
     *    __|______________:____|__
     *      |              :    |
     *    r |              : y  |  Disc (CASE 2)
     *      |           x  :    |
     * -----o---------o--->o----o-------- central axis
     *      a         c    h    b
     *
     * a = top, b = bottom
     * p = point, c = cylinder position
     * h = projected point
     * x = distance along axis, y = distance orthogonal to axis
     */

    

    // have to differentate 3 cases (shortest distance to mantle, disc, circle)

    // h in source
    Vector3f pointOnAxis = cylinder->getAxis().projection(point);
    // x in source
    float distAlongAxis = (cylinder->getPosition() - pointOnAxis).norm();

    // y in source
    float distFromAxis = cylinder->getAxis().distance(point);

    float distToTube = distFromAxis - cylinder->getRadius();
    float distToDisc = distAlongAxis - cylinder->getHeight() / 2;

    float squaredDistance = 0;

    if (distAlongAxis <= cylinder->getHeight() / 2)
    {
        // SIDE or DISC: pointOnAxis inside cylinder
        float distance = std::abs(distToTube);
        if (distFromAxis <= cylinder->getRadius())
        {
            // inside cylinder => distance to disc could be shorter
            distance = std::min(distance, std::abs(distToDisc));
        }
        squaredDistance = distance * distance;
    }
    else if (distFromAxis <= cylinder->getRadius())
    {
        // DISC: projects onto disc
        squaredDistance = distToDisc * distToDisc;
    }
    else
    {
        // CIRCLE: projects onto circle => pythagoras
        squaredDistance = distToTube * distToTube + distToDisc * distToDisc;
    }

    return squaredDistance;
}

