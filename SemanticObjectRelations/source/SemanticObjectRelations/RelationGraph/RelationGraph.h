#pragma once


#include <SemanticObjectRelations/RelationGraph/GraphvizWriter.h>
#include <SemanticObjectRelations/Shapes/Shape.h>

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/graphviz.hpp>

#include <boost/iterator/transform_iterator.hpp>

#include <cstdio>
#include <functional>


namespace semrel
{

/// No attributes.
struct NoAttrib { };

/// A vertex representing an object (Shape).
struct ShapeVertex
{
    /// The object.
    Shape* object = nullptr;
};


/// Base class for RelationGraph (bidirectional with std::vector as
/// vertex container std::list as edge container).
template <class VertexAttrib, class EdgeAttrib>
using RelationGraphBoost = boost::adjacency_list<boost::listS, boost::vecS, boost::bidirectionalS,
VertexAttrib, EdgeAttrib>;

// boost::listS as vertex container does not work with boost::write_graphviz and
// adds some other complications (may be caused by a bug in our boost version)


/**
 * @brief Representation of a binary relation between objects as a directed graph.
 *
 * This class is based on `boost::adjacency_list`, with wrapper methods
 * for easier access and iteration. Two template parameters can be
 * specified for custom vertex and edge attributes.
 *
 * Vertex attributes must derive from `ShapeVertex` (which is also the
 * default). Therefore, they contain at least one object. Edge attributes
 * can be chosen freely (with no attributes being the default).
 *
 * A RelationGraph can be constructed empty or from a `ShapeSet`.
 *
 * Vertex and edge can be accessed via vertex descriptors (edges), object
 * IDs or objects. Object equality is defined in terms of their IDs:
 * If two objects have the same ID, they are considered equal (types are
 * not checked).
 *
 * @param VertexAttrib Vertex attributes (default: ShapeVertex)
 * @param EdgeAttrib Edge attributes (default: no attributes)
 */
template <class VertexAttrib = ShapeVertex, class EdgeAttrib = NoAttrib>
class RelationGraph : public RelationGraphBoost<VertexAttrib, EdgeAttrib>
{
private:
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

public:

    // TYPE DEFINITIONS

    using Base = RelationGraphBoost<VertexAttrib, EdgeAttrib>;
    using Traits = boost::graph_traits<RelationGraph>; ///< Graph traits.
    using VertexDescriptor = typename Traits::vertex_descriptor; ///< Vertex descriptor.
    using EdgeDescriptor = typename Traits::edge_descriptor; ///< Edge descriptor.
    using VertIter = typename Traits::vertex_iterator; ///< Vertex iterator.
    using EdgeIter = typename Traits::edge_iterator; ///< Edge iterator.
    using InEdgeIter = typename Traits::in_edge_iterator; ///< In edge iterator.
    using OutEdgeIter = typename Traits::out_edge_iterator; ///< Out edge iterator.

    struct ConstVertex;
    struct Vertex;

    struct ConstEdge
    {
        typedef const RelationGraph Graph;
        typedef EdgeDescriptor Descriptor;

        explicit ConstEdge(Graph* graph = nullptr, EdgeDescriptor descriptor = EdgeDescriptor())
            : descriptor(descriptor), graph(const_cast<RelationGraph*>(graph))
        { }

        VertexDescriptor sourceDescriptor() const { return boost::source(descriptor, *graph); }
        VertexDescriptor targetDescriptor() const { return boost::target(descriptor, *graph); }

        ConstVertex source() const;
        ConstVertex target() const;

        EdgeAttrib const& attrib() const { return (*this->graph)[this->descriptor]; };

        EdgeDescriptor descriptor;

    protected:
        RelationGraph* graph;
    };

    struct Edge : ConstEdge
    {
        typedef RelationGraph Graph;

        explicit Edge(Graph* graph = nullptr, EdgeDescriptor descriptor = EdgeDescriptor())
            : ConstEdge(graph, descriptor)
        { }

        Vertex source() const;
        Vertex target() const;

        EdgeAttrib& attrib() const { return (*this->graph)[this->descriptor]; };
    };

