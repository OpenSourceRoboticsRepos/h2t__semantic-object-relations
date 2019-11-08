#pragma once

#include <SemanticObjectRelations/RelationGraph.h>

#include "SpatialRelations.h"


namespace semrel
{

    using SpatialVertex = ShapeVertex;
    using SpatialEdge = SpatialRelations;
    using SpatialGraphAttribs = NoAttrib;

    using SpatialGraph = RelationGraph<SpatialVertex, SpatialEdge, SpatialGraphAttribs>;
    /*
    class SpatialGraph : public RelationGraph<SpatialVertex, SpatialEdge, SpatialGraphAttribs>
    {
    public:

        using RelationGraph::RelationGraph;

    };
    */

}
