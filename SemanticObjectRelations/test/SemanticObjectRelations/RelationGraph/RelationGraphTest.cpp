
#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/Shapes/Shapes.h>

#include "../ShapeSetFactory.h"

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;


struct VA : public ShapeVertex
{
    int data;
};
struct EA
{
    int edgeData;
};

BOOST_AUTO_TEST_SUITE(RelationGraphTest)

BOOST_AUTO_TEST_CASE(TestRelationGraphConstructors)
{
    RelationGraph<> graph;
    
    BOOST_CHECK_EQUAL(graph.numVertices(), 0);
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);
    
    
    ShapeList shapeSet(test::makeShapeList(5));
    
    graph = RelationGraph<>(shapeSet);
    BOOST_CHECK_EQUAL(graph.numVertices(), 5);
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);
}


BOOST_AUTO_TEST_CASE(TestRelationGraphNodeP)
{
    using GraphVA = RelationGraph<VA>;
    using Vertex = GraphVA::Vertex;
    using Edge = GraphVA::Edge;
    
    
    ShapeList shapeSet(test::makeShapeList(5));
    
    GraphVA graph(shapeSet);
    
    BOOST_CHECK_EQUAL(graph.numVertices(), 5);
    BOOST_CHECK_EQUAL(graph.numEdges(), 0);
    
    std::size_t data = 0;
    for (Vertex v : graph.vertices())
    {
        v.attrib().data = data;
        data++;
    }
    
    data = 0;
    for (Vertex v : graph.vertices())
    {
        BOOST_CHECK_EQUAL(v.attrib().data, data);
        data++;
    }
    
    
    Vertex v0 = graph.vertex(0);
    Vertex v1 = graph.vertex(1);
    Vertex v2 = graph.vertex(2);
    
    graph.addEdge(v0, v1);
    
    BOOST_CHECK(graph.hasEdge(v0, v1));
    BOOST_CHECK(!graph.hasEdge(v1, v0));
    
    Edge e = graph.edge(v0, v1);
    BOOST_CHECK_EQUAL(e.source().descriptor, v0.descriptor);
    BOOST_CHECK_EQUAL(e.target().descriptor, v1.descriptor);
    
    BOOST_CHECK(!graph.hasEdge(v1, v2));
    BOOST_CHECK_THROW(graph.edge(v1, v2), std::invalid_argument);

    BOOST_CHECK_NO_THROW(graph.removeEdge(graph.edge(v0, v1)));
    BOOST_CHECK(!graph.hasEdge(v0, v1));
    BOOST_CHECK_THROW(graph.edge(v0, v1), std::invalid_argument);
    
    std::cout << graph << std::endl;
    
}


BOOST_AUTO_TEST_CASE(TestAttributeAccess)
{
    using Graph = RelationGraph<ShapeVertex, EA>;
    
    Shape* box1 = new Box(ShapeID(3));
    Shape* box2 = new Box(ShapeID(1));
    ShapeList shapeSet;
    shapeSet.emplace_back(box1);
    shapeSet.emplace_back(box2);

    
    Graph graph(shapeSet);
    
    Graph::Vertex v1 = graph.vertex(box1->getID());
    Graph::Vertex v2 = graph.vertex(box2->getID());
    ShapeID id1 = box1->getID();
    ShapeID id2 = box2->getID();
    
    
    graph.addEdge(v1.descriptor, v2.descriptor);
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    graph.addEdge(v1.descriptor, v2.descriptor);
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    graph.addEdge(id1, id2);
    BOOST_CHECK_EQUAL(graph.numEdges(), 1);
    
    graph.addEdge(id2, id1);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);
    
    graph.addEdge(v2.descriptor, v1.descriptor);
    BOOST_CHECK_EQUAL(graph.numEdges(), 2);
    
    
    std::cout << graph << std::endl;
            
    // check object
    BOOST_CHECK_EQUAL(&v1.object(), box1);
    BOOST_CHECK_EQUAL(&v2.object(), box2);
    
    // check object
    BOOST_CHECK_EQUAL(&graph.vertex(id1).object(), box1);
    BOOST_CHECK_EQUAL(&graph.vertex(id2).object(), box2);
    
    // check object
    BOOST_CHECK_EQUAL(&graph.vertex(box1->getID()).object(), box1);
    BOOST_CHECK_EQUAL(&graph.vertex(box2->getID()).object(), box2);
    
    
    // check vertex-based attrib
    BOOST_CHECK_EQUAL(v1.attrib().object, box1);
    BOOST_CHECK_EQUAL(v2.attrib().object, box2);
    
    // check id-based attrib
    BOOST_CHECK_EQUAL(graph.vertex(id1).attrib().object, box1);
    BOOST_CHECK_EQUAL(graph.vertex(id2).attrib().object, box2);
    
    // check id-based attrib without explicit variable storage
    BOOST_CHECK_EQUAL(graph.vertex(box1->getID()).attrib().object, box1);
    BOOST_CHECK_EQUAL(graph.vertex(box2->getID()).attrib().object, box2);
    
    // check vertex-based operator []
    BOOST_CHECK_EQUAL(graph[v1.descriptor].object, box1);
    BOOST_CHECK_EQUAL(graph[v2.descriptor].object, box2);
    
    // check id-based operator []
    BOOST_CHECK_EQUAL(graph[box1->getID()].object, box1);
    BOOST_CHECK_EQUAL(graph[box2->getID()].object, box2);
    
}

BOOST_AUTO_TEST_SUITE_END()
