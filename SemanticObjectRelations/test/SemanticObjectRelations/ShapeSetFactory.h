#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>


namespace semrel {


    class ShapeSetFactory
    {
        
    public:
        
        ShapeSetFactory();
        
        
        /// Constructs a randomly filled ShapeSet with num elements.
        /// @param maxID the maximal ID of an object
        static ShapeSet makeShapeSet(std::size_t num, long maxID = 100);
        
    };

}
