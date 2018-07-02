#include "GeometricReasoning.h"

#include "SupportAnalysis.h"

#include <SemanticObjectRelations/Hooks/Log.h>

namespace semrel
{

GeometricReasoning::GeometricReasoning(float verticalSeparatingPlaneAssumeSupport) :
    vertSepPlaneAssumeSupport(verticalSeparatingPlaneAssumeSupport)
{
}

SupportGraph GeometricReasoning::performGeometricReasoning(const ShapeList &objects) const
{
    SR_LOG_VERBOSE << "Computing contacts";
    ContactGraph contactGraph = contactDetection.computeContacts(objects);

    SR_LOG_VERBOSE << "Building Act Graph";
    SupportGraph actGraph = buildActGraph(contactGraph, objects);

    SR_LOG_VERBOSE << "Act Graph: " << actGraph;
    
    return actGraph;
}


SupportGraph GeometricReasoning::buildActGraph(const ContactGraph& cg,
                                               const ShapeList &objects) const
{
    SR_LOG_DEBUG << "Making support graph for objects " << objects
                 << " (" << objects.size() << " vertices)";

    SupportGraph act(objects);

    // for each edge in cg, add an act edge

    SR_LOG_DEBUG << "Examining contacts ...";

    for (auto edge : cg.edges())
    {
        // get objects
        const Shape& objA = cg.sourceObject(edge);
        const Shape& objB = cg.targetObject(edge);

        ContactPointList contactPoints = cg.attrib(edge).contactPoints;

        // find corresponding vertices in act graph
        SupportGraph::VertexDescriptor actVertexA = act.vertex(objA.getID());
        SupportGraph::VertexDescriptor actVertexB = act.vertex(objB.getID());
        
        SupportGraph::VertexDescriptor vertexActing = 0;
        SupportGraph::VertexDescriptor vertexActed = 0;
        bool verticalSepPlane = false;

        // decide act relation
        ActReasoning::Result actResult = actReasoning.decideAct(objA, objB, contactPoints);

        switch (actResult)
        {
        case ActReasoning::A_ACTS:
            SR_LOG_DEBUG << objA.tag() << " acts on " << objB.tag();
            vertexActing = actVertexA;
            vertexActed = actVertexB;
            break;
        case ActReasoning::B_ACTS:
            SR_LOG_DEBUG << objB.tag() << " acts on " << objA.tag();
            vertexActing = actVertexB;
            vertexActed = actVertexA;
            break;
        case ActReasoning::VERT_SEP_PLANE:
            SR_LOG_DEBUG << "Vertical separating plane between " << objA.tag()
                         << " and " << objB.tag();
            verticalSepPlane = true;
            break;
        default:
            throw std::logic_error("Unknown value of enum ActReasoning::Result");
            break;
        }

        // add edge(s) to act graph

        SupportGraph::EdgeDescriptor newEdge;
        if (!verticalSepPlane)
        {
            newEdge = act.addEdge(vertexActing, vertexActed);
            act.attrib(newEdge).verticalSeparatingPlane = false;
        }
        else if (vertSepPlaneAssumeSupport)
        {
            // A -> B
            newEdge = act.addEdge(actVertexA, actVertexB);
            act.attrib(newEdge).verticalSeparatingPlane = true;
            
            // B -> A
            newEdge = act.addEdge(actVertexB, actVertexA);
            act.attrib(newEdge).verticalSeparatingPlane = true;
        }
    }

    SupportAnalysis::visu().drawActGraph(act, objects);

    return act;
}

void GeometricReasoning::setVertSepPlaneAssumeSupport(bool assumeSupport)
{
    this->vertSepPlaneAssumeSupport = assumeSupport;
}

void GeometricReasoning::setContactMargin(float margin)
{
    contactDetection.setMargin(margin);
}

void GeometricReasoning::setGravityVector(const Eigen::Vector3f& gravity)
{
    actReasoning.setGravityVector(gravity);
}

void GeometricReasoning::setVertSepPlaneAngleMax(float angleMax)
{
    actReasoning.setVertSepPlaneAngleMax(angleMax);
}

}

