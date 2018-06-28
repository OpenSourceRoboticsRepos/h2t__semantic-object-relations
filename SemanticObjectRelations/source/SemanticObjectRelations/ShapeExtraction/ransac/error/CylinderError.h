#pragma once

#include <SemanticObjectRelations/Shapes/Cylinder.h>

#include "ShapeError.h"


namespace semrel
{

    class CylinderError : public ShapeError
    {
    public:

        /// Constructor.
        CylinderError();

        
        /**
         * If the given cylinder does not have height, returns the squared 
         * distance of point to the cylinder's mantle (infinitely continued).
         * 
         * If the given cylinder has height, returns the squared distance
         * of point to the cylinder.
         * 
         * @see Cylinder::hasHeight() 
         */
        virtual float error(const Eigen::Vector3f& point, const ShapePtr& model) const override;

    };

}
