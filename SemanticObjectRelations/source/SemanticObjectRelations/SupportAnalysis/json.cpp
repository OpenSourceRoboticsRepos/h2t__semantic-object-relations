#include "json.h"


void semrel::to_json(nlohmann::json& j, const SupportGraph& graph)
{
    (void) graph;
    j =
    {
        {"type", "supports"},
    };
}

void semrel::from_json(const nlohmann::json& j, SupportGraph& graph)
{
    (void) graph;
    std::string type = j.at("type").get<std::string>();
    if (type != "supports")
    {
        throw std::runtime_error("Expected a support graph but got type: " + type);
    }
}


void semrel::to_json(nlohmann::json& j, const SupportVertex& vertex)
{
    const auto& ud = vertex.ud;
    j["ud"] =
    {
        { "enabled", ud.enabled },
        { "safe", ud.safe },
        { "supportAreaRatio", ud.supportAreaRatio },
    };

    // The object data will be filled externally, see JsonShapeSerializer
}


void semrel::from_json(const nlohmann::json& j, SupportVertex& vertex)
{
    const nlohmann::json ud = j.at("ud");
    vertex.ud.enabled = ud.at("enabled").get<bool>();
    vertex.ud.safe = ud.at("safe").get<bool>();
    vertex.ud.supportAreaRatio = ud.at("supportAreaRatio").get<float>();
}

void semrel::to_json(nlohmann::json& j, const SupportEdge& edge)
{
    j =
    {
        { "verticalSeparatingPlane", edge.verticalSeparatingPlane },
        { "fromUncertaintyDetection", edge.fromUncertaintyDetection },
    };
}

void semrel::from_json(const nlohmann::json& j, SupportEdge& edge)
{
    edge.verticalSeparatingPlane = j.at("verticalSeparatingPlane");
    edge.fromUncertaintyDetection = j.at("fromUncertaintyDetection");
}
