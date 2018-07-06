
#include <SemanticObjectRelations/SupportAnalysis/SupportGraph.h>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;

ShapeList makeShapeSet()
{
    ShapeList shapeSet;
    shapeSet.emplace_back(new Box(ShapeID(0)));
    shapeSet.emplace_back(new Box(ShapeID(1)));
    shapeSet.emplace_back(new Box(ShapeID(4)));
    shapeSet.emplace_back(new Box(ShapeID(10)));
    shapeSet.emplace_back(new Box(ShapeID(6)));
    return shapeSet;
}

BOOST_AUTO_TEST_SUITE(SupportGraphTest)

BOOST_AUTO_TEST_CASE(TestSupportGraphStringOutput)
{
    ShapeList objects = makeShapeSet();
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
    ShapeList objects = makeShapeSet();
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



BOOST_AUTO_TEST_CASE(TestTransposeGraph)
{

    
}

BOOST_AUTO_TEST_SUITE_END()
