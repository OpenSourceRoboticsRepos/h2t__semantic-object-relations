#pragma once

#include <SemanticObjectRelations/Serialization/json.h>
#include <SemanticObjectRelations/Serialization/type_name.h>

#include "RelationGraph.h"


namespace semrel
{
    // Serializers for `NoAttrib` (default edge and graph attributes) (no-op).
    void to_json(nlohmann::json& j, const NoAttrib& attrib);
    void from_json(const nlohmann::json& j, NoAttrib& attrib);


    /// Serialized vertex attributes.
    struct AttributedVertex : public semrel::ShapeVertex
    {
        nlohmann::json json;
    };

    /// Serialized edge attributes.
    struct AttributedEdge
    {
        nlohmann::json json;
    };

    /// Serialized graph attributes.
    struct AttributedGraphAttributes
    {
        nlohmann::json json;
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
        static const std::string TYPE_NAME_KEY;

    public:

        using RelationGraph::RelationGraph;

        /// Serialize `graph` into `*this`.
        template <class GraphT>
        void fromGraph(const GraphT& graph);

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
        result.attrib().json = input.attrib();
        serial::setTypeName(result.attrib().json, AttributedGraph::TYPE_NAME_KEY, serial::getTypeName(input));

        std::map<typename GraphT::VertexDescriptor, AttributedGraph::VertexDescriptor> input2result;

        for (auto inputVertex : input.vertices())
        {
            // Add vertex.
            AttributedGraph::Vertex resultVertex = result.addVertex(inputVertex.objectID());
            // Serialize vertex attributes.
            resultVertex.attrib().json = inputVertex.attrib();
            // Store new vertex descriptor.
            input2result.emplace(inputVertex.descriptor(), resultVertex.descriptor());
        }

        for (auto edge : input.edges())
        {
            // Find vertex descriptors.
            auto sourceDesc = input2result.at(edge.sourceDescriptor());
            auto targetDesc = input2result.at(edge.targetDescriptor());
            // Add edge.
            AttributedGraph::Edge resultEdge = result.addEdge(sourceDesc, targetDesc);
            // Serialize edge attributes.
            resultEdge.attrib().json = edge.attrib();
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
    AttributedGraph toAttributedGraph(const RelationGraph<VA, EA, GA>& graph, const ShapeMap& objects)
    {
        AttributedGraph result;
        toAttributedGraph(result, graph);
        result.serializeObjects(objects);
        return result;
    }


    template <typename VA, typename EA, typename GA>
    void fromAttributedGraph(const AttributedGraph& input, RelationGraph<VA, EA, GA>& result)
    {
        using GraphT = RelationGraph<VA, EA, GA>;

        if (input.attrib().json.count(AttributedGraph::TYPE_NAME_KEY) > 0)
        {
            const std::string typeName = serial::getTypeName(input.attrib().json, AttributedGraph::TYPE_NAME_KEY);
            if (typeName != serial::getTypeName(result))
            {
                throw error::TypeNameMismatch(typeName, serial::getTypeName(result));
            }
        }

        // Deserialize graph attributes.
        result.attrib() = input.attrib().json.get<GA>();

        std::map<AttributedGraph::VertexDescriptor,
                typename GraphT::VertexDescriptor> input2result;

        for (auto inputVertex : input.vertices())
        {
            typename GraphT::Vertex resultVertex = result.addVertex(
                        inputVertex.objectID(), inputVertex.attrib().json.get<VA>());

            input2result.emplace(inputVertex.descriptor(), resultVertex.descriptor());
        }

        for (auto edge : input.edges())
        {
            auto sourceDesc = input2result.at(edge.sourceDescriptor());
            auto targetDesc = input2result.at(edge.targetDescriptor());

            result.addEdge(sourceDesc, targetDesc, edge.attrib().json.get<EA>());
        }
    }

    template <class GraphT>
    GraphT fromAttributedGraph(const AttributedGraph& input)
    {
        GraphT result;
        fromAttributedGraph(input, result);
        return result;
    }


    template <class GraphT>
    void AttributedGraph::fromGraph(const GraphT& graph)
    {
        toAttributedGraph(*this, graph);
    }

    template <class GraphT>
    GraphT AttributedGraph::toGraph() const
    {
        return fromAttributedGraph<GraphT>(*this);
    }

}
