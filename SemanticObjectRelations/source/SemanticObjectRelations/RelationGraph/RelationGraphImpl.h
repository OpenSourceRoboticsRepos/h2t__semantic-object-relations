namespace semrel
{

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
        v.attrib().object = (*si).get();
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
    ss << v.descriptor() << " " << v.object().tag();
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
    std::vector<std::string> vertexColorList = {
        "#4DAF4A",
        "#E41A1C",
        "#377EB8",
        "#984EA3",
        "#FF7F00",
        "#FFFF33",
        "#A65628",
        "#F781BF",
        "#999999",
        "#0000FF",
        "#FF00FF",
        "#00FFF8",
        "#00FF00",
        "#0065FF",
        "#FFFFB4",
        "#344401",
        "#000044",
        "#600029",
        "#9E9300",
        "#7400B9"
    };
    
    const Shape& shape = vertex.object();
    os << "[ "
       << "label=\"" << shape.tag() << "\" "
       << "color=\"" << vertexColorList[shape.getID() % vertexColorList.size()] << "\" "
       << "style=\"filled\" "
       << "]";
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

// OPERATORS

template <class VA, class EA>
std::ostream& operator<<(std::ostream& os, const RelationGraph<VA, EA>& graph)
{
    os << graph.str();
    return os;
}

}
