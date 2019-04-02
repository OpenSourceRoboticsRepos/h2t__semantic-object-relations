#pragma once

#include <functional>
#include <fstream>
#include <ostream>

#include <boost/algorithm/string/classification.hpp>
#include <boost/algorithm/string/split.hpp>
#include <boost/graph/graphviz.hpp>


#include "formats.h"


namespace semrel { namespace graphviz
{

    /// Indicates which files shall be generated. Can be evaluated as flags.
    enum class WriterMode
    {
        DOT = 1,     ///< Create only dot file.
        PNG = 2,     ///< Create only png file (remove dot file after creation).
        DOT_PNG = DOT | PNG, ///< Create both dot and png files.
    };
    
    // Operators for FormatMode: binary |, &; logical &&, !
    
    WriterMode operator|(WriterMode lhs, WriterMode rhs);
    WriterMode operator&(WriterMode lhs, WriterMode rhs);
    bool hasFlag(WriterMode mode, WriterMode flag);
    
    
    /**
     * @brief Class to write a graph visualization as GraphViz dot and/or png
     * format.
     *
     * Uses `boost::write_graphviz()` to write a given graph to a dot format
     * file. The `dot` system command is used to generate an image file from
     * the dot file. A mode specifies which files shall be created. If it
     * specifies that no dot file shall be created, the generated dot file
     * will be removed after creating the image file.
     * @see FormatMode
     *
     * Vertex and edge formats can be used to customize the generated dot
     * file. As specified by `boost::write_graphviz`, a vertex or edge format
     * is a functor which takes a std::ostream&, a graph instance and a
     * vertex/edge descriptor, and writes dot vertex/edge attributes to the
     * stream. They are most easily created as lambdas.
     * For example, to use a vertex attribute `name` as vertex labels and an
     * edge attribute `weight` to label edges (in the dot language):
     *
     * @code
     * // type definitions
     * struct VertexAttrib { std::string name; }
     * struct EdgeAttrib { int weight; }
     * using Graph = RelationGraph<VertexAttrib, EdgeAttrib>;
     *
     * // build Format
     * auto vertexFormat = [](std::ostream& os, const Graph& g, const Graph::Vertex& v)
     * {
     *     os << "[label=\"" << g.attrib(v).name << "\"]
     * };
     * auto edgeFormat = [](std::ostream& os, const Graph& g, const Graph::Edge& e)
     * {
     *     os << "[label=\"" << g.attrib(e).weight << "\"]
     * };
     *
     * Format<Graph> format(vertexFormat, edgeFormat);
     *
     * // ...
     *
     * Graph g;
     * // build graph ...
     *
     * format.write(g, "graph"); // write graph to "graph.dot" and "graph.png"
     * @endcode
     *
     * `filename` can be
     * (1) a base name without extension (e.g. `"my_graph"`). In this
     *     case, the dot file will be called "my_graph.dot", and the image
     *     file will be called "my_graph.png".
     * (2) a full name with arbitrary extension, e.g. `"my_graph.png"`. In
     *     this case, the dot file will be named using the base of
     *     `filename` (e.g. `"my_graph.dot"`). The image file will be
     *      named exactly `filename`, independent of its extension. Note
     *      that `dot` will always be called with the `-Tpng` option.
     *
     * @see https://www.boost.org/doc/libs/1_67_0/libs/graph/doc/write-graphviz.html
     * @see https://graphviz.gitlab.io/_pages/pdf/dotguide.pdf
     *
     * @param RelationGraphT The RelationGraph type.
     */
    template <class RelationGraphT>
    class Writer
    {
    
    public:
        using VertexDescriptor = typename RelationGraphT::VertexDescriptor;
        using EdgeDescriptor = typename RelationGraphT::EdgeDescriptor;
        using ConstVertex = typename RelationGraphT::ConstVertex;
        using ConstEdge = typename RelationGraphT::ConstEdge;
    
        using VertexFormat = graphviz::VertexFormat<RelationGraphT>;
        using EdgeFormat = graphviz::EdgeFormat<RelationGraphT>;
        using GraphFormat = graphviz::GraphFormat<RelationGraphT>;
        
        
    public:
    
        /// Construct with no-op formats.
        Writer()
        {}
    
        /// Construct with given vertex format and optional mode.
        Writer(VertexFormat vertexFormat, WriterMode mode = WriterMode::DOT_PNG) :
            vertexFormat(vertexFormat), mode(mode)
        {}
    
        /// Construct with given edge format and optional mode.
        Writer(EdgeFormat edgeFormat, WriterMode mode = WriterMode::DOT_PNG) :
            edgeFormat(edgeFormat), mode(mode)
        {}
    
