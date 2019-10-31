#include "AttributedGraph.h"

#include <SemanticObjectRelations/Shapes/json.h>


namespace semrel
{
    const std::string AttributedGraph::KEY_OBJECT = "object";
    const std::string AttributedGraph::KEY_TYPE_NAME = "type";

    void AttributedGraph::serializeObjects(const semrel::ShapeMap& objects)
    {
        for (auto v : vertices())
        {
            if (auto find = objects.find(v.objectID()); find != objects.end())
            {
                v.attrib().json[KEY_OBJECT] = find->second;
            }
        }
    }

    ShapeList AttributedGraph::deserializeObjects() const
    {
        ShapeList objects;
        for (auto v : vertices())
        {
            if (v.attrib().json.count(KEY_OBJECT) > 0)
            {
                objects.emplace_back(v.attrib().json.at(KEY_OBJECT).get<ShapePtr>());
            }
        }
        return objects;
    }

    std::string AttributedGraph::getTypeName() const
    {
        if (this->attrib().json.count(KEY_TYPE_NAME) > 0)
        {
            return serial::getTypeName(this->attrib().json, KEY_TYPE_NAME);
        }
        else
        {
            return "";
        }
    }

    void AttributedGraph::setTypeName(const std::string& typeName)
    {
        serial::setTypeName(this->attrib().json, KEY_TYPE_NAME, typeName);
    }

}

