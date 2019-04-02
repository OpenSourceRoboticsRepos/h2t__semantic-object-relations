#pragma once

#include <functional>

#include "attributes.h"


namespace semrel { namespace graphviz
{
    
    /// Vertex format. Returns vertex attributes from a vertex.
    template <class RelationGraphT>
    using VertexFormat = typename std::function<Attributes(typename RelationGraphT::ConstVertex)>;
    
    /// Edge format. Returns vertex attributes from an edge.
    template <class RelationGraphT>
    using EdgeFormat = typename std::function<Attributes(typename RelationGraphT::ConstEdge)>;

    /// Graph format. Returns graph and global vertex/edge attributes from a graph.
    template <class RelationGraphT>
    using GraphFormat = typename std::function<GraphAttributes(const RelationGraphT& graph)>;


}}
