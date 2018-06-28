
#include <iostream>
#include <fstream>
#include <functional>


#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include <SemanticObjectRelations/RelationGraph/GraphvizWriter.h>
#include "../ShapeSetFactory.h"

#define BOOST_TEST_MODULE GraphVisualizationTest
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include <boost/graph/graphviz.hpp>

using namespace semrel;
using namespace std::placeholders;

struct VertexAttrib : public ShapeVertex 
{
    std::string name;
};
struct EdgeAttrib 
{
    int weight;
};

using GraphVA = RelationGraph<VertexAttrib, EdgeAttrib>;

GraphVA buildGraph() {
    
    GraphVA g(ShapeSetFactory::makeShapeSet(10));
    
    
    for (std::size_t i = 0; i < g.numVertices(); ++i)
    {
        GraphVA::Vertex v = g.vertex(i);
        g.attrib(v).name = ("ABCDEFGHIJKLMNOPQRSTUVWQXYZ")[i];
    }
    
    for (int i = 0; i < 8; ++i)
    {
        g.addEdge(g.vertex(i), g.vertex(i+2), EdgeAttrib { i*(i+2) });
    }
    
    return g;
}

void checkFileExists(const std::string& filename)
{
    std::ifstream ifs(filename);
    BOOST_CHECK_MESSAGE(ifs.good(), "File '" << filename 
                        << "' should exist, but does not.");
}
void checkFileExistsAndNotEmpty(const std::string& filename)
{
    std::ifstream ifs(filename);
    BOOST_CHECK_MESSAGE(ifs.good(), "File '" << filename 
                        << "' should exist, but does not.");
    bool empty = ifs.peek() == std::ifstream::traits_type::eof();
    BOOST_CHECK_MESSAGE(!empty, "File '" << filename 
                        << "' should not be empty, but is empty.");
}

void checkFileNotExists(const std::string& filename)
{
    std::ifstream ifs(filename);
    BOOST_CHECK_MESSAGE(!ifs.good(), "File '" << filename 
                        << "' should not exist, but does.");
}

BOOST_AUTO_TEST_CASE(TestWriteGraphviz)
{
    GraphVA g = buildGraph();
    std::cout << g.str() << std::endl;
    
    
    auto vertexWriter = [](std::ostream& os, const GraphVA& g, const GraphVA::Vertex& v)
    {
        os << "[label=\"" << g[v].name << "\"]";
    };
    auto edgeWriter = [](std::ostream& os, const GraphVA& g, const GraphVA::Edge& e)
    {
        os << "[label=\"" << g[e].weight << "\"]";
    };
    
    GraphvizWriter<GraphVA> writer(vertexWriter, edgeWriter);
    
    
    // clean up expected files
    
    std::string filenameBase = "test_graph";
    std::string filenameDot = "test_graph.dot";
    std::string filenameImg = "test_graph.png";
    
    auto cleanup = [&filenameDot,&filenameImg]() {
        ::remove(filenameDot.c_str());
        ::remove(filenameImg.c_str());
    };

    cleanup();
    
    checkFileNotExists(filenameDot);
    checkFileNotExists(filenameImg);
    
    
    std::cout << "Test default behaviour" << std::endl;
    
    // default behaviour: generate both
    writer.write(g, filenameBase);
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();

    
    std::cout << "Test DOT_PNG" << std::endl;
    
    writer.setMode(GraphvizWriterMode::DOT_PNG);
    writer.write(g, filenameBase);
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();
    
    
    std::cout << "Test PNG" << std::endl;
    
    writer.setMode(GraphvizWriterMode::PNG);
    writer.write(g, filenameBase);
    checkFileNotExists(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();
    
    
    std::cout << "Test DOT" << std::endl;
    
    writer.setMode(GraphvizWriterMode::DOT);
    writer.write(g, filenameBase);
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileNotExists(filenameImg);
    
    cleanup();
    
}


