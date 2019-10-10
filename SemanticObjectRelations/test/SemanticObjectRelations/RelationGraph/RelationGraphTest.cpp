
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/Shapes/Shapes.h>

#include "../ShapeListFactory.h"


using namespace semrel;


struct VA : public ShapeVertex
{
    int vertexData;
};
struct EA
{
    int edgeData;
};
struct GA
{
    int graphData;
};

struct ShapeListFixture
{
    ShapeListFixture() : shapeList(test::makeShapeList(5))
    {}

    ShapeID getID(const std::size_t i) { return shapeList.at(i)->getID(); }

    template <typename GraphT>
    void addEdge(GraphT& graph, std::size_t u, std::size_t v)
    {
        graph.addEdge(getID(u), getID(v));
    }


    ShapeList shapeList;
    GA ga {42};

    std::vector<ShapeID> getIdList() const
    {
        std::vector<ShapeID> ids;
        for (const auto& shape : shapeList)
        {
            ids.push_back(shape->getID());
        }
        BOOST_REQUIRE_EQUAL(ids.size(), shapeList.size());
        return ids;
    }
};


template <class VertexT>
void checkVertex(const VertexT& v, const Shape* shape, bool pointerShallBeNull = false)
{
    BOOST_CHECK_EQUAL(v.objectID(), shape->getID());
    if (pointerShallBeNull)
    {
        BOOST_CHECK_EQUAL(v.objectPtr(), nullptr);
    }
    else
    {
        BOOST_CHECK_EQUAL(v.objectPtr(), shape);
        BOOST_CHECK_EQUAL(v.object().getID(), shape->getID());
    }
}

template <class VertexT>
void checkVertex(const VertexT& v, const ShapePtr& shape, bool pointerShallBeNull = false)
{
    checkVertex(v, shape.get(), pointerShallBeNull);
}


template <class GraphT>
void checkConstructedGraph(const GraphT& graph, const ShapeList& shapeList, bool pointerShallBeNull = false)
{
    BOOST_CHECK_EQUAL(graph.numVertices(), shapeList.size());
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);

    for (const auto& shape : shapeList)
    {
        auto v = graph.vertex(*shape);
        checkVertex(v, shape, pointerShallBeNull);
    }
}
template <class GraphT, class ShapePtrT>
void checkConstructedGraph(const GraphT& graph, const std::map<ShapeID, ShapePtrT>& shapeMap)
{
    BOOST_CHECK_EQUAL(graph.numVertices(), shapeMap.size());
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);

    for (const auto& [id, shape] : shapeMap)
    {
        auto v = graph.vertex(id);
        checkVertex(v, shape);
    }
}


BOOST_FIXTURE_TEST_SUITE(RelationGraphTest, ShapeListFixture)


BOOST_AUTO_TEST_CASE(test_default_constructor)
{
    RelationGraph<> graph1;
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(ga);

    checkConstructedGraph(graph1, {});
    checkConstructedGraph(graph2, {});
}

BOOST_AUTO_TEST_CASE(test_constructor_from_vector_of_ShapeID)
{
    const std::vector<ShapeID> ids = getIdList();

    RelationGraph<> graph1(ids);
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(ids, ga);

    bool pointerShallBeNull = true;
    checkConstructedGraph(graph1, shapeList, pointerShallBeNull);
    checkConstructedGraph(graph2, shapeList, pointerShallBeNull);
}

BOOST_AUTO_TEST_CASE(test_constructor_from_ShapeList)
{
    RelationGraph<> graph1(shapeList);
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(shapeList, ga);

    checkConstructedGraph(graph1, shapeList);
    checkConstructedGraph(graph2, shapeList);
}

BOOST_AUTO_TEST_CASE(test_constructor_from_ShapeMap)
{
    const ShapeMap shapeMap = toShapeMap(shapeList);

    RelationGraph<> graph1(shapeMap);
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(shapeMap, ga);

    checkConstructedGraph(graph1, shapeMap);
    checkConstructedGraph(graph2, shapeMap);
}

