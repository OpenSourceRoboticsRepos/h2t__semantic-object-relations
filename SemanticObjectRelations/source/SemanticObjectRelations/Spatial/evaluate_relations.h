#pragma once

#include <SemanticObjectRelations/Shapes.h>

#include "SpatialGraph.h"


namespace semrel
{

    SpatialGraph evaluate_relations(const ShapeMap& objects, const ShapeMap& pastObjects,
                                    const float distanceEqualityThreshold);


    void evaluate_contact_relations(SpatialGraph& graph);


    void evaluate_static_relations(SpatialGraph& graph, const ShapeMap& objects);


    void evaluate_dynamic_relations(SpatialGraph& graph,
                                    const float distanceEqualityThreshold);

}
