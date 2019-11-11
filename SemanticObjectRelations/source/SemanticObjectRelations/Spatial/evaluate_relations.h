#pragma once

#include <SemanticObjectRelations/Shapes.h>

#include "SpatialGraph.h"


namespace semrel
{

    /**
     * @brief Computes the spatial relations between given objects (current
     * and past) and returns them as a `SpatialGraph`.
     *
     * @param currentObjects The objects at time `t`.
     * @param pastObjects The objects at time `t - 1`.
     * @param distanceEqualityThreshold
     *      The distance threshold, e.g. to decide whether objects moved.
     * @return The spatial relations as `SpatialGraph`.
     */
    SpatialGraph evaluateRelations(const ShapeMap& currentObjects, const ShapeMap& pastObjects,
                                   const float distanceEqualityThreshold);


    /**
     * @brief Construct a SpatialGraph for the given objects.
     *
     * The returned graph:
     * - has nodes for each object in `currentObjects`.
     * - has AABBs for current and past objects stored in vertex attributes.
     * - has edges between each pair of objects (without self loops).
     */
    SpatialGraph initializeGraph(const ShapeMap& currentObjects, const ShapeMap& pastObjects);


    /**
     * @brief Computes the contact relation.
     * @param graph The graph (already containing edges).
     */
    void evaluateContactRelations(SpatialGraph& graph);


    /**
     * @brief Computes the static relations.
     * @param graph The graph (already containing edges).
     */
    void evaluateStaticRelations(SpatialGraph& graph);


    /**
     * @brief Computes the dynamic relations.
     * @param graph The graph (already containing edges).
     * @param distanceEqualityThreshold
     *      The distance threshold, e.g. to decide whether objects moved.
     */
    void evaluateDynamicRelations(SpatialGraph& graph, const float distanceEqualityThreshold);

}