BOOST_AUTO_TEST_CASE(test_constructor_from_ShapePtrMap)
{
    const ShapePtrMap shapePtrMap = moveToShapePtrMap(std::move(shapeList));

    RelationGraph<> graph1(shapePtrMap);
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(shapePtrMap, ga);

    checkConstructedGraph(graph1, shapePtrMap);
    checkConstructedGraph(graph2, shapePtrMap);
}


BOOST_AUTO_TEST_CASE(test_setObjectPointers_ShapeList)
{
    RelationGraph<> graph(getIdList());
    graph.setObjectPointers(shapeList);

    // Should be equivalent to constructing from shapeList right away.
    checkConstructedGraph(graph, shapeList);

    graph.clearObjectPointers();
    checkConstructedGraph(graph, shapeList, true);
}

BOOST_AUTO_TEST_CASE(test_setObjectPointers_ShapeMap)
{
    RelationGraph<> graph(getIdList());
    ShapeMap shapeMap = toShapeMap(shapeList);
    graph.setObjectPointers(shapeMap);

    // Should be equivalent to constructing from shapeMap right away.
    checkConstructedGraph(graph, shapeMap);
}

BOOST_AUTO_TEST_CASE(test_setObjectPointers_ShapePtrMap)
{
    RelationGraph<> graph(getIdList());
    ShapePtrMap shapeMap = moveToShapePtrMap(std::move(shapeList));
    graph.setObjectPointers(shapeMap);

    // Should be equivalent to constructing from shapeMap right away.
    checkConstructedGraph(graph, shapeMap);
}


#define CHECK_EDGE(graph, v1, v2) \
    BOOST_CHECK(graph.hasEdge(v1, v2)); \
    BOOST_CHECK_NO_THROW(graph.edge(v1, v2))

#define CHECK_NO_EDGE(graph, v1, v2) \
    BOOST_CHECK(!graph.hasEdge(v1, v2)); \
    BOOST_CHECK_THROW(graph.edge(v1, v2), error::NoEdgeBetween)

BOOST_AUTO_TEST_CASE(test_edge_operations)
{
    using Graph = RelationGraph<VA>;
    using Vertex = Graph::Vertex;
    using Edge = Graph::Edge;

    Graph graph(shapeList);

    Vertex v0 = graph.vertex(0);
    Vertex v1 = graph.vertex(1);
    Vertex v2 = graph.vertex(2);

    // no edges at beginning
    CHECK_NO_EDGE(graph, v1, v2);
    CHECK_NO_EDGE(graph, v2, v1);
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);

    // add 1st edge (v1->v2)
    graph.addEdge(v1, v2);

    CHECK_EDGE(graph, v1, v2);
    CHECK_NO_EDGE(graph, v2, v1);
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);

    // adding existing edge is ignored
    graph.addEdge(v1, v2);
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    // same when adding by ID
    graph.addEdge(v1.object().getID(), v2.object().getID());
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);

    // add second edge by ID (v2->v1)
    graph.addEdge(v2.object().getID(), v1.object().getID());
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);

    // adding existing edge is ignored
    graph.addEdge(v2, v1);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);


    // check vertices of edges
    Edge e = graph.edge(v1, v2);
    BOOST_CHECK_EQUAL(e.source(), v1);
    BOOST_CHECK_EQUAL(e.target(), v2);

    BOOST_CHECK_EQUAL(graph.edge(v2, v1).source(), v2);
    BOOST_CHECK_EQUAL(graph.edge(v2, v1).target(), v1);


    // removing non-existing edge fails
    CHECK_NO_EDGE(graph, v0, v1);
    BOOST_CHECK_THROW(graph.removeEdge(graph.edge(v0, v1)), error::NoEdgeBetween);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);

    // removing existing edge succeeds
    BOOST_CHECK_NO_THROW(graph.removeEdge(graph.edge(v1, v2)));
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    CHECK_NO_EDGE(graph, v1, v2);
    CHECK_EDGE(graph, v2, v1);
}


