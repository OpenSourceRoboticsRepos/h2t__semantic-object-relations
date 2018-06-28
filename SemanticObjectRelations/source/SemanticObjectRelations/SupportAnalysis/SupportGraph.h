#pragma once

#include <SemanticObjectRelations/RelationGraph/GraphvizWriter.h>
#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/RelationGraph/SceneRelation.h>

#include <SemanticObjectRelations/Shapes/Shapes.h>


namespace semrel {

    struct SupportVertex : public ShapeVertex
    {
        /// Support area ratio of the object.
        float supportAreaRatio = 0;
        /// Whether the object is considered safe or unsafe.
        bool safe = true;
    };
    struct SupportEdge
    {
        /// Whether the separating plane is considered vertical.
        bool verticalSeparatingPlane = false;
        /// Whether the edge was added by uncertainty detection.
        bool fromUncertaintyDetection = false;
    };

    
    /**
     * @brief Representation of a binary support relation between scene objects.
     */
    class SupportGraph : public RelationGraph<SupportVertex, SupportEdge>
    {
        
    public:
        
        // inherit contructors
        using RelationGraph<SupportVertex, SupportEdge>::RelationGraph;

        virtual std::string name() const;
        virtual std::string strVertex(Vertex v) const;
        virtual std::string strEdge(Edge e) const;

        
        /// Get a GraphvizWriter for visualization.
        static GraphvizWriter<SupportGraph> getGraphvizWriter();
        
        
    protected:
        
        /// Labels edges according to their attributes.
        static void graphvizEdgeWriter(std::ostream&, const SupportGraph&, const Edge&);
        
    };

    
    using SceneSupportRelation = SceneRelation<SupportGraph>;
    
}
