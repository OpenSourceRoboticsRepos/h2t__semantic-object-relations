#pragma once

#include <SemanticObjectRelations/ContactDetection/ContactPoint.h>

#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/Shapes/ShapeSet.h>

#include <string>

namespace semrel
{

    struct ContactEdge
    {
        /// The contact points between the two objects.
        ContactPointList contactPoints;
    };

 
    /**
     * @brief A graph storing the contact points between each pair of objects.
     */
    class ContactGraph : public RelationGraph<ShapeVertex, ContactEdge>
    {
    public:
        
        using RelationGraph<ShapeVertex, ContactEdge>::RelationGraph;
        
        virtual std::string name() const override;
        virtual std::string strEdge(Edge e) const override;
        
    };
    
}



