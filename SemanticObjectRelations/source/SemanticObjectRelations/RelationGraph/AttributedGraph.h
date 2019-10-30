#pragma once

#include <VirtualRobot/Util/json.h>

#include "RelationGraph.h"


namespace semrel
{

    // Should we derive from ShapeVertex if we do not use the object pointer?
    struct AttributedVertex : semrel::ShapeVertex
    {
        nlohmann::json attributes;
    };

    struct AttributedEdge
    {
        nlohmann::json attributes;
    };

    class AttributedGraph : public semrel::RelationGraph<AttributedVertex, AttributedEdge>
    {
    public:
        using RelationGraph::RelationGraph;

        nlohmann::json attributes;

        std::string strVertex(ConstVertex v) const override
        {
            std::stringstream ss;
            ss << v.descriptor();
            return ss.str();
        }
        std::string strEdge(ConstEdge e) const override
        {
            auto sourceDesc = e.source().descriptor();
            auto targetDesc = e.target().descriptor();
            std::stringstream ss;
            ss << sourceDesc << " -> " << targetDesc;
            return ss.str();
        }
    };












#if 0


    template <typename GraphT>
    AttributedGraph toAttributedGraph(GraphT const& input,
            JsonShapeSerializer const& serializer)
    {
        semantic::AttributedGraph result;
        result.attributes = input;

        std::map<typename GraphT::Vertex::Descriptor,
            semantic::AttributedGraph::Vertex::Descriptor> desc2desc;
        for (auto vertex : input.vertices())
        {
            semantic::AttributedVertex resultVertex;
            resultVertex.attributes = vertex.attrib();
            // Object serialization is decoupled
            serializer.toJson(vertex.object(), resultVertex.attributes["object"]);
            resultVertex.object = vertex.attrib().object;
            auto resultDesc = boost::add_vertex(resultVertex, result);

            desc2desc.emplace(vertex.descriptor(), resultDesc);
        }

        for (auto edge : input.edges())
        {
            semantic::AttributedEdge resultEdge;
            resultEdge.attributes = edge.attrib();

            auto sourceDesc = desc2desc.at(edge.sourceDescriptor());
            auto targetDesc = desc2desc.at(edge.targetDescriptor());
            boost::add_edge(sourceDesc, targetDesc, resultEdge, result);
        }

        return result;
    }

    template <typename GraphT>
    struct ShapesAndGraph
    {
        GraphT graph;
        semrel::ShapeList shapes;
    };

    template <typename GraphT>
    inline ShapesAndGraph<GraphT> fromAttributedGraph(AttributedGraph const& input,
            JsonShapeSerializer const& serializer)
    {
        ShapesAndGraph<GraphT> result;
        result.graph = input.attributes.get<GraphT>();

        std::map<AttributedGraph::VertexDescriptor,
            typename GraphT::VertexDescriptor> input2result;
        for (auto vertex : input.vertices())
        {
            using VertexT = typename GraphT::VertexAttrib;
            auto& attrs = vertex.attrib().attributes;
            VertexT resultVertex = attrs.get<VertexT>();

            // Deserialize the shape object
            auto j_object = attrs.find("object");
            if (j_object != attrs.end())
            {
                semrel::ShapePtr shape = serializer.fromJson(*j_object);
                resultVertex.object = shape.get();
                result.shapes.push_back(std::move(shape));
            }
            else
            {
                resultVertex.object = nullptr;
            }

            auto vertexDesc = boost::add_vertex(resultVertex, result.graph);
            input2result.emplace(vertex.descriptor(), vertexDesc);
        }

        for (auto edge : input.edges())
        {
            using EdgeT = typename GraphT::EdgeAttrib;
            EdgeT resultEdge = edge.attrib().attributes.get<EdgeT>();

            auto sourceDesc = input2result.at(edge.sourceDescriptor());
            auto targetDesc = input2result.at(edge.targetDescriptor());
            boost::add_edge(sourceDesc, targetDesc, resultEdge, result.graph);
        }

        return result;
    }
#endif
}
