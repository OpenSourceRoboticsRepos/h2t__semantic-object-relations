#pragma once

#include <set>

#include "Shape.h"


namespace semrel {


    /// Provides comparison operator for ShapeSet.
    class LessShapeID
    {
    public:
        bool operator ()(const ShapePtr& lhs, const ShapePtr& rhs)
        {
            // should not get passed a nullptr
            return lhs->getID() < rhs->getID();
        }
    };
    
    
    /**
     * @brief A set of Shapes.
     * 
     * Shapes are identified by their ID (irrelevant of shape type).
     * Prohibits `nullptr`.
     */
    class ShapeSet : public std::set<ShapePtr, LessShapeID>
    {
    private:
        using Super = std::set<ShapePtr, LessShapeID>;
        
    public:
        
        // inherit all constructors
        using std::set<ShapePtr, LessShapeID>::set;
        
        
        /// Like std::set::insert(value), but checks for nullptr.
        /// @throws std::invalid_argument if shape is nullptr
        std::pair<Super::iterator, bool> insert(ShapePtr shape);

        
        /// Searches for a shape with the given ID and returns it.
        /// @throws std::out_of_range if no shape with the given ID was found.
        ShapePtr findID(ShapeID id) const;
        
    };
    
    
    std::ostream& operator <<(std::ostream& os, const ShapeSet& shapeList);

}
