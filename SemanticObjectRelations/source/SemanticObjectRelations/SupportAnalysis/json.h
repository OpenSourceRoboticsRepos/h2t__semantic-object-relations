#pragma once

#include <VirtualRobot/Util/json/json.hpp>

#include "SupportAnalysis.h"


namespace semrel
{

    void to_json(nlohmann::json& j, const SupportGraph& graph);
    void from_json(const nlohmann::json& j, SupportGraph& graph);

    void to_json(nlohmann::json& j, const SupportVertex& vertex);
    void from_json(const nlohmann::json& j, SupportVertex& vertex);

    void to_json(nlohmann::json& j, const SupportEdge& edge);
    void from_json(const nlohmann::json& j, SupportEdge& edge);

}
