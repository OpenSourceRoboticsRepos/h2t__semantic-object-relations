#pragma once

#include <SemanticObjectRelations/Shapes/Box.h>

#include "ShapeError.h"


namespace semrel
{

    /// Box error.
    class BoxError : public ShapeError
    {

    public:

        /// Constructor.
        BoxError();

        /// Returns the squared distance of point to the box.
        virtual float error(const Eigen::Vector3f& point, const ShapePtr& model) const override;

    };
    
}
