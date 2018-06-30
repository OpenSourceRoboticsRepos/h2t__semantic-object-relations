#include "ContactDetection.h"

#include <SemanticObjectRelations/Hooks/Log.h>

namespace semrel
{

ContactDetectionVisualizerInterfacePtr ContactDetection::visualizer(
        new ContactDetectionVisualizerInterface());

void ContactDetection::setVisualizer(ContactDetectionVisualizerInterfacePtr&& visualizer)
{
    ContactDetection::visualizer = std::move(visualizer);
}

ContactDetectionVisualizerInterface& ContactDetection::visu()
{
    return *visualizer;
}

ContactDetection::ContactDetection(float margin) : margin(margin)
{
}

ContactGraph ContactDetection::computeContacts(const ShapeSet& objects)
{
    visu().clearLayer();
    SR_LOG_INFO << "Finding contacts of " << objects;

    SR_LOG_VERBOSE << "Preparing world and rigid bodies";
    world.reset();
    rigidBodies.clear();

    buildRigidBodies(objects);

    SR_LOG_VERBOSE << "Running contact tests...";
    ContactPointList contactPoints = runContactTests(objects);
    visu().drawContactPoints(contactPoints);

    SR_LOG_VERBOSE << "Building contact graph ...";
    ContactGraph graph = buildContactGraph(contactPoints, objects);

    SR_LOG_VERBOSE << "Contact graph: " << graph.str();
    
    world.clear();
    rigidBodies.clear(); // free all rigid bodies
    return graph;
}


void ContactDetection::buildRigidBodies(const ShapeSet& objects)
{
    rigidBodies.reserve(objects.size());
    
    for (const ShapePtr& object : objects)
    {
        SR_LOG_VERBOSE << "... " << object->str();

        BulletRigidBody rigidBody(object, margin);
        rigidBodies.push_back(rigidBody);
        visu().drawShapeMargin(object, margin);
    }
}

Eigen::Vector3f bullet2Eigen(const btVector3& v)
{
    return Eigen::Vector3f(v.x(), v.y(), v.z());
}

struct ContactTestCallback : public btCollisionWorld::ContactResultCallback
{
public:

    ContactTestCallback(ContactPointList& contactList) :
        btCollisionWorld::ContactResultCallback(), contactList(contactList)
    { }


    ShapeID idA {-1};
    ShapeID idB {-1};
    ContactPointList& contactList;

    void setObjects(ShapeID idA, ShapeID idB)
    {
        this->idA = idA;
        this->idB = idB;
    }

    virtual btScalar addSingleResult(
            btManifoldPoint& pt,
            const btCollisionObjectWrapper*, int, int,
            const btCollisionObjectWrapper*, int, int) override
    {
        SR_LOG_DEBUG << "+-- Contact Test Callback (" << idA << "--" << idB << ") --";

        if (pt.getDistance() <= 0)
        {
            SR_LOG_DEBUG << "| Contact:";

            const btVector3& posA = pt.getPositionWorldOnA();
            const btVector3& posB = pt.getPositionWorldOnB();
            const btVector3& normalB = pt.m_normalWorldOnB;
            
            Eigen::Vector3f pos = 0.5 * (bullet2Eigen(posA) + bullet2Eigen(posB));
            SR_LOG_DEBUG << "| position: " << pos(0) << " " << pos(1) << " " << pos(2);
            SR_LOG_DEBUG << "| (posA:    " << posA.x() << " " << posA.y() << " " << posA.z() << ")";
            SR_LOG_DEBUG << "| (posB:    " << posB.x() << " " << posB.y() << " " << posB.z() << ")";
            SR_LOG_DEBUG << "| normalB:  " << normalB.x() << " " << normalB.y() << " " << normalB.z();

            ContactPoint cp(idA, idB, pos, bullet2Eigen(normalB));
            SR_LOG_DEBUG << "| => Adding " << cp;
            contactList.push_back(cp);
        }
        else
        {
            SR_LOG_DEBUG << "| No contact";
        }
        return 0;
    }
};


ContactPointList ContactDetection::runContactTests(const ShapeSet& objects)
{
    ContactPointList contactList;
    ContactTestCallback callback(contactList);

    // run mutual contact tests
    for (std::size_t i = 0; i < rigidBodies.size(); ++i)
    {
        for (std::size_t j = i+1; j < rigidBodies.size(); ++j)
        {
            BulletRigidBody& bodyA = rigidBodies[j];
            BulletRigidBody& bodyB = rigidBodies[i];

            SR_LOG_DEBUG << "=== TESTING (A) " << objects.findID(bodyA.getID())->tag()
                         << " <-> " << objects.findID(bodyB.getID())->tag() << " (B) ===";
            callback.setObjects(bodyA.getID(), bodyB.getID());
            world->contactPairTest(bodyA.get(), bodyB.get(), callback);
        }
    }
    
    SR_LOG_DEBUG << "== Contact list: ==";
    for (auto cp : contactList)
    {
        SR_LOG_DEBUG << "| " << cp;
    }

    return contactList;
}

ContactGraph ContactDetection::buildContactGraph(
        ContactPointList& contactPoints,
        const ShapeSet& objects)
{
    SR_LOG_DEBUG << "Making graph for objects " << objects << " (" << objects.size() << " vertices)";
    ContactGraph graph(objects);

    SR_LOG_DEBUG << "Initial " << graph;

    SR_LOG_DEBUG << "=== Adding edges... ===";

    for (ContactPoint& cp : contactPoints)
    {
        SR_LOG_DEBUG << "+-- " << cp;

        ContactGraph::Vertex vertexA = graph.vertex(cp.getIdA());
        ContactGraph::Vertex vertexB = graph.vertex(cp.getIdB());
        
        ShapePtr objA = graph.object(vertexA);
        ShapePtr objB = graph.object(vertexB);

        ContactGraph::Edge edge;

        if (!graph.hasEdge(vertexA, vertexB)) // if edge does not exist
        {
            SR_LOG_DEBUG << "| Adding edge (" << objA->tag() << ", " << objB->tag() << ")";
            edge = graph.addEdge(vertexA, vertexB);
        }
        else
        {
            edge = graph.edge(vertexA, vertexB);
        }

        graph[edge].contactPoints.push_back(cp);

        SR_LOG_DEBUG << "| Edge now contains " << graph[edge].contactPoints.size() << " contact points";
    }

    SR_LOG_DEBUG << graph;

    return graph;
}


void ContactDetection::setMargin(float value)
{
    margin = value;
}

}

