/*
 * This file is part of ArmarX.
 *
 * ArmarX is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * ArmarX is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * @package    corcal::core::ssr
 * @author     Christian R. G. Dreher <christian.dreher@student.kit.edu>
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "evaluate_relations.h"

// STD/STL
#include <cmath>
#include <string>

#include <SemanticObjectRelations/Shapes.h>
#include <SemanticObjectRelations/Hooks/Log.h>

#include "SpatialGraph.h"


using namespace semrel;

using Type = SpatialRelations::Type;


SpatialGraph spatial::evaluateRelations(const ShapeMap& currentObjects, const ShapeMap& pastObjects,
                                        const Parameters& parameters)
{
    SpatialGraph graph = initializeGraph(currentObjects, pastObjects);

    semrel::spatial::evaluateContactRelations(graph);
    semrel::spatial::evaluateStaticRelations(graph);
    semrel::spatial::evaluateDynamicRelations(graph, parameters);

    return graph;
}

SpatialGraph spatial::evaluateStaticRelations(const ShapeMap& objects)
{
    SpatialGraph graph = initializeGraph(objects, {});

    evaluateContactRelations(graph);
    evaluateStaticRelations(graph);

    return graph;
}


SpatialGraph spatial::initializeGraph(const ShapeMap& currentObjects, const ShapeMap& pastObjects)
{
    SpatialGraph graph(currentObjects);

    // Compute AABBs and make completely connected.
    for (auto u : graph.vertices())
    {
        // TODO: handle missing object.
        u.attrib().currentAABB = currentObjects.at(u.objectID())->getAABB();
        if (auto find = pastObjects.find(u.objectID()); find != pastObjects.end())
        {
            u.attrib().pastAABB = pastObjects.at(u.objectID())->getAABB();
        }
        else
        {
            u.attrib().pastAABB = AxisAlignedBoundingBox({0,0,0}, {0,0,0});
        }

        for (auto v : graph.vertices())
        {
            if (u != v)
            {
                graph.addEdge(u, v);
            }
        }
    }
    return graph;
}


void spatial::evaluateContactRelations(SpatialGraph& graph)
{
    for (auto edge : graph.edges())
    {
        if (edge.source().attrib().currentAABB.isColliding(edge.target().attrib().currentAABB))
        {
            edge.attrib().relations.set(Type::contact, true);
        }
    }
}


void spatial::evaluateStaticRelations(SpatialGraph& graph)
{
    for (auto edge : graph.edges())
    {
        const AxisAlignedBoundingBox& sourceAABB = edge.source().attrib().currentAABB;
        const AxisAlignedBoundingBox& targetAABB = edge.target().attrib().currentAABB;

        auto reverseEdge = graph.edge(edge.target(), edge.source());

        // Left
        if (sourceAABB.maxX() < targetAABB.minX())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is left of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_left_of, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_right_of, true);
        }
        // Right
        else if (sourceAABB.minX() > targetAABB.maxX())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is right of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_right_of, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_left_of, true);
        }

        // Below
        if (sourceAABB.maxY() < targetAABB.minY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is below of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_below, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_above, true);
        }
        // Above
        else if (sourceAABB.minY() > targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is above of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_above, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_below, true);
        }

        // Behind
        if (sourceAABB.maxZ() < targetAABB.minZ())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is behind of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_behind_of, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_in_front_of, true);
        }
        // In front
        else if (sourceAABB.minZ() > targetAABB.maxZ())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is in front of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_in_front_of, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_behind_of, true);
        }

        // Inside
        if (targetAABB.minX() < sourceAABB.minX() and sourceAABB.maxX() < targetAABB.maxX() and targetAABB.minZ() > sourceAABB.minZ()
            and sourceAABB.maxZ() > targetAABB.maxZ() and targetAABB.minY() < sourceAABB.maxY() and sourceAABB.maxY() <= targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " is inside of " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_inside, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_surround, true);
        }
        // Surround
        else if (targetAABB.minX() > sourceAABB.minX() and sourceAABB.maxX() > targetAABB.maxX() and targetAABB.minZ() < sourceAABB.minZ()
             and sourceAABB.maxZ() < targetAABB.maxZ() and targetAABB.minY() > sourceAABB.maxY() and sourceAABB.maxY() >= targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << edge.sourceObjectID() << " surrounds " << edge.targetObjectID();
            edge.attrib().relations.set(Type::static_surround, true);
            // =>
            reverseEdge.attrib().relations.set(Type::static_inside, true);
        }
    }
}


void spatial::evaluateDynamicRelations(SpatialGraph& graph, const Parameters& parameters)
{
    const float& distanceEqualityThreshold = parameters.distanceEqualityThreshold;

    for (auto edge : graph.edges())
    {
        const AxisAlignedBoundingBox& sourceAABB = edge.source().attrib().currentAABB;
        const AxisAlignedBoundingBox& targetAABB = edge.target().attrib().currentAABB;
        const AxisAlignedBoundingBox& sourcePastAABB = edge.source().attrib().pastAABB;
        const AxisAlignedBoundingBox& targetPastAABB = edge.target().attrib().pastAABB;

        auto reverseEdge = graph.edge(edge.target(), edge.source());

        const float delta_ab = sourceAABB.centralDistance(targetAABB);
        const float delta_ab_past = sourcePastAABB.centralDistance(targetPastAABB);

        // If the bounding boxes are colliding now and also did so earlier
        const bool p1 = sourceAABB.isColliding(targetAABB)
            and sourcePastAABB.isColliding(targetPastAABB);
        // If the bounding boxes are not colliding now and also did not so earlier
        const bool p2 = not sourceAABB.isColliding(targetAABB)
            and not sourcePastAABB.isColliding(targetPastAABB);

        // If objects are in contact and were in contact earlier
        if (p1)
        {
            // Instead of checking if the centers of the objects are the very same point (as suggested in the
            // paper), we also compute delta and check for the distance to be below the distance eq. threshold zeta
            const bool p3 = sourceAABB.centralDistance(sourcePastAABB) < (distanceEqualityThreshold / 2);
            const bool p4 = targetAABB.centralDistance(targetPastAABB) < (distanceEqualityThreshold / 2);

            // If both objects moved
            if (p3 and p4)
            {
                edge.attrib().relations.set(Type::dynamic_moving_together, true);
                reverseEdge.attrib().relations.set(Type::dynamic_moving_together, true);
            }
            // If no object moved
            else if (!p3 and !p4)
            {
                edge.attrib().relations.set(Type::dynamic_halting_together, true);
                reverseEdge.attrib().relations.set(Type::dynamic_halting_together, true);
            }
            // If exactly one object moved
            else if (p3 xor p4)
            {
                edge.attrib().relations.set(Type::dynamic_fixed_moving_together, true);
                reverseEdge.attrib().relations.set(Type::dynamic_fixed_moving_together, true);
            }
        }
        // If objects were not in contact and were not in contact earlier
        else if (p2)
        {
            // If the distance now is (considerably) smaller than previously. Note: Added minus to the distance
            // equality threshold (zeta), which is not in the paper, but doesn't make sense otherwise
            if (delta_ab - delta_ab_past < -distanceEqualityThreshold)
            {
                edge.attrib().relations.set(Type::dynamic_getting_close, true);
                reverseEdge.attrib().relations.set(Type::dynamic_getting_close, true);
            }
            // If the distance now is (considerably) greater than previously
            else if (delta_ab - delta_ab_past > distanceEqualityThreshold)
            {
                edge.attrib().relations.set(Type::dynamic_moving_apart, true);
                reverseEdge.attrib().relations.set(Type::dynamic_moving_apart, true);
            }
            // This case is basically: | delta_ab - delta_ab_past | < zeta
            // In words: The distance between the objects now and then has not considerably changed
            else
            {
                edge.attrib().relations.set(Type::dynamic_stable, true);
                reverseEdge.attrib().relations.set(Type::dynamic_stable, true);
            }

        }
    }
}

