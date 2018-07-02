#include "SupportGraph.h"

namespace semrel
{

std::string SupportGraph::name() const
{
    return "SupportGraph";
}

std::string SupportGraph::strVertex(RelationGraph::VertexDescriptor v) const
{
    SupportVertex sv = attrib(v);
    std::string safety[2] = { "safe", "unsafe" };
    std::stringstream ss;
    ss << RelationGraph::strVertex(v)
       << ", suppAreaRatio=" << sv.supportAreaRatio
       << " (" << safety[int(sv.safe)] << ")";
    return ss.str();
}

std::string SupportGraph::strEdge(RelationGraph::EdgeDescriptor e) const
{
    SupportEdge ev = attrib(e);
    std::stringstream ss;
    ss << RelationGraph::strEdge(e) << ": ";
    if (ev.verticalSeparatingPlane)
        ss << "vertical separating plane, ";
    if (ev.fromUncertaintyDetection)
        ss << "from uncertainty detection, ";
    
    return ss.str();
}

GraphvizWriter<SupportGraph> SupportGraph::getGraphvizWriter()
{
    return GraphvizWriter<SupportGraph>(
                graphvizVertexWriter, graphvizEdgeWriter, graphvizGraphWriter);
}

void SupportGraph::graphvizEdgeWriter(
        std::ostream& os, const SupportGraph& g, const SupportGraph::EdgeDescriptor& e)
{
    const SupportEdge& se = g.attrib(e);
    os << "[ label=\"";
    if (se.verticalSeparatingPlane)
    {
        os << "V\n";
    }
    if (se.fromUncertaintyDetection)
    {
        os << "UD";
    }
    os << "\" ";
    
    if (se.verticalSeparatingPlane)
    {
        os << "color=blue ";
    }
    if (se.fromUncertaintyDetection)
    {
        os << "color=red ";
    }
    
    os << "]";
}

}
