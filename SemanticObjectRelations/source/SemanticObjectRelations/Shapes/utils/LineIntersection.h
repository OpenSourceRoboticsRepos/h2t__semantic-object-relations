#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>

namespace semrel
{

    /**
     * @brief The LineIntersection class allows to compute the intersection between a 
     * line or ray (Eigen::ParametrizedLine3f) and a Shape object.
     * 
     * Use LineIntersection::intersect() to compute the point of intersection between a 
     * parametrized line and a shape object which is closest to the line's origin.
     * If asRay is true (default), only intersections in the positive direction of the 
     * line are considered. If asRay is false, the point of intersection with the smallest
     * absolute distance to the line's origin is kept.
     * 
     * If LineIntersection::intersect() returned true, use 
     * LineIntersection::getIntersectionLineParameter() or LineIntersection::getIntersectionPoint()
     * to retrieve the line parameter of the respective point of intersection.
     */
    class LineIntersection
    {
    public:
        /// Constructor (does no initialization required).
        LineIntersection();

        /**
         * @brief Intersect the given shape and line.
         * If a point of intersection was found, true is returned and getIntersectionLineParameter()
         * can be used to retrieve the respective line parameter.
         * @return true if there is an intersection
         */
        bool intersect(const Shape& shape, const Eigen::ParametrizedLine3f& line, bool asRay = true);

        /// Overload of LineIntersection::intersect().
        bool intersect(const Box& shape, const Eigen::ParametrizedLine3f& line, bool asRay = true);
        /// Overload of LineIntersection::intersect().
        bool intersect(const Cylinder& shape, const Eigen::ParametrizedLine3f& line, bool asRay = true);
        /// Overload of LineIntersection::intersect().
        bool intersect(const Sphere& shape, const Eigen::ParametrizedLine3f& line, bool asRay = true);
        /// Overload of LineIntersection::intersect().
        bool intersect(const MeshShape& shape, const Eigen::ParametrizedLine3f& line, bool asRay = true);

        
        /**
         * @brief Returns the line parameter of a previously found intersection. 
         * Only call this method if a previous call to intersect() returned true.
         */ 
        float getIntersectionLineParameter();
        /**
         * @brief Returns a previously found intersection point.
         * Only call this method if a previous call to intersect() returned true.
         */ 
        Eigen::Vector3f getIntersectionPoint() const;
        
    private:
        
        /**
         * @brief Solves a quadratic equation of the form a * t^2 + b * t + c = 0
         * and stores found (unique) solutions in the given intersections vector.
         * @param asRay if true, only positive solutions are stored
         */
        static void solveQuadratic(float a, float b, float c, std::vector<float>& intersections, bool asRay);

        /// Sets intersectionLineParameter to the intersection parameter with the smallest absolute value.
        void storeNearestIntersection(const std::vector<float>& intersections, const Eigen::ParametrizedLine3f& line);
        void storeIntersection(float parameter, const Eigen::ParametrizedLine3f& line);

        /// The previously found intersection line parameter.
        float intersectionLineParameter = 0;
        /// The previously found intersection point.
        Eigen::Vector3f intersectionPoint = Eigen::Vector3f::Zero(); 

    };

}
