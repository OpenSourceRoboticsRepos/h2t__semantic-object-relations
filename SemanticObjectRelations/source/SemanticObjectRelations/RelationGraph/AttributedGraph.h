#pragma once

#include <VirtualRobot/Util/json.h>

#include "RelationGraph.h"


namespace semrel
{
    // Serializers for `NoAttrib` (default edge and graph attributes) (no-op).
    void to_json(nlohmann::json& j, const NoAttrib& attrib);
    void from_json(const nlohmann::json& j, NoAttrib& attrib);


    /// Serialized vertex attributes.
    struct AttributedVertex : public semrel::ShapeVertex
    {
        nlohmann::json attributes;
    };

    /// Serialized edge attributes.
    struct AttributedEdge
    {
        nlohmann::json attributes;
    };

    /// Serialized graph attributes.
    struct AttributedGraphAttributes
    {
        nlohmann::json attributes;
    };

    /**
     * @brief A RelationGraph with serialized attributes in JSON format.
     */
    class AttributedGraph :
            public semrel::RelationGraph<AttributedVertex, AttributedEdge, AttributedGraphAttributes>
    {
    public:

        /// Key where object information is stored.
        static const std::string OBJECT_KEY;

    public:

        using RelationGraph::RelationGraph;

        /// Construct an `AttributedGraph` by serializing `graph`.
        template <typename VA, typename EA, typename GA>
        AttributedGraph(const RelationGraph<VA, EA, GA>& graph);

        /// Serialize `graph` into `*this`.
        template <class GraphT>
        void fromGraph(const GraphT& graph) const;

        /// Deserialize `*this` into a `GraphT`.
        template <class GraphT>
        GraphT toGraph() const;


        /// Write object information into vertex attributes (according to vertices' object IDs).
        void serializeObjects(const ShapeMap& objects);
        /// Read objects from vertex attributes (if vertices contain object information).
        ShapeList deserializeObjects() const;

    };


    template <typename VA, typename EA, typename GA>
    void toAttributedGraph(AttributedGraph& result, const RelationGraph<VA, EA, GA>& input)
    {
        using GraphT = RelationGraph<VA, EA, GA>;

        // Serialize graph attributes.
        result.attrib().attributes = input.attrib();

        std::map<typename GraphT::Vertex::Descriptor,
                AttributedGraph::Vertex::Descriptor> desc2desc;

        for (auto inputVertex : input.vertices())
        {
            // Add vertex.
            AttributedGraph::Vertex resultVertex = result.addVertex(inputVertex.objectID());
            // Serialize vertex attributes.
            resultVertex.attrib().attributes = inputVertex.attrib();
            // Store new vertex descriptor.
            desc2desc.emplace(inputVertex.descriptor(), resultVertex.descriptor());
        }

        for (auto edge : input.edges())
        {
            auto sourceDesc = desc2desc.at(edge.sourceDescriptor());
            auto targetDesc = desc2desc.at(edge.targetDescriptor());

            // Add edge.
            AttributedGraph::Edge resultEdge = result.addEdge(sourceDesc, targetDesc);
            // Serialize edge attributes.
            resultEdge.attrib().attributes = edge.attrib();
        }
    }



    template <typename VA, typename EA, typename GA>
    AttributedGraph toAttributedGraph(const RelationGraph<VA, EA, GA>& input)
    {
        AttributedGraph result;
        toAttributedGraph(result, input);
        return result;
    }

    template <typename VA, typename EA, typename GA>
    void fromAttributedGraph(const AttributedGraph& input, RelationGraph<VA, EA, GA>& result)
    {
        using GraphT = RelationGraph<VA, EA, GA>;

        // Deserialize graph attributes.
        result.attrib() = input.attrib().attributes.get<GA>();

        std::map<AttributedGraph::VertexDescriptor,
                typename GraphT::VertexDescriptor> input2result;

        for (auto inputVertex : input.vertices())
        {
            typename GraphT::Vertex resultVertex = result.addVertex(
                        inputVertex.objectID(), inputVertex.attrib().attributes.get<VA>());

            input2result.emplace(inputVertex.descriptor(), resultVertex.descriptor());
        }

        for (auto edge : input.edges())
        {
            auto sourceDesc = input2result.at(edge.sourceDescriptor());
            auto targetDesc = input2result.at(edge.targetDescriptor());

            result.addEdge(sourceDesc, targetDesc, edge.attrib().attributes.get<EA>());
        }
    }

    template <class GraphT>
    GraphT fromAttributedGraph(const AttributedGraph& input)
    {
        GraphT result;
        fromAttributedGraph(input, result);
        return result;
    }


    template <typename VA, typename EA, typename GA>
    AttributedGraph::AttributedGraph(const RelationGraph<VA, EA, GA>& graph)
    {
        fromGraph(graph);
    }

    template <class GraphT>
    void AttributedGraph::fromGraph(const GraphT& graph) const
    {
        toAttributedGraph(*this, graph);
    }

    template <class GraphT>
    GraphT AttributedGraph::toGraph() const
    {
        return fromAttributedGraph<GraphT>(*this);
    }

}
