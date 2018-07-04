#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include <boost/graph/adjacency_list.hpp>
#include <boost/iterator/transform_iterator.hpp>

#include <functional>

namespace semrel
{
namespace detail
{

/**
 * @brief The DescriptorTo function object transform a boost graph descriptor into a proxy.
 *
 * We use this function object to transform e.g. VertexDescriptor to Vertex and
 * EdgeDescriptor to Edge. The descriptor transparently handles the constness of
 * the given proxy.
 */
template <typename ProxyT>
struct DescriptorTo : std::unary_function<typename ProxyT::Descriptor, ProxyT>
{
    typedef typename ProxyT::Graph Graph;

    DescriptorTo(Graph* graph)
        : graph(graph)
    { }

    ProxyT operator ()(typename ProxyT::Descriptor descriptor) const
    {
        return ProxyT(graph, descriptor);
    }

    Graph* graph;
};

/**
 * @brief The Range class applies a transform to another range.
 *
 * We use this class to transform descriptor iterator ranges to
 * ranges over proxy objects like Vertex and Edge.
 */
template <class Iter, class Transform>
class Range
{
    typedef boost::transform_iterator<Transform, Iter> TransformedIter;

public:
    /// Construct from begin and end iterators.
    Range(typename Transform::Graph* graph, Iter begin, Iter end)
        : begin_(begin, Transform(graph)), end_(end, Transform(graph))
    {}
    /// Construct from std::pair of begin and end iterators.
    Range(typename Transform::Graph* graph, std::pair<Iter, Iter> beginEnd)
        : Range(graph, beginEnd.first, beginEnd.second)
    {}

    TransformedIter begin() { return begin_; }
    TransformedIter end() { return end_; }

private:
    TransformedIter begin_;
    TransformedIter end_;
};

}

template <typename RelationGraph>
struct ConstVertexT;

template <typename RelationGraph>
struct VertexT;

template <typename RelationGraph>
struct ConstEdgeT
{
    using Graph = const RelationGraph;
    using Descriptor = typename Graph::EdgeDescriptor;

    explicit ConstEdgeT(Graph* graph = nullptr, Descriptor descriptor = Descriptor())
        : descriptor(descriptor), graph(const_cast<RelationGraph*>(graph))
    { }

    typename Graph::VertexDescriptor sourceDescriptor() const { return boost::source(descriptor, *graph); }
    typename Graph::VertexDescriptor targetDescriptor() const { return boost::target(descriptor, *graph); }

    ConstVertexT<RelationGraph> source() const;
    ConstVertexT<RelationGraph> target() const;

    typename Graph::EdgeAttrib const& attrib() const { return (*this->graph)[this->descriptor]; };

    Descriptor descriptor;

protected:
    RelationGraph* graph;
};

template <typename RelationGraph>
struct EdgeT : ConstEdgeT<RelationGraph>
{
    using Graph = RelationGraph;
    using Descriptor = typename ConstEdgeT<RelationGraph>::Descriptor;

    explicit EdgeT(Graph* graph = nullptr, Descriptor descriptor = Descriptor())
        : ConstEdgeT<RelationGraph>(graph, descriptor)
    { }

    VertexT<RelationGraph> source() const;
    VertexT<RelationGraph> target() const;

    typename RelationGraph::EdgeAttrib& attrib() const { return (*this->graph)[this->descriptor]; };
};

template <typename RelationGraph>
struct ConstVertexT
{
    using Graph = const RelationGraph;
    using Descriptor = typename Graph::VertexDescriptor;
    using ConstInEdgeRange = detail::Range<typename Graph::Traits::in_edge_iterator, detail::DescriptorTo<ConstEdgeT<RelationGraph>>>;
    using ConstOutEdgeRange = detail::Range<typename Graph::Traits::out_edge_iterator, detail::DescriptorTo<ConstEdgeT<RelationGraph>>>;

    explicit ConstVertexT(Graph* graph = nullptr, Descriptor descriptor = Descriptor())
        : descriptor(descriptor), graph(const_cast<RelationGraph*>(graph))
    { }


    const typename Graph::VertexAttrib& attrib() const { return (*graph)[descriptor]; }
    const Shape& object() const { return *attrib().object; }

    ConstInEdgeRange inEdges() const { return ConstInEdgeRange(graph, boost::in_edges(descriptor, *graph)); }
    ConstOutEdgeRange outEdges() const { return ConstOutEdgeRange(graph, boost::out_edges(descriptor, *graph)); }

    std::size_t inDegree() const { return boost::in_degree(descriptor, *graph); }
    std::size_t outDegree() const { return boost::out_degree(descriptor, *graph); }

    Descriptor descriptor;

protected:
    RelationGraph* graph;
};

template <typename RelationGraph>
struct VertexT : public ConstVertexT<RelationGraph>
{
    using Graph = RelationGraph;
    using Descriptor = typename ConstVertexT<RelationGraph>::Descriptor;
    using InEdgeRange = detail::Range<typename Graph::Traits::in_edge_iterator, detail::DescriptorTo<EdgeT<RelationGraph>>>;
    using OutEdgeRange = detail::Range<typename Graph::Traits::out_edge_iterator, detail::DescriptorTo<EdgeT<RelationGraph>>>;

    explicit VertexT(Graph* graph = nullptr, Descriptor descriptor = Descriptor())
        : ConstVertexT<RelationGraph>(graph, descriptor)
    { }

    typename Graph::VertexAttrib& attrib() const { return (*this->graph)[this->descriptor]; }
    Shape& object() const { return *attrib().object; }

    InEdgeRange inEdges() const { return InEdgeRange(this->graph, boost::in_edges(this->descriptor, *this->graph)); }
    OutEdgeRange outEdges() const { return OutEdgeRange(this->graph, boost::out_edges(this->descriptor, *this->graph)); }
};

// These methods cannot be implemented inline because of
// a cyclic dependency between Vertex and Edge

template <typename RelationGraph>
ConstVertexT<RelationGraph> ConstEdgeT<RelationGraph>::source() const
{
    return this->graph->vertex(this->sourceDescriptor());
}

template <typename RelationGraph>
ConstVertexT<RelationGraph> ConstEdgeT<RelationGraph>::target() const
{
    return this->graph->vertex(this->targetDescriptor());
}

template <typename RelationGraph>
VertexT<RelationGraph> EdgeT<RelationGraph>::source() const
{
    return this->graph->vertex(this->sourceDescriptor());
}

template <typename RelationGraph>
VertexT<RelationGraph> EdgeT<RelationGraph>::target() const
{
    return this->graph->vertex(this->targetDescriptor());
}

}
