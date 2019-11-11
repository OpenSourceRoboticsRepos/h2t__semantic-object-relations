#pragma once

#include <SemanticObjectRelations/RelationGraph.h>
#include <SemanticObjectRelations/Shapes/AxisAlignedBoundingBox.h>

#include "SpatialRelations.h"


namespace semrel
{

    struct SpatialVertex : public ShapeVertex
    {
        AxisAlignedBoundingBox currentAABB;
        AxisAlignedBoundingBox pastAABB;
    };

    struct SpatialEdge
    {
        SpatialRelations rels;
    };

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
