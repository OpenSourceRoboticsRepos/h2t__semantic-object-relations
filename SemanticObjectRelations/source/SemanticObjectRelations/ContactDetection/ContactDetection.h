#pragma once

#include <SemanticObjectRelations/ContactDetection/BulletWorld.h>
#include <SemanticObjectRelations/ContactDetection/BulletRigidBody.h>
#include <SemanticObjectRelations/ContactDetection/ContactPoint.h>
#include <SemanticObjectRelations/ContactDetection/ContactGraph.h>
#include <SemanticObjectRelations/ContactDetection/VisualizerInterface.h>

#include <SemanticObjectRelations/Shapes/Shape.h>

namespace semrel
{

/**
 * @brief Contact detection allows to compute the contact points and
 * normals between a number of Shape objects. It makes use of the Bullet
 * physics library.
 *
 * An optional contact margin can be used to increase the size of the
 * objects for contact detection. This is good to cope with pose and size
 * inaccuracies in the objects.
 *
 * @param Contact margin:
 *      The distance by which objects are enlarged for contact computation.
 */
class ContactDetection
{
public:

    /// Set the visualizer for ContactDetection.
    static void setVisualizer(ContactDetectionVisualizerInterfacePtr&& visualizer);
    /// Get the visualizer for ContactDetection.
    static ContactDetectionVisualizerInterface& visu();


public:

    /// Initialization constructor.
    ContactDetection(float margin = 0.0);


    /// Compute the contacts between the given objects.
    ContactGraph computeContacts(const ShapeList& objects) const;


    /// Set the contact margin.
    void setMargin(float value);


private:

    /// The visualizer.
    static ContactDetectionVisualizerInterfacePtr visualizer;


    /// Fill the rigid body container.
    std::vector<BulletRigidBody> buildRigidBodies(const ShapeList& objects) const;

    /// Run the mututal contact tests
    ContactPointList runContactTests(std::vector<BulletRigidBody> &rigidBodies, BulletWorld& world) const;

    /// Construct the contact graph from the contact points.
    ContactGraph buildContactGraph(ContactPointList& contactPoints, const ShapeList& objects) const;


    /// Distance by which objects are enlarged for contact computation.
    float margin = 0.0;
};

}


