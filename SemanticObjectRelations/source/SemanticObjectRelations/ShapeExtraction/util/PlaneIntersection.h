#pragma once

#include <SemanticObjectRelations/Shapes/EigenTypedefs.h>


namespace semrel
{

    /**
     * @brief A class that does plane-plane intersection of two 2D planes in 3D space,
     * resulting in a line in 3D space.
     */
    class PlaneIntersection
    {

    public:

        /// Compute the intersection line between the two given planes.
        static ParametrizedLine3f intersect(const Hyperplane3f& plane1,
                                            const Hyperplane3f& plane2);

        
    private:
        
        /// Private constructor.
        PlaneIntersection();

    };

}