BOOST_AUTO_TEST_CASE(test_graph_attribs)
{
    using Graph = RelationGraph<ShapeVertex, EA, GA>;

    Graph g1;

    g1.attrib().graphData = 42;
    BOOST_CHECK_EQUAL(g1.attrib().graphData, 42);

    Graph g2 = g1;
    BOOST_CHECK_EQUAL(g2.attrib().graphData, 42);
}


BOOST_AUTO_TEST_CASE(test_vertex_attribs)
{
    using Graph = RelationGraph<VA>;
    using Vertex = Graph::Vertex;

    Graph graph(shapeList);

    int data = 0;
    for (Vertex v : graph.vertices())
    {
        v.attrib().vertexData = data;
        data++;
    }

    data = 0;
    for (Vertex v : graph.vertices())
    {
        BOOST_CHECK_EQUAL(v.attrib().vertexData, data);
        data++;
    }

    for (std::size_t i = 0; i < graph.numVertices(); ++i)
    {
        BOOST_CHECK_EQUAL(graph.vertex(i).attrib().vertexData, i);
    }
}



BOOST_AUTO_TEST_CASE(test_vertex_attribs_access)
{
    using Graph = RelationGraph<ShapeVertex>;

    shapeList.resize(2);

    Shape* shp1 = shapeList[0].get();
    Shape* shp2 = shapeList[1].get();

    Graph graph(shapeList);

    Graph::Vertex v1 = graph.vertex(shp1->getID());
    Graph::Vertex v2 = graph.vertex(shp2->getID());
    ShapeID id1 = shp1->getID();
    ShapeID id2 = shp2->getID();

    graph.addEdge(v1, v2);
    graph.addEdge(id2, id1);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);

    // check object
    BOOST_CHECK_EQUAL(&v1.object(), shp1);
    BOOST_CHECK_EQUAL(&v2.object(), shp2);

    // check object
    BOOST_CHECK_EQUAL(&graph.vertex(id1).object(), shp1);
    BOOST_CHECK_EQUAL(&graph.vertex(id2).object(), shp2);

    // check object
    BOOST_CHECK_EQUAL(&graph.vertex(shp1->getID()).object(), shp1);
    BOOST_CHECK_EQUAL(&graph.vertex(shp2->getID()).object(), shp2);


    // check vertex-based attrib
    BOOST_CHECK_EQUAL(v1.attrib().object, shp1);
    BOOST_CHECK_EQUAL(v2.attrib().object, shp2);

    // check id-based attrib
    BOOST_CHECK_EQUAL(graph.vertex(id1).attrib().object, shp1);
    BOOST_CHECK_EQUAL(graph.vertex(id2).attrib().object, shp2);

    // check id-based attrib without explicit variable storage
    BOOST_CHECK_EQUAL(graph.vertex(shp1->getID()).attrib().object, shp1);
    BOOST_CHECK_EQUAL(graph.vertex(shp2->getID()).attrib().object, shp2);

    // check vertex-based operator []
    BOOST_CHECK_EQUAL(graph[v1].object, shp1);
    BOOST_CHECK_EQUAL(graph[v2].object, shp2);

    // check id-based operator []
    BOOST_CHECK_EQUAL(graph[shp1->getID()].object, shp1);
    BOOST_CHECK_EQUAL(graph[shp2->getID()].object, shp2);

}