        /// Construct with given vertex and edge formats and optional mode.
        Writer(VertexFormat vertexFormat, EdgeFormat edgeFormat,
               WriterMode mode = WriterMode::DOT_PNG) :
            vertexFormat(vertexFormat), edgeFormat(edgeFormat), mode(mode)
        {}
    
        /// Construct with given vertex and edge formats and optional mode.
        Writer(VertexFormat vertexFormat, const EdgeFormat edgeFormat, GraphFormat graphFormat,
               WriterMode mode = WriterMode::DOT_PNG) :
            vertexFormat(vertexFormat), edgeFormat(edgeFormat), graphFormat(graphFormat), mode(mode)
        {}
    
    
        /**
         * @brief Write visualization file(s) of the given graph.
         * @return true if successful, false otherwise (no exceptions are thrown).
         */
        bool write(const RelationGraphT& graph, const std::string& filename) const;
    
    
        /// Get the vertex format.
        VertexFormat getVertexFormat() const { return vertexFormat; }
        /// Set the vertex format.
        void setVertexFormat(VertexFormat vw) { this->vertexFormat = vw; }
        /// Get the edge format.
        EdgeFormat getEdgeFormat() const { return edgeFormat; }
        /// Set the edge format.
        void setEdgeFormat(EdgeFormat ew) { this->edgeFormat = ew; }
        /// Get the graph format.
        GraphFormat getGraphFormat() const { return graphFormat; }
        /// Set the graph format.
        void setGraphFormat(GraphFormat gw) { this->graphFormat = gw; }
        
        /// Get the mode.
        WriterMode getMode() const { return mode; }
        /// Set the mode.
        void setMode(WriterMode mode) { this->mode = mode; }
    
    
    private:
        
        /// Write graphviz attributes to os.
        static void writeAttributes(std::ostream& os, const Attributes& attribs); 
        
        /// The vertex format. No-op by default.
        VertexFormat vertexFormat = [](ConstVertex) { return Attributes(); };
        /// The edge format. No-op by default.
        EdgeFormat edgeFormat = [](ConstEdge) { return Attributes(); };
        /// The graph format. No-op by default.
        GraphFormat graphFormat = [](const RelationGraphT&) { return GraphAttributes(); };
        
        /// The mode.
        WriterMode mode = WriterMode::DOT_PNG;
        
    };
    
    template <class RelationGraphT>
    bool Writer<RelationGraphT>::write(
            const RelationGraphT& graph, const std::string& filename) const
    {
        // try to split filename on a .
        std::vector<std::string> filenameSplit;
        boost::split(filenameSplit, filename, boost::is_any_of("."));
        std::string filenameBase = filenameSplit.at(0); // works on any value of filename
    
        std::stringstream filenameDot;
        filenameDot << filenameBase << ".dot";
    
        std::stringstream filenameImg;
        if (filenameSplit.size() == 1) // no extension given
        {
            filenameImg << filenameBase << ".png";
        }
        else // extension given => use given filename
        {
            filenameImg << filename;
        }
    
        bool error = false;
        // write graph to dot file
        {
            std::ofstream dotStream(filenameDot.str());
            if (dotStream.is_open())
            {
                // bind stored formats to given graph instance
                // signature as expected by write_graphviz: vw(std::ostream&, const VertexDescriptor&)
                
                auto boundVertexFormat = [this, &graph](std::ostream& os, VertexDescriptor descriptor)
                {
                    os << vertexFormat(ConstVertex(&graph, descriptor));
                };
                auto boundEdgeFormat = [this, &graph](std::ostream& os, EdgeDescriptor descriptor)
                {
                    os << edgeFormat(ConstEdge(&graph, descriptor));
                };
                auto boundGraphFormat = [this, &graph](std::ostream& os)
                {
                    os << graphFormat(graph);
                };
                
                boost::write_graphviz(dotStream, graph, boundVertexFormat, boundEdgeFormat,
                                      boundGraphFormat);
            }
            else
            {
                error = true;
            }
            // stream is closed on end of block
        }
    
        // generate image (skip if dot file could not be written)
        if (hasFlag(mode, WriterMode::PNG) && !error)
        {
            // check whether 'dot' command is available (https://stackoverflow.com/a/40182574)
            if (system("which dot > /dev/null 2>&1") == 0)
            {
                // dot available
                std::stringstream dotCommand;
                dotCommand << "dot -Tpng " << filenameDot.str() << " -o " << filenameImg.str();
    
                // run command
                int r = system(dotCommand.str().c_str());
                if (r != 0)
                {
                    error = true;
                }
            }
            else
            {
                // dot not available
                error = true;
            }
        }
    
        if (!hasFlag(mode, WriterMode::DOT))
        {
            // remove dot file (ignore possible error)
            ::remove(filenameDot.str().c_str());
        }
    
        // for now, be silent on errors.
        // TODO: throw custom exception on error?
        return !error;
    }
    
}}

