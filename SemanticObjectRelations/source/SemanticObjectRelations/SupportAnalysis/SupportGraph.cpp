#include "SupportGraph.h"

namespace semrel
{

std::string SupportGraph::name() const
{
    return "SupportGraph";
}

std::string SupportGraph::strVertex(ConstVertex v) const
{
    const SupportVertex& sv = v.attrib();
    std::stringstream ss;
    ss << RelationGraph::strVertex(v) << ", [UD: ";
    if (sv.ud.enabled) 
    {
        std::string safety[2] = { "safe", "unsafe" };
        ss << ", suppAreaRatio=" << sv.ud.supportAreaRatio
           << " (" << safety[int(sv.ud.safe)] << ")";
    }
    else
    {
        ss << "disabled";
    }
    ss << " ]";
    return ss.str();
}

std::string SupportGraph::strEdge(ConstEdge e) const
{
    const SupportEdge& se = e.attrib();
    std::stringstream ss;
    ss << RelationGraph::strEdge(e) << ": ";
    if (se.verticalSeparatingPlane)
        ss << "vertical separating plane, ";
    if (se.fromUncertaintyDetection)
        ss << "from uncertainty detection, ";
    
    return ss.str();
}

GraphvizWriter<SupportGraph> SupportGraph::getGraphvizWriter()
{
    return GraphvizWriter<SupportGraph>(
                graphvizVertexWriter, graphvizEdgeWriter, graphvizGraphWriter);
}

void SupportGraph::graphvizEdgeWriter(std::ostream& os, ConstEdge edge)
{
    const SupportEdge& se = edge.attrib();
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