    /// Mutable edge range.
    using EdgeRange = Range<EdgeIter, DescriptorTo<Edge>>;
    /// Constant edge range.
    using ConstEdgeRange = Range<EdgeIter, DescriptorTo<ConstEdge>>;
    /// Mutable edge range.
    using InEdgeRange = Range<InEdgeIter, DescriptorTo<Edge>>;
    /// Constant Edge range.
    using ConstInEdgeRange = Range<InEdgeIter, DescriptorTo<ConstEdge>>;
    /// Mutable out edge range.
    using OutEdgeRange = Range<OutEdgeIter, DescriptorTo<Edge>>;
    /// Constant out edge range.
    using ConstOutEdgeRange = Range<OutEdgeIter, DescriptorTo<ConstEdge>>;
    
    struct ConstVertex
    {
        typedef const RelationGraph Graph;
        typedef VertexDescriptor Descriptor;

        explicit ConstVertex(Graph* graph = nullptr, VertexDescriptor descriptor = VertexDescriptor())
            : descriptor(descriptor), graph(const_cast<RelationGraph*>(graph))
        { }


        const VertexAttrib& attrib() const { return (*graph)[descriptor]; }
        const Shape& object() const { return *attrib().object; }

        ConstInEdgeRange inEdges() const { return ConstInEdgeRange(graph, boost::in_edges(descriptor, *graph)); }
        ConstOutEdgeRange outEdges() const { return ConstOutEdgeRange(graph, boost::out_edges(descriptor, *graph)); }

        std::size_t inDegree() const { return boost::in_degree(descriptor, *graph); }
        std::size_t outDegree() const { return boost::out_degree(descriptor, *graph); }
          
        VertexDescriptor descriptor;

    protected:
        RelationGraph* graph;
    };

    struct Vertex : public ConstVertex
    {
        typedef RelationGraph Graph;

        explicit Vertex(Graph* graph = nullptr, VertexDescriptor descriptor = VertexDescriptor())
            : ConstVertex(graph, descriptor)
        { }

        VertexAttrib& attrib() const { return const_cast<VertexAttrib&>(ConstVertex::attrib()); }
        Shape& object() const { return const_cast<Shape&>(ConstVertex::object()); }

        InEdgeRange inEdges() const { return InEdgeRange(this->graph, boost::in_edges(this->descriptor, *this->graph)); }
        OutEdgeRange outEdges() const { return OutEdgeRange(this->graph, boost::out_edges(this->descriptor, *this->graph)); }
    };
    
    /// Mutable vertex range.
    using VertRange = Range<VertIter, DescriptorTo<Vertex>>;
    /// Constant vertex range.
    using ConstVertRange = Range<VertIter, DescriptorTo<ConstVertex>>;

public:

    // CONSTRUCTORS AND METHODS

    /// Constructs an empty graph.
    RelationGraph() = default;

    /// Constructs a graph with the given number of vertices.
    RelationGraph(const ShapeList& objects);

    /**
     * @brief Construct from raw boost graph.
     *
     * It may be necessary to reimplement this constructor in your derived
     * RelationGraph class, as some boost graph functions need to take
     * raw boost objects (deriving deletes some constructors of the raw
     * boost graph type). In that case, use asBoost() to get this graph
     * as raw boost object.
     */
    RelationGraph(RelationGraphBoost<VertexAttrib, EdgeAttrib> boost)
        : Base(boost)
    { }


    /// Construction from number of elements without objects is not permitted.
    RelationGraph(std::size_t num) = delete;


public:

    /// Virtual destructor.
    virtual ~RelationGraph() {}


    /// Return this graph as raw boost graph.
    RelationGraphBoost<VertexAttrib, EdgeAttrib> asBoost() const { return *this; }


    // VERTEX ACCESS

    /// Indicates whether there is a vertex with the given index.
    bool hasVertex(std::size_t index) const { return index < numVertices(); }
    /// Indicates whether there is a vertex with the given object ID.
    bool hasVertex(ShapeID id) const;
    /// Indicates whether there is a vertex with the given object.
    bool hasVertex(const Shape& obj) const { return hasVertex(obj.getID()); }

    /**
     * @brief Returns the vertex descriptor of the vertex with the given index.
     * @throw std::out_of_range if index >= numVertices()
     */
    Vertex vertex(std::size_t index);
    ConstVertex vertex(std::size_t index) const { return const_cast<RelationGraph*>(this)->vertex(index); }
    /**
     * @brief Searches for a vertex whose object has the given ID and returns the vertex.
     * @throw std::out_of_range if no vertex with the given ID was found.
     */
    Vertex vertex(ShapeID id);
    ConstVertex vertex(ShapeID id) const { return const_cast<RelationGraph*>(this)->vertex(id); }
    /**
     * @brief Searches for a vertex whose object has the same ID as
     * the given object and returns the vertex.
     * @throw std::out_of_range if no vertex with the given object's ID was found.
     */
    Vertex vertex(const Shape& object) { return vertex(object.getID()); }
    ConstVertex vertex(const Shape& object) const { return const_cast<RelationGraph*>(this)->vertex(object); }

