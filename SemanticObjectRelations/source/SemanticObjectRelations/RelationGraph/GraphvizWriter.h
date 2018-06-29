#pragma once

#include <boost/graph/graphviz.hpp>

#include <functional>
#include <string>
#include <ostream>
#include <fstream>


namespace semrel {

    /// Indicates which files shall be generated. Can be evaluated as flags.
    enum class GraphvizWriterMode
    {
        DOT = 1,     ///< Create only dot file.
        PNG = 2,     ///< Create only png file (remove dot file after creation).
        DOT_PNG = DOT | PNG, ///< Create both dot and png files.
    };
    
    // Operators for GraphvizWriterMode: binary |, &; logical &&, !
    
    GraphvizWriterMode operator|(GraphvizWriterMode lhs, GraphvizWriterMode rhs);
    GraphvizWriterMode operator&(GraphvizWriterMode lhs, GraphvizWriterMode rhs);
    bool operator&&(GraphvizWriterMode lhs, bool rhs);
    bool operator&&(bool lhs, GraphvizWriterMode rhs);
    bool operator!(GraphvizWriterMode m);
    
    


    /**
     * @brief Class to write a graph visualization as GraphViz dot and/or png
     * format.
     * 
     * Uses `boost::write_graphviz()` to write a given graph to a dot format
     * file. The `dot` system command is used to generate an image file from 
     * the dot file. A mode specifies which files shall be created. If it 
     * specifies that no dot file shall be created, the generated dot file
     * will be removed after creating the image file.
     * @see GraphvizWriterMode.
     * 
     * Vertex and edge writers can be used to customize the generated dot 
     * file. As specified by `boost::write_graphviz`, a vertex or edge writer 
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
     * // build GraphvizWriter
     * auto vertexWriter = [](std::ostream& os, const Graph& g, const Graph::Vertex& v)
     * {
     *     os << "[label=\"" << g.attrib(v).name << "\"]
     * };
     * auto edgeWriter = [](std::ostream& os, const Graph& g, const Graph::Edge& e)
     * {
     *     os << "[label=\"" << g.attrib(e).weight << "\"]
     * };
     * 
     * GraphvizWriter<Graph> writer(vertexWriter, edgeWriter);
     * 
     * // ...
     * 
     * Graph g; 
     * // build graph ...
     * 
     * writer.write(g, "graph"); // write graph to "graph.dot" and "graph.png"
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
    class GraphvizWriter
    {
        
    public:
        
        
        /// Graphviz vertex writer. Takes ostream, graph and vertex descriptor.
        using VizVertexWriter = typename std::function<void(std::ostream&, 
                                                            const RelationGraphT&, 
                                                            const typename RelationGraphT::Vertex&)>;
        /// Graphviz edge writer. Takes ostream, graph and edge descriptor.
        using VizEdgeWriter = typename std::function<void(std::ostream&,
                                                          const RelationGraphT&, 
                                                          const typename RelationGraphT::Edge&)>;
        /// Graphviz graph writer. Takes ostream and graph.
        using VizGraphWriter = typename std::function<void(std::ostream&, 
                                                           const RelationGraphT&)>;
        
        
    public:
        
        /// Construct with no-op writers.
        GraphvizWriter() 
        {}
        
        /// Construct with given vertex writer and optional mode.
        GraphvizWriter(const VizVertexWriter& vertexWriter, 
                       GraphvizWriterMode mode = GraphvizWriterMode::DOT_PNG) : 
            vertexWriter(vertexWriter), mode(mode) 
        {}
        
        /// Construct with given edge writer and optional mode.
        GraphvizWriter(const VizEdgeWriter& edgeWriter, 
                       GraphvizWriterMode mode = GraphvizWriterMode::DOT_PNG) :
            edgeWriter(edgeWriter), mode(mode) 
        {}
        
        /// Construct with given vertex and edge writers and optional mode.
        GraphvizWriter(const VizVertexWriter& vertexWriter, 
                       const VizEdgeWriter& edgeWriter,
                       GraphvizWriterMode mode = GraphvizWriterMode::DOT_PNG) :
            vertexWriter(vertexWriter), edgeWriter(edgeWriter), mode(mode) 
        {}
        
        /// Construct with given vertex and edge writers and optional mode.
        GraphvizWriter(const VizVertexWriter& vertexWriter, 
                       const VizEdgeWriter& edgeWriter,
                       const VizGraphWriter& graphWriter,
                       GraphvizWriterMode mode = GraphvizWriterMode::DOT_PNG) :
            vertexWriter(vertexWriter), edgeWriter(edgeWriter), graphWriter(graphWriter), mode(mode) 
        {}
        
        
        /// Write visualization file(s) of the given graph.
        void write(const RelationGraphT& graph, const std::string& filename) const;
        
        
        /// Set the vertex writer.
        void setVertexWriter(const VizVertexWriter& vw) { this->vertexWriter = vw; }
        /// Set the edge writer.
        void setEdgeWriter(const VizEdgeWriter& ew) { this->edgeWriter = ew; }
        /// Set the graph writer.
        void setGraphWriter(const VizGraphWriter& gw) { this->graphWriter = gw; }
        /// Set the mode.
        void setMode(GraphvizWriterMode mode) { this->mode = mode; }
        
        
    private:
        
        /// Splits a string at the given delimiter.
        static std::vector<std::string> split(const std::string& str, char delim)
        {
            std::vector<std::string> items;
            std::stringstream ss(str);
            std::string item;
            while (std::getline(ss, item, delim))
            {
                items.push_back(item);
            }
            return items;
        }
        
        
        /// The vertex writer. No-op by default.
        VizVertexWriter vertexWriter = [](std::ostream&, const RelationGraphT&, const typename RelationGraphT::Vertex&) {};
        /// The edge writer. No-op by default.
        VizEdgeWriter edgeWriter = [](std::ostream&, const RelationGraphT&, const typename RelationGraphT::Edge&) {};
        /// The graph writer. No-op by default.
        VizGraphWriter graphWriter = [](std::ostream&, const RelationGraphT&) { };
        /// The mode.
        GraphvizWriterMode mode = GraphvizWriterMode::DOT_PNG;
        
    };
    
    
    template <class RelationGraphT>
    void GraphvizWriter<RelationGraphT>::write(
            const RelationGraphT& graph, const std::string& filename) const
    {
        // try to split filename on a .
        std::vector<std::string> filenameSplit = split(filename, '.');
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
                // bind stored writers to given graph instance
                // signature as expected by write_graphviz: vw(std::ostream&, const Vertex&)
                
                auto boundVertexWriter = std::bind(vertexWriter, 
                                                   std::placeholders::_1, graph, std::placeholders::_2);
                auto boundEdgeWriter = std::bind(edgeWriter, 
                                                 std::placeholders::_1, graph, std::placeholders::_2);
                auto boundGraphWriter = std::bind(graphWriter, 
                                                  std::placeholders::_1, graph);

                boost::write_graphviz(dotStream, graph, 
                                      boundVertexWriter, boundEdgeWriter, boundGraphWriter);
            }
            else
            {
                error = true;
            }
            // stream is closed on end of block
        }

        // generate image (skip if dot file could not be written)
        if ((mode & GraphvizWriterMode::PNG) && !error)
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
        
        if (!(mode & GraphvizWriterMode::DOT))
        {
            // remove dot file (ignore possible error)
            ::remove(filenameDot.str().c_str());
        }
        
        // for now, be silent on errors. 
        // TODO: throw custom exception on error?
    }
    
}
