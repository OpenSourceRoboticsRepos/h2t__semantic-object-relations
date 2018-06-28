#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include "RelationGraph.h"

namespace semrel
{
    /**
     * @brief A container class for a relation graph with corresponding scene objects.
     * 
     * @param RelationGraphT The relation graph type.
     */
    template <class RelationGraphT>
    class SceneRelation
    {
    public:
        /// No initialization constructor.
        SceneRelation() 
        {}
        /// Initialize from given relation graph and objects.
        SceneRelation(const RelationGraphT& relationGraph, const std::vector<ShapePtr> objects) :
            relationGraph_(relationGraph), objects_(objects)
        {}
        
        /// Returns a reference to the relation graph.
        RelationGraphT& relationGraph() { return relationGraph_; }
        /// Return the relation graph.
        const RelationGraphT& relationGraph() const { return relationGraph_; }
        
        /// Returns a reference to the objects.
        std::vector<ShapePtr>& objects() { return objects_; }
        /// Returns the objects.
        const std::vector<ShapePtr>& objects() const { return objects_; }
        
    private:
        
        /// The relation graph.
        RelationGraphT relationGraph_;
        /// The objects.
        std::vector<ShapePtr> objects_;
        
    };

}
