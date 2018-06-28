#pragma once

#include <SemanticObjectRelations/Shapes/Sphere.h>

#include "ShapeError.h"


namespace semrel
{

    /**
     * @brief Base class for error computation of a Shape object w.r.t. a 3D point.
     * 
     * The returned error should reflect the squared distance of the given 
     * point to the shape. 
     */
    class SphereError : public ShapeError
    {
    public:

        /// Constructor.
        SphereError();

        /// Returns the squared distance of the given point to the sphere.
        virtual float error(const Eigen::Vector3f& point, const ShapePtr& model) const override;

    };

}