BOOST_AUTO_TEST_CASE(test_edge_attribs)
{
    using Graph = RelationGraph<ShapeVertex, EA>;

    shapeList.resize(2);

    Shape* shp1 = shapeList[0].get();
    Shape* shp2 = shapeList[1].get();

    Graph graph(shapeList);

    Graph::Vertex v1 = graph.vertex(shp1->getID());
    Graph::Vertex v2 = graph.vertex(shp2->getID());
    ShapeID id1 = shp1->getID();
    ShapeID id2 = shp2->getID();

    graph.addEdge(v1, v2);
    graph.edge(v1, v2).attrib().edgeData = 12;

    EA ea21 {21};
    graph.addEdge(id2, id1, ea21);

    BOOST_CHECK_EQUAL(graph.numEdges(), 2);

    BOOST_CHECK_EQUAL(graph.edge(v1, v2).attrib().edgeData, 12);
    BOOST_CHECK_EQUAL(graph.edge(v2, v1).attrib().edgeData, 21);
}


BOOST_AUTO_TEST_CASE(test_hasPath)
{
    using Graph = RelationGraph<ShapeVertex, EA>;

    /* Graph: (vertices 0 - 4)
     *
     * 0 -> 1 -> 2 -> 3
     *      +--> 4 -->|
     */

    Graph graph(shapeList);

    addEdge(graph, 0, 1);
    addEdge(graph, 1, 2);
    addEdge(graph, 1, 4);
    addEdge(graph, 2, 3);
    addEdge(graph, 4, 3);

    // direct path 0 -> 1
    BOOST_CHECK( graph.hasPath(getID(0), getID(1)));
    BOOST_CHECK(!graph.hasPath(getID(1), getID(0)));

    // distant path 0 -> ... -> 3
    BOOST_CHECK( graph.hasPath(getID(0), getID(3)));
    BOOST_CHECK(!graph.hasPath(getID(3), getID(0)));

    // 2 -> 3, but not 2 -> 4
    BOOST_CHECK( graph.hasPath(getID(2), getID(3)));
    BOOST_CHECK(!graph.hasPath(getID(2), getID(4)));

    // 4 -> 3, but not 4 -> 2
    BOOST_CHECK( graph.hasPath(getID(4), getID(3)));
    BOOST_CHECK(!graph.hasPath(getID(4), getID(2)));
}


BOOST_AUTO_TEST_CASE(test_findPath)
{
    using Graph = RelationGraph<ShapeVertex, EA>;

    /* Graph: (vertices 0 - 4)
     *
     * 0 -> 1 -> 2 -> 3
     * +--> 4 ------->|
     */

    Graph graph(shapeList);

    addEdge(graph, 0, 1);
    addEdge(graph, 1, 2);
    addEdge(graph, 2, 3);
    addEdge(graph, 0, 4);
    addEdge(graph, 4, 3);


    std::vector<Graph::ConstVertex> path;
    std::vector<Graph::ConstVertex> correct;

    // 0 -> 1
    path = graph.findPath(getID(0), getID(1));
    correct = { graph.vertex(getID(0)), graph.vertex(getID(1)) };

    BOOST_CHECK_EQUAL_COLLECTIONS(path.begin(), path.end(),
                                  correct.begin(), correct.end());

    // 0 -> 1 -> 2
    path = graph.findPath(getID(0), getID(2));
    correct = { graph.vertex(getID(0)), graph.vertex(getID(1)), graph.vertex(getID(2)) };

    BOOST_CHECK_EQUAL_COLLECTIONS(path.begin(), path.end(),
                                  correct.begin(), correct.end());

    // 0 -> 4 -> 3  (shorter than 0 -> 1 -> 2 -> 3)
    path = graph.findPath(getID(0), getID(3));
    correct = { graph.vertex(getID(0)), graph.vertex(getID(4)), graph.vertex(getID(3)) };

    BOOST_CHECK_EQUAL_COLLECTIONS(path.begin(), path.end(),
                                  correct.begin(), correct.end());

    // no paths
    BOOST_CHECK(graph.findPath(getID(1), getID(0)).empty());
    BOOST_CHECK(graph.findPath(getID(2), getID(0)).empty());
    BOOST_CHECK(graph.findPath(getID(2), getID(1)).empty());
}


BOOST_AUTO_TEST_SUITE_END()
