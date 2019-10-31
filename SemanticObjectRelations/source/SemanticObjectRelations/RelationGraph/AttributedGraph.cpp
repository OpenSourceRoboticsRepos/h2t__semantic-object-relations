#include "AttributedGraph.h"

#include <SemanticObjectRelations/Shapes/json.h>


namespace semrel
{
    const std::string AttributedGraph::OBJECT_KEY = "object";
    const std::string AttributedGraph::TYPE_NAME_KEY = "__type__";

    void AttributedGraph::serializeObjects(const semrel::ShapeMap& objects)
    {
        for (auto v : vertices())
        {
            if (auto find = objects.find(v.objectID()); find != objects.end())
            {
                v.attrib().json[OBJECT_KEY] = find->second;
            }
        }
    }

    ShapeList AttributedGraph::deserializeObjects() const
    {
        ShapeList objects;
        for (auto v : vertices())
        {
            if (v.attrib().json.count(OBJECT_KEY) > 0)
            {
                objects.emplace_back(v.attrib().json.at(OBJECT_KEY).get<ShapePtr>());
            }
        }
        return objects;
    }

    void to_json(nlohmann::json& j, const NoAttrib&)
    {
        // Just make sure j is a valid json object.
        j = nlohmann::json::object();
    }

    void from_json(const nlohmann::json&, NoAttrib&)
    {
        // Nothing to do.
    }

}


