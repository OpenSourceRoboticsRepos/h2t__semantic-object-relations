#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>


namespace semrel
{

    /**
     * @brief Base class for error computation of a Shape object w.r.t. a 3D point.
     * 
     * The returned error should reflect the squared distance of the given 
     * point to the shape. 
     */
    class ShapeError
    {
    public:

        /// Constructor.
        ShapeError();

        
        /// Returns the squared distance of the given point to the shape model.
        virtual float error(const Eigen::Vector3f& point, const ShapePtr& model) const = 0;

    };

}
