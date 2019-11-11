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


namespace
{
    /**
     * @brief Helper function to perform a trivial collision check of two axis-aligned bounding boxes a and b
     * @param a First bounding box
     * @param b Second bounding box
     * @return True if the bounding boxes collide, false otherwise
     */
    bool isColliding(const AxisAlignedBoundingBox& a, const AxisAlignedBoundingBox& b)
    {
        // This function is equivalent to TNR in the paper
        // Sources:
        //  - (original) https://developer.mozilla.org/en-US/docs/Games/Techniques/3D_collision_detection#AABB_vs._AABB
        //  - (archive)  https://web.archive.org/web/20170325233444/https://developer.mozilla.org/en-US/docs/Games/Techniques/3D_collision_detection

        return (a.minX() <= b.maxX() and a.maxX() >= b.minX() and
                a.minY() <= b.maxY() and a.maxY() >= b.minY() and
                a.minZ() <= b.maxZ() and a.maxZ() >= b.minZ());
    }


    /**
     * @brief Helper function to calculate the distance between two bounding boxes a and b
     * @param a First bounding box
     * @param b Second bounding box
     * @return Distance from a to b (or b to a) in the same units as a and b
     */
    float distanceBetween(const AxisAlignedBoundingBox& a, const AxisAlignedBoundingBox& b)
    {
        bool old = false;
        if (old)
        {
            // This function is equivalent to delta in the paper.

            float cax = a.maxX() - a.minX();
            float cay = a.maxY() - a.minY();
            float caz = a.maxZ() - a.minZ();
            float cbx = b.maxX() - b.minX();
            float cby = b.maxY() - b.minY();
            float cbz = b.maxZ() - b.minZ();

            // Before C++17:
            // const float radicand = std::pow(cax - cbx, 2) + std::pow(cay - cby, 2) + std::pow(caz - cbz, 2);
            // const float distance = std::sqrt(radicand);
            // With C++17:
            const float distance = std::hypot(cax - cbx, cay - cby, caz - cbz);

            return distance;
        }
        return a.centralDistance(b);
    }
}


SpatialGraph semrel::evaluate_relations(const ShapeMap& objects, const ShapeMap& pastObjects, const float distanceEqualityThreshold)
{
    SpatialGraph graph(objects);

    // Compute AABBs and make completely connected.
    for (auto u : graph.vertices())
    {
        u.attrib().aabb = objects.at(u.objectID())->getAABB();
        u.attrib().pastAABB = pastObjects.at(u.objectID())->getAABB();
        for (auto v : graph.vertices())
        {
            if (u != v)
            {
                graph.addEdge(u, v);
            }
        }
    }
    // objects.size(), std::vector<relations>(objects.size())};

    semrel::evaluate_contact_relations(graph);
    semrel::evaluate_static_relations(graph, objects);
    semrel::evaluate_dynamic_relations(graph, distanceEqualityThreshold);

    return graph;
}


void semrel::evaluate_contact_relations(SpatialGraph& graph)
{
    for (auto edge : graph.edges())
    {
        if (::isColliding(edge.source().attrib().aabb, edge.target().attrib().aabb))
        {
            edge.attrib().rels.contact(true);
        }
    }
}


void semrel::evaluate_static_relations(SpatialGraph& graph, const ShapeMap& objects)
{
    for (auto edge : graph.edges())
    {
        const Shape* source = objects.at(edge.sourceObjectID());
        const Shape* target = objects.at(edge.targetObjectID());
        const AxisAlignedBoundingBox& sourceAABB = edge.source().attrib().aabb;
        const AxisAlignedBoundingBox& targetAABB = edge.target().attrib().aabb;

        auto reverseEdge = graph.edge(edge.target(), edge.source());

        // Left
        if (sourceAABB.maxX() < targetAABB.minX())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is left of " << target->tag();
            edge.attrib().rels.static_left_of(true);
            // =>
            reverseEdge.attrib().rels.static_right_of(true);
        }
        // Right
        else if (sourceAABB.minX() > targetAABB.maxX())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is right of " << target->tag();
            edge.attrib().rels.static_right_of(true);
            // =>
            reverseEdge.attrib().rels.static_left_of(true);
        }

        // Below
        if (sourceAABB.maxY() < targetAABB.minY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is below of " << target->tag();
            edge.attrib().rels.static_below(true);
            // =>
            reverseEdge.attrib().rels.static_above(true);
        }
        // Above
        else if (sourceAABB.minY() > targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is above of " << target->tag();
            edge.attrib().rels.static_above(true);
            // =>
            reverseEdge.attrib().rels.static_below(true);
        }

        // Behind
        if (sourceAABB.maxZ() < targetAABB.minZ())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is behind of " << target->tag();
            edge.attrib().rels.static_behind_of(true);
            // =>
            reverseEdge.attrib().rels.static_in_front_of(true);
        }
        // In front
        else if (sourceAABB.minZ() > targetAABB.maxZ())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is in front of " << target->tag();
            edge.attrib().rels.static_in_front_of(true);
            // =>
            reverseEdge.attrib().rels.static_behind_of(true);
        }

        // Inside
        if (targetAABB.minX() < sourceAABB.minX() and sourceAABB.maxX() < targetAABB.maxX() and targetAABB.minZ() > sourceAABB.minZ()
            and sourceAABB.maxZ() > targetAABB.maxZ() and targetAABB.minY() < sourceAABB.maxY() and sourceAABB.maxY() <= targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " is inside of " << target->tag();
            edge.attrib().rels.static_inside(true);
            // =>
            reverseEdge.attrib().rels.static_surround(true);
        }
        // Surround
        else if (targetAABB.minX() > sourceAABB.minX() and sourceAABB.maxX() > targetAABB.maxX() and targetAABB.minZ() < sourceAABB.minZ()
             and sourceAABB.maxZ() < targetAABB.maxZ() and targetAABB.minY() > sourceAABB.maxY() and sourceAABB.maxY() >= targetAABB.maxY())
        {
            SR_LOG_VERBOSE << "Found SSR: " << source->tag() << " surrounds " << target->tag();
            edge.attrib().rels.static_surround(true);
            // =>
            reverseEdge.attrib().rels.static_inside(true);
        }
    }
}


