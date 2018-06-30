#include "LineIntersection.h"

namespace semrel
{

void solveQuadratic(float a, float b, float c, bool asRay, std::vector<float>* intersections)
{
    float discriminant = b * b - 4 * a * c;
    if (discriminant < 0)
    {
        // do nothing
    }
    else if (discriminant == 0)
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