    // EDGE ACCESS

    /// Indicates whether the graph contains an edge from u to v.
    bool hasEdge(VertexDescriptor u, VertexDescriptor v) const { return boost::edge(u, v, *this).second; }

    bool hasEdge(Vertex u, Vertex v) const { return hasEdge(u.descriptor, v.descriptor); }
    /**
     * @brief Indicates whether the graph contains an edge from vertex(id1) to vertex(id2).
     * @throw std::out_of_range if there is no vertex with id1 or id2.
     */
    bool hasEdge(ShapeID id1, ShapeID id2) const { return hasEdge(vertex(id1), vertex(id2)); }
    /**
     * @brief Indicates whether the graph contains an edge from vertex(obj1) to vertex(obj2).
     * @throw std::out_of_range if there is no vertex with obj1 or obj2.
     */
    bool hasEdge(const Shape& obj1, const Shape& obj2) const { return hasEdge(vertex(obj1), vertex(obj2)); }

    /**
     * @brief Returns the edge from u to v, if that edge exists.
     * @throw std::invalid_argument if there is no edge from u to v.
     */
    EdgeDescriptor edgeDescriptor(VertexDescriptor u, VertexDescriptor v) const;

    ConstEdge edge(Vertex u, Vertex v) const { return ConstEdge(this, edgeDescriptor(u.descriptor, v.descriptor)); }
    Edge edge(Vertex u, Vertex v) { return Edge(this, edgeDescriptor(u.descriptor, v.descriptor)); }

    // ITERATORATION RANGES

    /// Returns the number of vertices in the graph.
    std::size_t numVertices() const { return boost::num_vertices(*this); }
    /// Returns the number of edges in the graph.
    std::size_t numEdges() const { return boost::num_edges(*this); }


    /// Returns a range over all vertices.
    ConstVertRange vertices() const { return ConstVertRange(this, boost::vertices(*this)); }
    VertRange vertices() { return VertRange(this, boost::vertices(*this)); }

    /// Returns a range over all edges (between any vertices).
    ConstEdgeRange edges() const { return ConstEdgeRange(this, boost::edges(*this)); }
    EdgeRange edges() { return EdgeRange(this, boost::edges(*this)); }

    // VERTEX MODIFIERS

    /// Adds a new vertex with the given attributes (attribute object will be the given object).
    VertexDescriptor addVertex(const Shape& obj, const VertexAttrib& attr = VertexAttrib());

    /**
         * @brief Remove the given vertex (and all edges from or to v).
         * This invalidates all vertex and edge descriptors and as well as iterators.
         */
    void removeVertex(VertexDescriptor v);

    void removeVertex(Vertex v) { removeVertex(v.descriptor); }

    // EDGE MODIFIERS
    /**
     * @brief Add an edge from u to v with given attributes. If the edge already exists,
     * nothing is added, no attributes are changed, and the existing edge is returned.
     */
    EdgeDescriptor addEdge(VertexDescriptor u, VertexDescriptor v, const EdgeAttrib& attr = EdgeAttrib());
    /**
     * @brief Add an edge vertex(id1) to vertex(id2) with given attributes. If the edge already
     * exists, nothing is added, no attributes are changed, and the existing edge is returned.
     * @throw std::out_of_range if there is no vertex with id1 or id2.
     */
    Edge addEdge(ShapeID id1, ShapeID id2, const EdgeAttrib& attr = EdgeAttrib()) { return addEdge(vertex(id1), vertex(id2), attr); }
    /**
     * @brief Add an edge vertex(obj1) to vertex(obj2) with given attributes. If the edge already
     * exists, nothing is added, no attributes are changed, and the existing edge is returned.
     * @throw std::out_of_range if there is no vertex with obj1 or obj2.
     */
    Edge addEdge(const Shape& obj1, const Shape& obj2, const EdgeAttrib& attr = EdgeAttrib()) { return addEdge(vertex(obj1), vertex(obj2), attr); }

