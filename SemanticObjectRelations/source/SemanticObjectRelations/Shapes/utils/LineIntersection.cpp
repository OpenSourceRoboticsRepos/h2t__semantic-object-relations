#include "LineIntersection.h"

#include <set>


namespace semrel
{

namespace intersect
{



void solveQuadratic(float a, float b, float c, bool asRay, std::vector<float>* intersections)
{
    float discriminant = b * b - 4 * a * c;
    if (discriminant < 0)
    {
        // do nothing
    }
    else if (discriminant <= 0)  // use <= to squelch compiler warning
    {
        float t = -b / 2 * a;
        if (!asRay || t >= 0)
        {
            intersections->push_back(-b / 2 * a);
        }
    }
    else
    {
        float t1 = (-b + std::sqrt(discriminant)) / 2 * a;
        float t2 = (-b - std::sqrt(discriminant)) / 2 * a;

        if (!asRay || t1 >= 0)
        {
            intersections->push_back(t1);
        }
        if (!asRay || t2 >= 0)
        {
            intersections->push_back(t2);
        }
    }
}

void storeNearestIntersection(const std::vector<float>& intersections,
                              const ParametrizedLine3f& line,
                              LineIntersectionResult* result)
{
    // find intersection nearest line origin
    auto absComp = [](float t, float s)
    {
        return std::abs(t) < std::abs(s);
    };
    float parameter = *std::min_element(intersections.begin(), intersections.end(), absComp);
    result->parameter = parameter;
    result->point = line.pointAt(parameter);
}

}


LineIntersectionResult intersectWithLine(const Shape& shape, const ParametrizedLine3f& line, bool asRay)
{
    if (dynamic_cast<const Box*>(&shape))
    {
        return intersectWithLine(*dynamic_cast<const Box*>(&shape), line, asRay);
    }
    else if (dynamic_cast<const Cylinder*>(&shape))
    {
        return intersectWithLine(*dynamic_cast<const Cylinder*>(&shape), line, asRay);
    }
    else if (dynamic_cast<const MeshShape*>(&shape))
    {
        return intersectWithLine(*dynamic_cast<const MeshShape*>(&shape), line, asRay);
    }
    else if (dynamic_cast<const Sphere*>(&shape))
    {
        return intersectWithLine(*dynamic_cast<const Sphere*>(&shape), line, asRay);
    }
    throw std::logic_error("Shape of unexpected type: " + shape.str());
}


LineIntersectionResult intersectWithLine(const Box& box, const ParametrizedLine3f& line, bool asRay)
{
    // intersect with the six planes
    std::vector<float> intersections;
    intersections.reserve(6);

    const std::vector<Hyperplane3f> faces = box.getFaces();
    const Eigen::Vector3f dimensions = box.getExtents();
    const Eigen::Matrix3f axes = box.getAxes();

    for (std::size_t i = 0; i < faces.size(); ++i)
    {
        const Hyperplane3f& face = faces[i];

        const int axisNum = static_cast<int>(i) / 2; // 0,1 -> 0 | 2,3 -> 2 | 4,5 -> 3
        std::set<int> otherAxes = {0, 1, 2};
        otherAxes.erase(axisNum);

        // intersect
        float t = line.intersectionParameter(face);
        if (asRay && t < 0)
        {
            continue; // ingore negative values
        }

        // check whether the intersection is inside the face
        const Eigen::Vector3f point = line.pointAt(t);
        const Eigen::Vector3f pointRel = point - box.getPosition();

        // project point onto other axes and check for boundaries
        bool inside = true;
        for (int axisIndex : otherAxes)
        {
            const Eigen::Vector3f axis = axes.col(axisIndex);
            float onAxis = axis.dot(pointRel);
            if (std::abs(onAxis) > dimensions(axisIndex))
            {
                inside = false;
                break;
            }
        }

        if (inside)
        {
            intersections.push_back(t);
        }
    }

    LineIntersectionResult result;
    result.found = (intersections.size() > 0);
    if (result.found)
    {
        detail::storeNearestIntersection(intersections, line,& result);
    }
    return result;
}

LineIntersectionResult intersectWithLine(const Cylinder& cylinder, const ParametrizedLine3f& line, bool asRay)
{
    std::vector<float> intersections;
    intersections.reserve(4);

    const float radius = cylinder.getRadius();

    auto intersectTopBot = [&](Hyperplane3f plane, Eigen::Vector3f center)
    {
        float t = line.intersectionParameter(plane);
        if ((line.pointAt(t) - center).squaredNorm() <= radius * radius)
        {
            intersections.push_back(t);
        }
    };

    intersectTopBot(cylinder.getTopPlane(), cylinder.getTop());
    intersectTopBot(cylinder.getBottomPlane(), cylinder.getBottom());


    // intersect with mantle

    // rotate line to space where cylinder axis is aligned with y axis and solve quadratic equation
    // (rotation keeps length)

    const Eigen::Quaternionf orientation = cylinder.getOrientation(); // rotates y axis to cylinder axis
    const Eigen::Quaternionf toYAligned = orientation.inverse();

    const Eigen::Vector3f origin = toYAligned * line.origin();
    const Eigen::Vector3f dir = toYAligned * line.direction();

    /* Solve equation system for t:
     * Line: p = origin + t * dir
     * Cyl:  x^2 + z^2 = r^2
     *
     * (p = (x,y,z), origin=(ox,oy,oz), dir=(dx,dy,dz))
     *
     * Results in the quadratic equation t^2 * a + t * b + c = 0:
     *
     * t^2 * (dx^2 + dz^2) + t * (2 ox dx + 2 oz dz) + (ox^2 + oz^2 - r^2) = 0
     *
     * Solve with abc-formula:
     *
     * t1/2 = (-b +- sqrt(b^2 - 4ac)) / 2a
     */

    const float ox = origin(0), oz = origin(2);
    const float dx = dir(0), dz = dir(2);

    const float a = dx * dx + dz * dz;
    const float b = 2 * (ox * dx + oz * dz);
    const float c = ox * ox + oz * oz - radius * radius;

    detail::solveQuadratic(a, b, c, asRay, &intersections);

    LineIntersectionResult result;
    result.found = (intersections.size() > 0);
    if (result.found)
    {
        detail::storeNearestIntersection(intersections, line, &result);
    }
    return result;
}

LineIntersectionResult intersectWithLine(const MeshShape& mesh, const ParametrizedLine3f& line, bool asRay)
{

}

LineIntersectionResult intersectWithLine(const Sphere& sphere, const ParametrizedLine3f& line, bool asRay)
{

}

}