void semrel::evaluate_dynamic_relations(SpatialGraph& graph, const float distanceEqualityThreshold)
{
    for (auto edge : graph.edges())
    {
        const AxisAlignedBoundingBox& sourceAABB = edge.source().attrib().aabb;
        const AxisAlignedBoundingBox& targetAABB = edge.target().attrib().aabb;
        const AxisAlignedBoundingBox& sourcePastAABB = edge.source().attrib().pastAABB;
        const AxisAlignedBoundingBox& targetPastAABB = edge.target().attrib().pastAABB;

        auto reverseEdge = graph.edge(edge.target(), edge.source());

        const float delta_ab = ::distanceBetween(sourceAABB, targetAABB);
        const float delta_ab_past = ::distanceBetween(sourcePastAABB, targetPastAABB);

        // If the bounding boxes are colliding now and also did so earlier
        const bool p1 = ::isColliding(sourceAABB, targetAABB)
            and ::isColliding(sourcePastAABB, targetPastAABB);
        // If the bounding boxes are not colliding now and also did not so earlier
        const bool p2 = not ::isColliding(sourceAABB, targetAABB)
            and not ::isColliding(sourcePastAABB, targetPastAABB);

        // If objects are in contact and were in contact earlier
        if (p1)
        {
            // Instead of checking if the centers of the objects are the very same point (as suggested in the
            // paper), we also compute delta and check for the distance to be below the distance eq. threshold zeta
            const bool p3 = ::distanceBetween(sourceAABB, sourcePastAABB) < (distanceEqualityThreshold / 2);
            const bool p4 = ::distanceBetween(targetAABB, targetPastAABB) < (distanceEqualityThreshold / 2);

            // If both objects moved
            if (p3 and p4)
            {
                edge.attrib().rels.dynamic_moving_together(true);
                reverseEdge.attrib().rels.dynamic_moving_together(true);
            }
            // If no object moved
            else if (!p3 and !p4)
            {
                edge.attrib().rels.dynamic_halting_together(true);
                reverseEdge.attrib().rels.dynamic_halting_together(true);
            }
            // If exactly one object moved
            else if (p3 xor p4)
            {
                edge.attrib().rels.dynamic_fixed_moving_together(true);
                reverseEdge.attrib().rels.dynamic_fixed_moving_together(true);
            }
        }
        // If objects were not in contact and were not in contact earlier
        else if (p2)
        {
            // If the distance now is (considerably) smaller than previously. Note: Added minus to the distance
            // equality threshold (zeta), which is not in the paper, but doesn't make sense otherwise
            if (delta_ab - delta_ab_past < -distanceEqualityThreshold)
            {
                edge.attrib().rels.dynamic_getting_close(true);
                reverseEdge.attrib().rels.dynamic_getting_close(true);
            }
            // If the distance now is (considerably) greater than previously
            else if (delta_ab - delta_ab_past > distanceEqualityThreshold)
            {
                edge.attrib().rels.dynamic_moving_apart(true);
                reverseEdge.attrib().rels.dynamic_moving_apart(true);
            }
            // This case is basically: | delta_ab - delta_ab_past | < zeta
            // In words: The distance between the objects now and then has not considerably changed
            else
            {
                edge.attrib().rels.dynamic_stable(true);
                reverseEdge.attrib().rels.dynamic_stable(true);
            }

        }
    }
}