    Edge addEdge(ConstVertex v1, ConstVertex v2, const EdgeAttrib& attr = EdgeAttrib()) { return Edge(this, addEdge(v1.descriptor, v2.descriptor, attr)); }


    /// Removes the edge e. This invalidates edge iterators.
    void removeEdge(EdgeDescriptor e) { boost::remove_edge(e, *this); }

    void removeEdge(Edge e) { removeEdge(e.descriptor); }

    // STRING OUTPUT

    /// Returns a name of this graph (type) for use by operator<<() and str().
    virtual std::string name() const { return "RelationGraph"; }

    /**
         * @brief Returns a string representation of the given vertex for usage in str().
         * By default, returns "[vertex index] [object tag]".
         */
    virtual std::string strVertex(ConstVertex v) const;
    /**
         * @brief Returns a string representation of the given edge for usage in str().
         * By default, returns "[source object tag] -> [target object tag]".
         */
    virtual std::string strEdge(ConstEdge e) const;
    /**
         * @brief Returns a full string representation of the graph.
         * Vertices and edges are printed using strVertex() and strEdge().
         * Override these methods to customize the output by this method.
         */
    virtual std::string str() const;

    /// Writes a full string representation of the graph to os. @see str()
    template <class VA, class EA>
    friend std::ostream& operator<<(std::ostream& os, const RelationGraph<VA, EA>& graph);


    // OVERLOADS OF OPERATOR[]

    /// Returns the vertex attributes of the given vertex.
    VertexAttrib& operator [](VertexDescriptor v) { return this->Base::operator[](v); }
    const VertexAttrib& operator [](VertexDescriptor v) const { return this->Base::operator[](v); }

    VertexAttrib& operator [](ShapeID id) { return (*this)[vertex(id).descriptor]; }
    const VertexAttrib& operator [](ShapeID id) const { return (*this)[vertex(id).descriptor]; }

    /// Returns the edge attributes of the given edge.
    EdgeAttrib& operator [](EdgeDescriptor e) { return this->Base::operator[](e);  }
    const EdgeAttrib& operator [](EdgeDescriptor e) const { return this->Base::operator[](e);  }

    // operator[] can only take one argument => no operator for vertex-vertex

    static GraphvizWriter<RelationGraph> getGraphvizWriter();


protected:

