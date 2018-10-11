
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/Shapes/Shapes.h>

#include "../ShapeSetFactory.h"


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
    
    ShapeList shapeList;
};


BOOST_AUTO_TEST_SUITE(RelationGraphTest)


BOOST_AUTO_TEST_CASE(TestDefaultConstructors)
{
    GA ga {42};
    RelationGraph<> graph1;
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(ga);
    
    BOOST_CHECK_EQUAL(graph1.numVertices(), 0);
    BOOST_CHECK_EQUAL(graph2.numVertices(), 0);
    BOOST_CHECK_EQUAL(graph1.numEdges(), 0);
    BOOST_CHECK_EQUAL(graph2.numEdges(), 0);
}

BOOST_FIXTURE_TEST_CASE(TestShapeListConstructor, ShapeListFixture)
{   
    GA ga {42};
    
    RelationGraph<> graph1(shapeList);
    RelationGraph<ShapeVertex, NoAttrib, GA> graph2(shapeList, ga);
    
    BOOST_CHECK_EQUAL(graph1.numVertices(), shapeList.size());
    BOOST_CHECK_EQUAL(graph2.numVertices(), shapeList.size());
    BOOST_CHECK_EQUAL(graph1.numEdges(), 0);
    BOOST_CHECK_EQUAL(graph2.numEdges(), 0);
}


#define CHECK_EDGE(graph, v1, v2) \
    BOOST_CHECK(graph.hasEdge(v1, v2)); \
    BOOST_CHECK_NO_THROW(graph.edge(v1, v2));

#define CHECK_NO_EDGE(graph, v1, v2) \
    BOOST_CHECK(!graph.hasEdge(v1, v2)); \
    BOOST_CHECK_THROW(graph.edge(v1, v2), std::invalid_argument);

BOOST_FIXTURE_TEST_CASE(TestEdgeOperations, ShapeListFixture)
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
    BOOST_CHECK_THROW(graph.removeEdge(graph.edge(v0, v1)), std::invalid_argument);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);
    
    // removing existing edge succeeds
    BOOST_CHECK_NO_THROW(graph.removeEdge(graph.edge(v1, v2)));
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    CHECK_NO_EDGE(graph, v1, v2);
    CHECK_EDGE(graph, v2, v1);
}


BOOST_AUTO_TEST_CASE(TestGraphAttribs)
{
    using Graph = RelationGraph<ShapeVertex, EA, GA>;
    
    Graph g1;
    
    g1.attrib().graphData = 42;
    BOOST_CHECK_EQUAL(g1.attrib().graphData, 42);
    
    Graph g2 = g1;
    BOOST_CHECK_EQUAL(g2.attrib().graphData, 42);
}


BOOST_FIXTURE_TEST_CASE(TestVertexAttribs, ShapeListFixture)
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



BOOST_FIXTURE_TEST_CASE(TestVertexAttribAccess, ShapeListFixture)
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

BOOST_FIXTURE_TEST_CASE(TestEdgeAttrib, ShapeListFixture)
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


BOOST_AUTO_TEST_SUITE_END()
