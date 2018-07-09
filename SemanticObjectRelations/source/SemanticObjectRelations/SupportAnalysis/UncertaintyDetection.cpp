#include "UncertaintyDetection.h"

#include "SupportAnalysis.h"
#include "SupportPolygon.h"

#include <boost/geometry/algorithms/area.hpp>

namespace semrel
{

namespace bg = boost::geometry;

UncertaintyDetection::UncertaintyDetection(const Eigen::Vector3f& gravity, float supportAreaRatioMin)
    : gravityDirection(gravity), supportAreaRatioMin(supportAreaRatioMin)
{
}

SupportGraph UncertaintyDetection::performUncertaintyDetection(
        const SupportGraph& supportGraph) const
{
    SupportGraph resultGraph = supportGraph;
    
    // TODO: floor handling
    
    for (auto vertex : resultGraph.vertices())
    {
        computeSupportAreaRatio(vertex);
    }
    
    // for each unsafe object, add edges from all objects the unsafe object is supporting
    for (SupportGraph::Vertex v : resultGraph.vertices())
    {
        if (!v.attrib().ud.safe)
        {
            // add edges from all supported objects, i.e. targets of outgoing edges
            for (SupportGraph::Edge e : v.outEdges())
            {
                SupportGraph::Vertex supported = e.target();
                SupportGraph::Edge newEdge = resultGraph.addEdge(supported, v);
                newEdge.attrib().fromUncertaintyDetection = true;
            }
        }
    }
    return resultGraph;
}


void UncertaintyDetection::computeSupportAreaRatio(SupportGraph::Vertex vertex) const
{
    SupportPolygon supportPolygon(gravityDirection);

    supportPolygon.setObjectsFromSupportGraph(vertex);
    supportPolygon.compute();
    
    Polygon2D objectProjection = supportPolygon.getSupportedObjectProjection();
    Polygon2D objectSupportPolygon = supportPolygon.getSupportPolygon();
    MultiPolygon2D supportingPolygons = supportPolygon.getSupportingPolygons();
    
    SupportAnalysis::visu().drawProjectionPolygons(
                objectProjection, supportingPolygons, objectSupportPolygon,
                supportPolygon.getBasis().first, supportPolygon.getBasis().second);
    
    
    // compute supported area ratio
    
    float supportedArea = bg::area(objectSupportPolygon);
    float objectArea = bg::area(objectProjection);
    
    float ratio = supportedArea / objectArea;
    bool safe = (ratio >= supportAreaRatioMin);
    
    if (floorAware && vertex.object().getID() == floorID)
    {
        // floor is always safe
        safe = true;
    }
    
    // write into graph
    vertex.attrib().ud.enabled = true;
    vertex.attrib().ud.supportAreaRatio = ratio;
    vertex.attrib().ud.safe = safe;
}


void UncertaintyDetection::setGravityVector(const Eigen::Vector3f& gravity)
{
    this->gravityDirection = gravity;
}

void UncertaintyDetection::setSupportAreaRatioMin(float supportAreaRatioMin)
{
    this->supportAreaRatioMin = supportAreaRatioMin;
}

void UncertaintyDetection::setFloorID(ShapeID floorID)
{
    this->floorAware = true;
    this->floorID = floorID;
}

void UncertaintyDetection::setFloorAgnostic()
{
    this->floorAware = false;
}

SupportGraph::VertexDescriptor UncertaintyDetection::findFloor(const SupportGraph& supportGraph)
{
    // attempt to find root of graph (i.e. vertex without ingoing edges)
    // if there is no root, or more than one roots, select the biggest box

    std::vector<SupportGraph::ConstVertex> roots;
    for (SupportGraph::ConstVertex v : supportGraph.vertices())
    {
        if (v.inDegree() == 0)
        {
            roots.push_back(v);
        }
    }

    if (roots.size() == 1)
    {
        return roots[0].descriptor;
    }

    auto findBiggestBox = [&supportGraph](const std::vector<SupportGraph::ConstVertex>& vertices)
    {
        bool found = false;
        SupportGraph::ConstVertex maxVertex;
        float maxSize = 0;
        for (SupportGraph::ConstVertex root : vertices)
        {
            const Shape& shape = root.object();
            if (const Box* box = dynamic_cast<const Box*>(&shape))
            {
                float size = box->getExtents().maxCoeff();
                if (size > maxSize)
                {
                    maxVertex = root;
                    maxSize = size;
                    found = true;
                }
            }
        }
        if (found)
        {
            return maxVertex;
        }
        else
        {
            throw NoFloorFound(supportGraph);
        }
    };

    
    if (roots.size() == 0)
    {
        // fill roots with all object IDs
        for (SupportGraph::ConstVertex v : supportGraph.vertices())
        {
            roots.push_back(v);
        }
    }
    
    // TODO: Return the Vertex, not just the descriptor
    return findBiggestBox(roots).descriptor; // throws if no box present
}

NoFloorFound::NoFloorFound(const SupportGraph& supportGraph) 
{
    std::stringstream ss;
    ss << "No floor object could be found.\n";
    ss << "ShapeList objects:\n";
    for (auto vertex : supportGraph.vertices())
    {
        ss << "|  " << vertex.object().str() << "\n";
    }
    ss << supportGraph.str();
    message = ss.str();
}

const char* NoFloorFound::what() const throw()
{
    return message.c_str();
}

}