    /// Default graphviz vertex writer. Labels a vertex by its object's tag.
    static void graphvizVertexWriter(std::ostream& os, ConstVertex vertex);
    /// Default graphviz edge writer (no-op).
    static void graphvizEdgeWriter(std::ostream& os, ConstEdge edge);
    /// Default graphviz graph writer.
    static void graphvizGraphWriter(std::ostream& os, const RelationGraph& graph);
};


// CONSTRUCTORS

template <class VA, class EA>
RelationGraph<VA,EA>::RelationGraph(const ShapeList &objects)
    : Base(objects.size())
{
    // assign objects
    auto si = objects.begin();
    VertRange vertices = this->vertices();
    for (Vertex v : vertices)
    {
        ShapeVertex& sv= v.attrib();
        sv.object = (*si).get();
        ++si;
    }
}

// VERTEX ACCESS

template <class VA, class EA>
bool RelationGraph<VA,EA>::hasVertex(ShapeID id) const
{
    for (auto v : this->vertices())
    {
        if (v.object().getID() == id)
        {
            return true;
        }
    }
    return false;
}

template <class VA, class EA>
typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::vertex(std::size_t index)
{
    if (index >= numVertices())
    {
        std::stringstream ss;
        ss << "No vertex at index " << index << " (number of vertices: " << numVertices() << ")";
        throw std::out_of_range(ss.str());
    }
    return Vertex(this, boost::vertex(index, *this));
}

template <class VA, class EA>
typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::vertex(ShapeID id)
{
    for (auto v : this->vertices())
    {
        const ShapeVertex& sv = v.attrib();
        if (sv.object && sv.object->getID() == id)
        {
            return v;
        }
    }
    std::stringstream ss;
    ss << "No vertex with object ID " << id << " found in " << this->str();
    throw std::out_of_range(ss.str());
}


// EDGE ACCESS

template <class VA, class EA>
typename RelationGraph<VA,EA>::EdgeDescriptor RelationGraph<VA,EA>::edgeDescriptor(
        typename RelationGraph<VA,EA>::VertexDescriptor u, typename RelationGraph<VA,EA>::VertexDescriptor v) const
{
    EdgeDescriptor e;
    bool exists;
    boost::tie(e, exists) = boost::edge(u, v, *this);
    if (!exists)
    {
        std::stringstream ss;
        ss << "Edge from " << u << " to " << v << " does not exist.\n" << *this;
        throw std::invalid_argument(ss.str());
    }
    return e;
}


// VERTEX MODIFIERS

template <class VA, class EA>
auto RelationGraph<VA,EA>::addVertex(const Shape& object, const VA& attr) -> VertexDescriptor
{
    VertexDescriptor v = boost::add_vertex(attr, *this);
    (*this)[v].object = &object;
    return v;
}

template <class VA, class EA>
void RelationGraph<VA,EA>::removeVertex(typename RelationGraph<VA,EA>::VertexDescriptor v)
{
    boost::clear_vertex(v, *this);
    boost::remove_vertex(v, *this);
}

template <class VA, class EA>
auto RelationGraph<VA,EA>::addEdge(VertexDescriptor u, VertexDescriptor v, const EA& attr) -> EdgeDescriptor
{
    // if edge exists, do not add another
    return hasEdge(u, v) ? edgeDescriptor(u, v) : boost::add_edge(u, v, attr, *this).first;
}


// STRING OUTPUT

template <class VA, class EA>
std::string RelationGraph<VA,EA>::strVertex(ConstVertex v) const
{
    std::stringstream ss;
    ss << v.descriptor << " " << v.object().tag();
    return ss.str();
}

template <class VA, class EA>
std::string RelationGraph<VA,EA>::strEdge(ConstEdge e) const
{
    const Shape& sourceObject = e.source().object();
    const Shape& targetObject = e.target().object();
    std::stringstream ss;
    ss << sourceObject.tag() << " -> " << targetObject.tag();
    return ss.str();
}

template <class VA, class EA>
std::string RelationGraph<VA,EA>::str() const
{
    std::stringstream ss;
    ss << name() << " (" << numVertices() << " vertices, " << numEdges() << " edges)\n";
    ss << " == Vertices ==\n";
    for (auto v : vertices())
    {
        ss << " | " << strVertex(v) << "\n";
    }
    ss << " == Edges =====\n";
    for (auto v : vertices())
    {
        for (auto e : v.outEdges())
        {
            ss << " | " << strEdge(e) << "\n";
        }
    }
    return ss.str();
}

template <class VA, class EA>
GraphvizWriter<RelationGraph<VA,EA>> RelationGraph<VA,EA>::getGraphvizWriter()
{
    return GraphvizWriter<RelationGraph>(graphvizVertexWriter, graphvizEdgeWriter, graphvizGraphWriter);
}


template <class VA, class EA>
void RelationGraph<VA,EA>::graphvizVertexWriter(
        std::ostream& os, ConstVertex vertex)
{
    const Shape& shape = vertex.object();
    os << "[ label=\"" << shape.tag() << "\" ]";
}

template <class VA, class EA>
void RelationGraph<VA,EA>::graphvizEdgeWriter(
        std::ostream& os, ConstEdge edge)
{
    // all unused
    (void) os;
    (void) edge;
}

template <class VA, class EA>
void RelationGraph<VA,EA>::graphvizGraphWriter(
        std::ostream& os, const RelationGraph<VA,EA>& g)
{
    (void) g; //unused
    os << "graph [ ]" << std::endl;
    os << "node [ ]" << std::endl;
    os << "edge [ ]" << std::endl;
}


// these methods cannot be implemented inline because of 
// a cyclic dependency between Vertex and Edge

template <class VA, class EA>
auto RelationGraph<VA,EA>::ConstEdge::source() const -> ConstVertex
{
    return this->graph->vertex(this->sourceDescriptor());
}

template <class VA, class EA>
auto RelationGraph<VA,EA>::ConstEdge::target() const -> ConstVertex
{
    return this->graph->vertex(this->targetDescriptor());
}


template <class VA, class EA>
auto RelationGraph<VA,EA>::Edge::source() const -> Vertex
{
    return this->graph->vertex(this->sourceDescriptor());
}

template <class VA, class EA>
auto RelationGraph<VA,EA>::Edge::target() const -> Vertex
{
    return this->graph->vertex(this->targetDescriptor());
}


// OPERATORS

template <class VA, class EA>
std::ostream& operator<<(std::ostream& os, const RelationGraph<VA, EA>& graph)
{
    os << graph.str();
    return os;
}

}
