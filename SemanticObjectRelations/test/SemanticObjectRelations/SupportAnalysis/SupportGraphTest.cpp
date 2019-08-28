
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

    std::cout << graph << std::endl;

    std::cout << graph.str() << std::endl;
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

    std::cout << "Visualizing graph: " << graph.str() << std::endl;

    SupportGraph::getGraphvizWriter().write(graph, "support_graph");
}



BOOST_AUTO_TEST_CASE(test_addVertex)
{
    BOOST_REQUIRE_GE(objects.size(), 5);

    SupportGraph graph;

    graph.addVertex(objects[0].get());
    graph.addVertex(*objects[1]);
    graph.addVertex(*objects[2].get());
    Shape& sh3 = *objects[3];
    graph.addVertex(sh3);
    Shape* sh4 = objects[5].get();
    graph.addVertex(sh4);
    graph.addVertex(nullptr);

    BOOST_CHECK_EQUAL(graph.numVertices(), 6);
}


BOOST_AUTO_TEST_SUITE_END()
