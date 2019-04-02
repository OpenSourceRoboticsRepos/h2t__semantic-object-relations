#include <fstream>
#include <iostream>

#include <boost/filesystem/operations.hpp>
#include <boost/graph/graphviz.hpp>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>


#include <SemanticObjectRelations/RelationGraph/graphviz.h>
#include <SemanticObjectRelations/RelationGraph/RelationGraph.h>
#include "../ShapeSetFactory.h"


using namespace semrel;
namespace fs = boost::filesystem;

struct VertexAttrib : public ShapeVertex 
{
    std::string name;
};
struct EdgeAttrib 
{
    std::size_t weight;
};

using GraphVA = RelationGraph<VertexAttrib, EdgeAttrib>;

GraphVA buildGraph(ShapeList const& objects)
{
    GraphVA g(objects);
    
    
    for (std::size_t i = 0; i < g.numVertices(); ++i)
    {
        GraphVA::Vertex v = g.vertex(i);
        v.attrib().name = ("ABCDEFGHIJKLMNOPQRSTUVWQXYZ")[i];
    }
    
    for (std::size_t i = 0; i < 8; ++i)
    {
        g.addEdge(g.vertex(i), g.vertex(i+2), EdgeAttrib { i*(i+2) });
    }
    
    return g;
}

void checkFileExists(const std::string& filename)
{
    BOOST_CHECK_MESSAGE(fs::is_regular_file(filename),
                        "File '" << filename << "' should exist, but does not.");
}
void checkFileExistsAndNotEmpty(const std::string& filename)
{
    BOOST_CHECK_MESSAGE(fs::is_regular_file(filename),
                        "File '" << filename << "' should exist, but does not.");
    std::ifstream ifs(filename);
    const bool empty = ifs.peek() == std::ifstream::traits_type::eof();
    BOOST_CHECK_MESSAGE(!empty,
                        "File '" << filename << "' should not be empty, but is empty.");
}

void checkFileNotExists(const std::string& filename)
{
    BOOST_CHECK_MESSAGE(!fs::is_regular_file(filename),
                        "File '" << filename << "' should not exist, but does.");
}

BOOST_AUTO_TEST_SUITE(GraphVisualizationTest)

BOOST_AUTO_TEST_CASE(TestWriteGraphviz)
{
    ShapeList objects = test::makeShapeList(10);
    GraphVA g = buildGraph(objects);
    BOOST_TEST_MESSAGE(g.str());
    
    
    auto vertexWriter = [](GraphVA::ConstVertex v)
    {
        return graphviz::Attributes{{ "label", v.attrib().name }};
    };
    auto edgeWriter = [](GraphVA::ConstEdge e)
    {
        return graphviz::Attributes{{ "label", std::to_string(e.attrib().weight) }};
    };
    
    graphviz::Writer<GraphVA> writer(vertexWriter, edgeWriter);
    
    
    // clean up expected files
    
    static const std::string filenameBase = "test_graph";
    static const std::string filenameDot = "test_graph.dot";
    static const std::string filenameImg = "test_graph.png";
    
    auto cleanup = []() {
        fs::remove(filenameDot);
        fs::remove(filenameImg);
    };

    cleanup();
    
    checkFileNotExists(filenameDot);
    checkFileNotExists(filenameImg);
    
    BOOST_TEST_MESSAGE("Test default behaviour");
    
    // default behaviour: generate both
    BOOST_CHECK(writer.write(g, filenameBase));
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();

    
    BOOST_TEST_MESSAGE("Test DOT_PNG");
    
    writer.setMode(graphviz::WriterMode::DOT_PNG);
    BOOST_CHECK(writer.write(g, filenameBase));
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();
    
    
    BOOST_TEST_MESSAGE("Test PNG");
    
    writer.setMode(graphviz::WriterMode::PNG);
    BOOST_CHECK(writer.write(g, filenameBase));
    checkFileNotExists(filenameDot);
    checkFileExistsAndNotEmpty(filenameImg);
    
    cleanup();
    
    
    BOOST_TEST_MESSAGE("Test DOT");
    
    writer.setMode(graphviz::WriterMode::DOT);
    BOOST_CHECK(writer.write(g, filenameBase));
    checkFileExistsAndNotEmpty(filenameDot);
    checkFileNotExists(filenameImg);
    
    cleanup();
    
}

BOOST_AUTO_TEST_SUITE_END()
