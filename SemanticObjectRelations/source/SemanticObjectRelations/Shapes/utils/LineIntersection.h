#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>


namespace semrel
{
    struct LineIntersectionResult
    {
        /// True if an intersection has been found, false otherwise.
        bool found;
        /// The intersection line parameter if found.
        float parameter;
        /// The intersection point if found.
        Eigen::Vector3f point;
    };


namespace detail
{
    /**
     * @brief Solves a quadratic equation of the form a * t^2 + b * t + c = 0
     * and stores found (unique) solutions in the given intersections vector.
     * @param asRay if true, only positive solutions are stored
     */
    void solveQuadratic(float a, float b, float c, bool asRay, std::vector<float> *intersections);


    /**
     * @brief Stores the nearest intersection in a line intersection result.
     * @param intersections
     * @param line
     * @param result
     */
    void storeNearestIntersection(const std::vector<float>& intersections,
                                  const ParametrizedLine3f& line,
                                  LineIntersectionResult* result);
}


    LineIntersectionResult intersectWithLine(const Shape& shape, const ParametrizedLine3f& line, bool asRay);

    LineIntersectionResult intersectWithLine(const Box& box, const ParametrizedLine3f& line, bool asRay);
    LineIntersectionResult intersectWithLine(const Cylinder& cylinder, const ParametrizedLine3f& line, bool asRay);
    LineIntersectionResult intersectWithLine(const MeshShape& mesh, const ParametrizedLine3f& line, bool asRay);
    LineIntersectionResult intersectWithLine(const Sphere& sphere, const ParametrizedLine3f& line, bool asRay);


}
