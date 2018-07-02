#include "UncertaintyDetection.h"

#include "SupportAnalysis.h"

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
    
    
    
    for (auto vertex : supportGraph.vertices())
    {
        computeSupportAreaRatio(vertex, resultGraph);
    }
    
    // for each unsafe object, add edges from all objects the unsafe object is supporting
    for (SupportGraph::VertexDescriptor v : resultGraph.vertices())
    {
        if (!resultGraph.attrib(v).safe)
        {
            // add edges from all supported objects, i.e. targets of outgoing edges
            for (SupportGraph::EdgeDescriptor e : resultGraph.outEdges(v))
            {
                SupportGraph::VertexDescriptor supported = resultGraph.target(e);
                SupportGraph::EdgeDescriptor newEdge = resultGraph.addEdge(supported, v);
                resultGraph.attrib(newEdge).fromUncertaintyDetection = true;
            }
        }
    }
    return resultGraph;
}


void UncertaintyDetection::computeSupportAreaRatio(
        SupportGraph::VertexDescriptor vertex, SupportGraph& supportGraph) const
{
    SupportPolygon supportPolygon(gravityDirection);

    supportPolygon.setObjectsFromSupportGraph(vertex, supportGraph);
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
    
    // write into graph
    supportGraph.attrib(vertex).supportAreaRatio = ratio;
    supportGraph.attrib(vertex).safe = (ratio >= supportAreaRatioMin);
}


void UncertaintyDetection::setGravityVector(const Eigen::Vector3f& gravity)
{
    this->gravityDirection = gravity;
}

void UncertaintyDetection::setSupportAreaRatioMin(float supportAreaRatioMin)
{
    this->supportAreaRatioMin = supportAreaRatioMin;
}

void UncertaintyDetection::setFloorID(std::size_t floorID)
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

    std::vector<SupportGraph::VertexDescriptor> roots;
    for (SupportGraph::VertexDescriptor v : supportGraph.vertices())
    {
        if (supportGraph.inDregree(v) == 0)
        {
            roots.push_back(v);
        }
    }

    if (roots.size() == 1)
    {
        return roots[0];
    }

    auto findBiggestBox = [&supportGraph](const std::vector<SupportGraph::VertexDescriptor>& vertices)
    {
        bool found = false;
        SupportGraph::VertexDescriptor maxVertex = 0;
        float maxSize = 0;
        for (SupportGraph::VertexDescriptor root : vertices)
        {
            const Shape& shape = supportGraph.object(root);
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
        for (SupportGraph::VertexDescriptor v : supportGraph.vertices())
        {
            roots.push_back(v);
        }
    }
    
    return findBiggestBox(roots); // throws if no box present
}

NoFloorFound::NoFloorFound(const SupportGraph& supportGraph) 
{
    std::stringstream ss;
    ss << "No floor object could be found.\n";
    ss << "ShapeList objects:\n";
    for (auto vertex : supportGraph.vertices())
    {
        ss << "|  " << supportGraph.attrib(vertex).object->str() << "\n";
    }
    ss << supportGraph.str();
    message = ss.str();
}

const char* NoFloorFound::what() const throw()
{
    return message.c_str();
}

}

