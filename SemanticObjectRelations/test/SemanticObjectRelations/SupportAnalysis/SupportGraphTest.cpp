
#include <SemanticObjectRelations/SupportAnalysis/SupportGraph.h>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;


struct Fixture
{
    ShapeList objects;

    Fixture()
    {
        objects.emplace_back(new Box(ShapeID(0)));
        objects.emplace_back(new Box(ShapeID(1)));
        objects.emplace_back(new Box(ShapeID(4)));
        objects.emplace_back(new Box(ShapeID(10)));
        objects.emplace_back(new Box(ShapeID(6)));
    }
};


BOOST_FIXTURE_TEST_SUITE(SupportGraphTest, Fixture)


BOOST_AUTO_TEST_CASE(TestSupportGraphStringOutput)
{
    SupportGraph graph(objects);

    graph.addEdge(graph.vertex(0), graph.vertex(1));
    graph.addEdge(graph.vertex(0), graph.vertex(2));
    graph.addEdge(graph.vertex(3), graph.vertex(0));

    graph.edge(graph.vertex(0), graph.vertex(2)).attrib().verticalSeparatingPlane = true;
    graph.edge(graph.vertex(0), graph.vertex(2)).attrib().fromUncertaintyDetection = false;

    BOOST_TEST_MESSAGE(graph);
    BOOST_TEST_MESSAGE(graph.str());
}


BOOST_AUTO_TEST_CASE(TestSupportGraphVisualization)
{
    SupportGraph graph(objects);

    SupportEdge se;
    graph.addEdge(graph.vertex(0), graph.vertex(1), se);

    se.fromUncertaintyDetection = true;
    graph.addEdge(graph.vertex(0), graph.vertex(2), se);

    se.verticalSeparatingPlane = true;
    graph.addEdge(graph.vertex(0), graph.vertex(3), se);

    se.fromUncertaintyDetection = false;
    graph.addEdge(graph.vertex(0), graph.vertex(4), se);

    BOOST_TEST_MESSAGE("Visualizing graph: " << graph.str());

    SupportGraph::getGraphvizWriter().write(graph, "support_graph");
}



BOOST_AUTO_TEST_CASE(test_addVertex)
{
    BOOST_REQUIRE_GE(objects.size(), 4);

    SupportGraph graph;
    BOOST_CHECK_EQUAL(graph.numVertices(), 0);

    graph.addVertex(*objects[1]);
    BOOST_CHECK_EQUAL(graph.numVertices(), 1);

    graph.addVertex(*objects[2].get());
    BOOST_CHECK_EQUAL(graph.numVertices(), 2);

    Shape& sh3 = *objects[3];
    graph.addVertex(sh3);
    BOOST_CHECK_EQUAL(graph.numVertices(), 3);
}


BOOST_AUTO_TEST_SUITE_END()
