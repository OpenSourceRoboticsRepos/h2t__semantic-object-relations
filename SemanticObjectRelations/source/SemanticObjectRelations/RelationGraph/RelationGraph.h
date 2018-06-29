#pragma once


#include <SemanticObjectRelations/RelationGraph/GraphvizWriter.h>
#include <SemanticObjectRelations/Shapes/ShapeSet.h>

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/graphviz.hpp>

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
        ShapePtr object = nullptr;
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
        
        // TYPE DEFINITIONS
        
    public:
        
        using Traits = boost::graph_traits<RelationGraph<VertexAttrib, EdgeAttrib>>; ///< Graph traits.
        using Vertex = typename Traits::vertex_descriptor; ///< Vertex descriptor.
        using Edge = typename Traits::edge_descriptor; ///< Edge descriptor.
        using VertIter = typename Traits::vertex_iterator; ///< Vertex iterator.
        using EdgeIter = typename Traits::edge_iterator; ///< Edge iterator.
        using InEdgeIter = typename Traits::in_edge_iterator; ///< In edge iterator.
        using OutEdgeIter = typename Traits::out_edge_iterator; ///< Out edge iterator.

        
    private:
        
        using Base = RelationGraphBoost<VertexAttrib, EdgeAttrib>;
        
        /** Helper for range-based for loops.
         * @param Iter the iterator type
         */
        template <class Iter>
        class Range
        {
        public:
            /// Construct from begin and end iterators.
            Range(Iter begin, Iter end) : begin_(begin), end_(end) {}
            /// Construct from std::pair of begin and end iterators.
            Range(std::pair<Iter, Iter> beginEnd) : begin_(beginEnd.first), end_(beginEnd.second) {}
            
            Iter begin() { return begin_; }
            Iter end() { return end_; }
            
        private:
            Iter begin_;
            Iter end_;
        };
        
        using VertRange = Range<VertIter>; ///< Vertex range.
        using EdgeRange = Range<EdgeIter>; ///< Edge range.
        using InEdgeRange = Range<InEdgeIter>; ///< In edge range.
        using OutEdgeRange = Range<OutEdgeIter>; ///< Out edge range.

        
        // CONSTRUCTORS AND METHODS
        
    public:
        
        /// Constructs an empty graph.
        RelationGraph();
        
        /// Constructs a graph with the given number of vertices.
        RelationGraph(const ShapeSet& objects);
        
        /**
         * @brief Construct from raw boost graph.
         * 
         * It may be necessary to reimplement this constructor in your derived 
         * RelationGraph class, as some boost graph functions need to take
         * raw boost objects (deriving deletes some constructors of the raw 
         * boost graph type). In that case, use asBoost() to get this graph
         * as raw boost object.
         */
        RelationGraph(RelationGraphBoost<VertexAttrib, EdgeAttrib> boost);
        
        
    private:
        
        /// Construction from number of elements without objects is not permitted.
        RelationGraph(std::size_t num) { }
        
        
    public:
        
        /// Virtual destructor.
        virtual ~RelationGraph() {}
        
        
        /// Return this graph as raw boost graph.
        RelationGraphBoost<VertexAttrib, EdgeAttrib> asBoost() const { return *this; }
        
        
        // VERTEX ACCESS
        
        /// Indicates whether there is a vertex with the given index.
        bool hasVertex(std::size_t index) const;
        /// Indicates whether there is a vertex with the given object ID.
        bool hasVertex(ShapeID id) const;
        /// Indicates whether there is a vertex with the given object.
        bool hasVertex(ShapePtr obj) const { return hasVertex(obj->getID()); }
        
        /** 
         * @brief Returns the vertex descriptor of the vertex with the given index.
         * @throw std::out_of_range if index >= numVertices()
         */
        Vertex vertex(std::size_t index) const;
        /**
         * @brief Searches for a vertex whose object has the given ID and returns the vertex.
         * @throw std::out_of_range if no vertex with the given ID was found.
         */
        Vertex vertex(ShapeID id) const;
        /**
         * @brief Searches for a vertex whose object has the same ID as 
         * the given object and returns the vertex.
         * @throw std::out_of_range if no vertex with the given object's ID was found.
         */
        Vertex vertex(ShapePtr object) const { return vertex(object->getID()); }
        
        
        // EDGE ACCESS
        
        /// Indicates whether the graph contains an edge from u to v.
        bool hasEdge(Vertex u, Vertex v) const { return boost::edge(u, v, *this).second; }
        /**
         * @brief Indicates whether the graph contains an edge from vertex(id1) to vertex(id2).
         * @throw std::out_of_range if there is no vertex with id1 or id2.
         */
        bool hasEdge(ShapeID id1, ShapeID id2) const { return hasEdge(vertex(id1), vertex(id2)); }
        /**
         * @brief Indicates whether the graph contains an edge from vertex(obj1) to vertex(obj2).
         * @throw std::out_of_range if there is no vertex with obj1 or obj2.
         */
        bool hasEdge(ShapePtr obj1, ShapePtr obj2) const { return hasEdge(vertex(obj1), vertex(obj2)); }
        
        /**
         * @brief Returns the edge from u to v, if that edge exists.
         * @throw std::invalid_argument if there is no edge from u to v.
         */
        Edge edge(Vertex u, Vertex v) const;
        /**
         * @brief Returns the edge from vertex(id1) to vertex(id2).
         * @throw std::out_of_range if there is no vertex with id1 or id2.
         * @throw std::invalid_argument if there is no edge from vertex(id1) to vertex(id2).
         */
        Edge edge(ShapeID id1, ShapeID id2) const { return edge(vertex(id1), vertex(id2)); }
        /**
         * @brief Returns the edge from vertex(obj1) to vertex(obj2).
         * @throw std::out_of_range if there is no vertex with obj1 or obj2.
         * @throw std::invalid_argument if there is no edge from vertex(obj1) to vertex(obj2).
         */
        Edge edge(ShapePtr obj1, ShapePtr obj2) const { return edge(vertex(obj1), vertex(obj2)); }
        
        
        /// Returns the source vertex of edge e.
        Vertex source(Edge e) const { return boost::source(e, *this); }
        /// Returns the target vertex of edge e.
        Vertex target(Edge e) const { return boost::target(e, *this); }

        
        // ATTRIBUTE ACCESS
        
        /// Returns the vertex attributes of the given vertex.
        VertexAttrib& attrib(Vertex v) { return Base::operator [](v); }
        const VertexAttrib& attrib(Vertex v) const { return Base::operator [](v); }
        
        /**
         * @brief Returns the attributes of vertex(id).
         * @throw std::out_of_range if there is no vertex with the given ID.
         */
        VertexAttrib& attrib(ShapeID id) { return attrib(vertex(id)); }
        const VertexAttrib& attrib(ShapeID id) const { return attrib(vertex(id)); }
        
        /**
         * @brief Returns the attributes of vertex(obj).
         * @throw std::out_of_range if there is no vertex with the given object.
         */
        VertexAttrib& attrib(ShapePtr obj) { return attrib(vertex(obj)); }
        const VertexAttrib& attrib(ShapePtr obj) const { return attrib(vertex(obj)); }
        
        /// Returns the object of the given vertex.
        ShapePtr object(Vertex v) const { return attrib(v).object; }
        /// Returns the object with the given ID.
        /// @throw std::out_of_range if there is no vertex with the given ID.
        ShapePtr object(ShapeID id) const { return attrib(id).object; }
        
        
        /// Returns the edge attributes of the given edge. 
        EdgeAttrib& attrib(Edge e) { return Base::operator [](e); }
        const EdgeAttrib& attrib(Edge e) const { return Base::operator [](e); }
        
        /**
         * @brief Returns the attributes of the edge from u to v, if that edge exists.
         * @throw std::invalid_argument if there is no edge from u to v.
         */
        EdgeAttrib& attrib(Vertex u, Vertex v) { return attrib(edge(u, v)); }
        const EdgeAttrib& attrib(Vertex u, Vertex v) const { return attrib(edge(u, v)); }
        
        /**
         * @brief Returns the attributes of the edge from vertex(id1) to vertex(id2).
         * @throw std::out_of_range if there is no vertex with id1 or id2.
         * @throw std::invalid_argument if there is no edge from vertex(id1) to vertex(id2).
         */
        EdgeAttrib& attrib(ShapeID id1, ShapeID id2) { return attrib(edge(id1, id2)); }
        const EdgeAttrib& attrib(ShapeID id1, ShapeID id2) const { return attrib(edge(id1, id2)); }

        /**
         * @brief Returns the attributes of the edge from vertex(obj1) to vertex(obj2).
         * @throw std::out_of_range if there is no vertex with obj1 or obj2.
         * @throw std::invalid_argument if there is no edge from vertex(obj1) to vertex(obj2).
         */
        EdgeAttrib& attrib(ShapePtr obj1, ShapePtr obj2) { return attrib(edge(obj1, obj2)); }
        const EdgeAttrib& attrib(ShapePtr obj1, ShapePtr obj2) const { return attrib(edge(obj1, obj2)); }
        
        
        /// Return the vertex attributes of the edge's source vertex.
        VertexAttrib& sourceAttrib(Edge e) { return attrib(source(e)); }
        const VertexAttrib& sourceAttrib(Edge e) const { return attrib(source(e)); }
        
        /// Return the vertex attributes of the edge's target vertex.
        VertexAttrib& targetAttrib(Edge e) { return attrib(target(e)); }
        const VertexAttrib& targetAttrib(Edge e) const { return attrib(target(e)); }
        
        /// Returns the object in source vertex of edge e.
        ShapePtr sourceObject(Edge e) const { return sourceAttrib(e).object; }
        /// Returns the object in target vertex of edge e.
        ShapePtr targetObject(Edge e) const { return targetAttrib(e).object; }
        
        
        // ITERATORATION RANGES
        
        /// Returns the number of vertices in the graph.
        std::size_t numVertices() const { return boost::num_vertices(*this); }
        /// Returns the number of edges in the graph.
        std::size_t numEdges() const { return boost::num_edges(*this); }

        
        /// Returns a range over all vertices.
        VertRange vertices() const { return VertRange(boost::vertices(*this)); }
        /// Returns a range over all edges (between any vertices).
        EdgeRange edges() const { return EdgeRange(boost::edges(*this)); }
        
        
        /// Returns a range over all edges with v as target.
        InEdgeRange inEdges(Vertex v) const { return InEdgeRange(boost::in_edges(v, *this)); }
        /// Returns a range over all edges vertex(id) as target.
        /// @throw std::out_of_range if there is no vertex with the given ID.
        InEdgeRange inEdges(ShapeID id) const { return inEdges(vertex(id)); }
        /// Returns a range over all edges vertex(obj) as target.
        /// @throw std::out_of_range if there is no vertex with the given obj.
        InEdgeRange inEdges(ShapePtr obj) const { return inEdges(vertex(obj)); }

        /// Returns a range over all edges with v as source.
        OutEdgeRange outEdges(Vertex v) const { return OutEdgeRange(boost::out_edges(v, *this)); }
        /// Returns a range over all edges with vertex(id) as source.
        /// @throw std::out_of_range if there is no vertex with the given ID.
        OutEdgeRange outEdges(ShapeID id) const { return outEdges(vertex(id)); }
        /// Returns a range over all edges with vertex(obj) as source.
        /// @throw std::out_of_range if there is no vertex with the given obj.
        OutEdgeRange outEdges(ShapePtr obj) const { return outEdges(vertex(obj)); }
        
        /// Returns the number of edges with v as target.
        std::size_t inDregree(Vertex v) const { return boost::in_degree(v, *this); }
        /// Returns the number of edges with vertex(id) as target.
        /// @throw std::out_of_range if there is no vertex with the given ID.
        std::size_t inDregree(ShapeID id) const { return inDegree(vertex(id)); }
        /// Returns the number of edges with vertex(obj) as target.
        /// @throw std::out_of_range if there is no vertex with the given object.
        std::size_t inDregree(ShapePtr obj) const { return inDegree(vertex(obj)); }
        
        /// Returns the number of edges with v as source.
        std::size_t outDregree(Vertex v) const { return boost::out_degree(v, *this); }
        /// Returns the number of edges with vertex(id) as source.
        /// @throw std::out_of_range if there is no vertex with the given ID.
        std::size_t outDregree(ShapeID id) const { return outDegree(vertex(id)); }
        /// Returns the number of edges with vertex(obj) as source.
        /// @throw std::out_of_range if there is no vertex with the given object.
        std::size_t outDregree(ShapePtr obj) const { return outDegree(vertex(obj)); }

        
        // VERTEX MODIFIERS
        
        /// Adds a new vertex for the given object.
        Vertex addVertex(ShapePtr object);
        /// Adds a new vertex with the given attributes (attribute object will be the given object).
        Vertex addVertex(ShapePtr object, const VertexAttrib& attr);
        
        /**
         * @brief Remove the given vertex (and all edges from or to v). 
         * This invalidates all vertex and edge descriptors and as well as iterators.
         */
        void removeVertex(Vertex v);
        /**
         * @brief Remove vertex(id) (and all edges from or to it). 
         * This invalidates all vertex and edge descriptors and as well as iterators.
         * @throw std::out_of_range if there is no vertex with the given ID.
         */
        void removeVertex(ShapeID id) { removeVertex(vertex(id)); }
        /**
         * @brief Remove vertex(obj) (and all edges from or to it). 
         * This invalidates all vertex and edge descriptors and as well as iterators.
         * @throw std::out_of_range if there is no vertex with the given object.
         */
        void removeVertex(ShapePtr obj) { removeVertex(vertex(obj)); }

        
        // EDGE MODIFIERS
        
        /** 
         * @brief Add an edge from u to v. If the edge already exists, nothing
         * is added, and the existing edge is returned.
         */
        Edge addEdge(Vertex u, Vertex v);
        /** 
         * @brief Add an edge vertex(id1) to vertex(id2). If the edge already
         * exists, nothing is added, and the existing edge is returned.
         * @throw std::out_of_range if there is no vertex with id1 or id2.
         */
        Edge addEdge(ShapeID id1, ShapeID id2) { return addEdge(vertex(id1), vertex(id2)); }
        /** 
         * @brief Add an edge vertex(obj1) to vertex(obj2). If the edge already
         * exists, nothing is added, and the existing edge is returned.
         * @throw std::out_of_range if there is no vertex with obj1 or obj2.
         */
        Edge addEdge(ShapePtr obj1, ShapePtr obj2) { return addEdge(vertex(obj1), vertex(obj2)); }
        
        /** 
         * @brief Add an edge from u to v with given attributes. If the edge already exists, 
         * nothing is added, no attributes are changed, and the existing edge is returned.
         */
        Edge addEdge(Vertex u, Vertex v, const EdgeAttrib& attr);
        /** 
         * @brief Add an edge vertex(id1) to vertex(id2) with given attributes. If the edge already 
         * exists, nothing is added, no attributes are changed, and the existing edge is returned.
         * @throw std::out_of_range if there is no vertex with id1 or id2.
         */
        Edge addEdge(ShapeID id1, ShapeID id2, const EdgeAttrib& attr) { return addEdge(vertex(id1), vertex(id2), attr); }
        /** 
         * @brief Add an edge vertex(obj1) to vertex(obj2) with given attributes. If the edge already 
         * exists, nothing is added, no attributes are changed, and the existing edge is returned.
         * @throw std::out_of_range if there is no vertex with obj1 or obj2.
         */
        Edge addEdge(ShapePtr obj1, ShapePtr obj2, const EdgeAttrib& attr) { return addEdge(vertex(obj1), vertex(obj2), attr); }
        
        
        /// Removes the edge e. This invalidates edge iterators.
        void removeEdge(Edge e) { boost::remove_edge(e, *this); }
        /// Removes any edge from source to u to v.
        void removeEdge(Vertex u, Vertex v) { boost::remove_edge(u, v, *this); }
        /// Removes any edge from source to vertex(id1) to vertex(id2).
        void removeEdge(ShapeID id1, ShapeID id2) { removeEdge(vertex(id1), vertex(id2)); }
        /// Removes any edge from source to vertex(obj1) to vertex(obj2).
        void removeEdge(ShapePtr obj1, ShapeID obj2) { removeEdge(vertex(obj1), vertex(obj2)); }

        
        // STRING OUTPUT
        
        /// Returns a name of this graph (type) for use by operator<<() and str().
        virtual std::string name() const { return "RelationGraph"; }
        
        /**
         * @brief Returns a string representation of the given vertex for usage in str().
         * By default, returns "[vertex index] [object tag]".
         */
        virtual std::string strVertex(Vertex v) const;
        /**
         * @brief Returns a string representation of the given edge for usage in str().
         * By default, returns "[source object tag] -> [target object tag]".
         */
        virtual std::string strEdge(Edge e) const;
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
        VertexAttrib& operator [](Vertex v) { return attrib(v); }
        const VertexAttrib& operator [](Vertex v) const { return attrib(v); }
        
        /// Returns the attributes of vertex(id).
        /// @throw std::out_of_range if there is no vertex with the given ID.
        VertexAttrib& operator [](ShapeID id) { return attrib(id); }
        const VertexAttrib& operator [](ShapeID id) const { return attrib(id); }
        
        /// Returns the attributes of vertex(obj).
        /// @throw std::out_of_range if there is no vertex with the given object.
        VertexAttrib& operator [](ShapePtr obj) { return attrib(obj); }
        const VertexAttrib& operator [](ShapePtr obj) const { return attrib(obj); }
        
        /// Returns the edge attributes of the given edge. 
        EdgeAttrib& operator [](Edge e) { return attrib(e); }
        const EdgeAttrib& operator [](Edge e) const { return attrib(e); }

        // operator[] can only take one argument => no operator for vertex-vertex
        
        static
        GraphvizWriter<RelationGraph<VertexAttrib,EdgeAttrib>> getGraphvizWriter();
        
        
    protected:
        
        /// Default graphviz vertex writer. Labels a vertex by its object's tag.
        static void graphvizVertexWriter(
                std::ostream&, const RelationGraph<VertexAttrib,EdgeAttrib>&, const Vertex&);
        /// Default graphviz edge writer (no-op).
        static void graphvizEdgeWriter(
                std::ostream&, const RelationGraph<VertexAttrib,EdgeAttrib>&, const Edge&);
        /// Default graphviz graph writer.
        static void graphvizGraphWriter(
                std::ostream&, const RelationGraph<VertexAttrib,EdgeAttrib>&);
        
        
        
    };
    
    
    // CONSTRUCTORS
    
    template <class VA, class EA>
    RelationGraph<VA,EA>::RelationGraph() 
    {}
    
    template <class VA, class EA>
    RelationGraph<VA,EA>::RelationGraph(const ShapeSet& objects) : 
        RelationGraphBoost<VA, EA>(objects.size())
    {
        // assign objects
        auto si = objects.begin();
        for (auto v : this->vertices())
        {
            ShapeVertex& sv= attrib(v);
            sv.object = *si;
            ++si;
        }
    }
    
    template <class VA, class EA>
    RelationGraph<VA,EA>::RelationGraph(RelationGraphBoost<VA, EA> boost) : 
        RelationGraphBoost<VA, EA>(boost)
    {}
    
    
    // VERTEX ACCESS
    
    template <class VA, class EA>
    bool RelationGraph<VA,EA>::hasVertex(std::size_t index) const
    {
        return index < numVertices();
    }
    
    template <class VA, class EA>
    bool RelationGraph<VA,EA>::hasVertex(ShapeID id) const
    {
        for (auto v : this->vertices())
        {
            const ShapeVertex& sv = this->attrib(v);
            if (sv.object && sv.object->getID() == id)
            {
                return true;
            }
        }
        return false;
    }
    
    template <class VA, class EA>
    typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::vertex(std::size_t index) const 
    {
        if (index >= numVertices())
        {
            std::stringstream ss;
            ss << "No vertex at index " << index << " (number of vertices: " << numVertices() << ")";
            throw std::out_of_range(ss.str());
        }
        return boost::vertex(index, *this);
    }
    
    template <class VA, class EA>
    typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::vertex(ShapeID id) const
    {
        for (auto v : this->vertices())
        {
            const ShapeVertex& sv = this->attrib(v);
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
    typename RelationGraph<VA,EA>::Edge RelationGraph<VA,EA>::edge(
            typename RelationGraph<VA,EA>::Vertex u, typename RelationGraph<VA,EA>::Vertex v) const
    { 
        Edge e;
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
    typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::addVertex(ShapePtr object) 
    {
        Vertex v = boost::add_vertex(*this);
        attrib(v).object = object;
        return v;
    }
    
    template <class VA, class EA>
    typename RelationGraph<VA,EA>::Vertex RelationGraph<VA,EA>::addVertex(
            ShapePtr object, const VA& attr) 
    {
        Vertex v = boost::add_vertex(attr, *this);
        attrib(v).object = object;
        return v;
    }
    
    template <class VA, class EA>
    void RelationGraph<VA,EA>::removeVertex(typename RelationGraph<VA,EA>::Vertex v) {
        boost::clear_vertex(v, *this);
        boost::remove_vertex(v, *this);
    }
    
    
    template <class VA, class EA>
    typename RelationGraph<VA,EA>::Edge RelationGraph<VA,EA>::addEdge(
            typename RelationGraph<VA,EA>::Vertex u, typename RelationGraph<VA,EA>::Vertex v)
    {
        // if edge exists, do not add another
        return hasEdge(u, v) ? edge(u, v) : boost::add_edge(u, v, *this).first;
    }
    
    template <class VA, class EA>
    typename RelationGraph<VA,EA>::Edge RelationGraph<VA,EA>::addEdge(
            typename RelationGraph<VA,EA>::Vertex u, typename RelationGraph<VA,EA>::Vertex v,
            const EA& attr) 
    { 
        // if edge exists, do not add another
        return hasEdge(u, v) ? edge(u, v) : boost::add_edge(u, v, attr, *this).first;
    }
    
    
    // STRING OUTPUT
    
    template <class VA, class EA>
    std::string RelationGraph<VA,EA>::strVertex(typename RelationGraph<VA,EA>::Vertex v) const
    { 
        const ShapeVertex& sv = attrib(v);
        std::stringstream ss;
        ss << v << " " << sv.object->tag();
        return ss.str();
    }
 
    template <class VA, class EA>
    std::string RelationGraph<VA,EA>::strEdge(typename RelationGraph<VA,EA>::Edge e) const
    {
        const ShapeVertex& sourceSV = sourceAttrib(e);
        const ShapeVertex& targetSV = targetAttrib(e);
        std::stringstream ss; 
        ss << sourceSV.object->tag() << " -> " << targetSV.object->tag(); 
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
            for (auto e : outEdges(v))
            {
                ss << " | " << strEdge(e) << "\n";
            }
        }
        return ss.str();
    }
    
    template <class VA, class EA>
    GraphvizWriter<RelationGraph<VA,EA>> RelationGraph<VA,EA>::getGraphvizWriter()
    {
        return GraphvizWriter<RelationGraph<VA,EA>>(
                  graphvizVertexWriter, graphvizEdgeWriter, graphvizGraphWriter);
    }
    
    
    template <class VA, class EA>
    void RelationGraph<VA,EA>::graphvizVertexWriter(
            std::ostream& os, const RelationGraph<VA,EA>& g, const typename RelationGraph<VA,EA>::Vertex& v)
    {
        const ShapeVertex& sv = g.attrib(v);
        if (sv.object)
        {
            os << "[ label=\"" << sv.object->tag() << "\" ]";
        }
    }
    
    template <class VA, class EA>
    void RelationGraph<VA,EA>::graphvizEdgeWriter(
            std::ostream& os, const RelationGraph<VA,EA>& g, const typename RelationGraph<VA,EA>::Edge& e)
    {
        // all unused
        (void) os;
        (void) g;
        (void) e;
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
    
    
    // OPERATORS
    
    template <class VA, class EA>
    std::ostream& operator<<(std::ostream& os, const RelationGraph<VA, EA>& graph)
    {
        os << graph.str();
        return os;
    }
    
}
