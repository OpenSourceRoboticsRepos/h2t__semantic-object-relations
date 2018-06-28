
#include <SemanticObjectRelations/SupportAnalysis/SupportGraph.h>

#define BOOST_TEST_MODULE SupportGraphTest
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;

ShapeSet makeShapeSet()
{
    ShapeSet shapeSet;
    shapeSet.insert(std::make_shared<Box>(ShapeID(0)));
    shapeSet.insert(std::make_shared<Box>(ShapeID(1)));
    shapeSet.insert(std::make_shared<Box>(ShapeID(4)));
    shapeSet.insert(std::make_shared<Box>(ShapeID(10)));
    shapeSet.insert(std::make_shared<Box>(ShapeID(6)));
    return shapeSet;
}

BOOST_AUTO_TEST_CASE(TestSupportGraphStringOutput)
{
    SupportGraph graph(makeShapeSet());

    graph.addEdge(graph.vertex(0), graph.vertex(1));
    graph.addEdge(graph.vertex(0), graph.vertex(2));
    graph.addEdge(graph.vertex(3), graph.vertex(0));
    
    graph.attrib(graph.vertex(0), graph.vertex(2)).verticalSeparatingPlane = true;
    graph.attrib(graph.vertex(0), graph.vertex(2)).fromUncertaintyDetection = false;
    
    std::cout << graph << std::endl;
    
    std::cout << graph.str() << std::endl;
}


BOOST_AUTO_TEST_CASE(TestSupportGraphVisualization)
{
    SupportGraph graph(makeShapeSet());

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
