#include "ContactGraph.h"


using namespace semrel;


std::string ContactGraph::name() const
{
    return "ContactGraph";
}

std::string ContactGraph::strEdge(RelationGraph::Edge e) const
{
    std::stringstream ss;
    ss << RelationGraph::strEdge(e) << ": " << attrib(e).contactPoints.size() 
       << " contact points";
    return ss.str();
}

