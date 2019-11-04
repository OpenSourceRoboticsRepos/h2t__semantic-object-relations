#include "AttributedGraph.h"

#include <SemanticObjectRelations/Shapes/json.h>


namespace semrel
{
    const std::string AttributedVertex::KEY_OBJECT = "object";
    const std::string AttributedGraphAttributes::KEY_TYPE_NAME = "type";


    void AttributedVertex::setObject(const Shape& object)
    {
        json[KEY_OBJECT] = object;
    }

    ShapePtr AttributedVertex::getObject() const
    {
        return json.count(KEY_OBJECT) > 0 ? json.at(KEY_OBJECT).get<ShapePtr>() : nullptr;
    }

    void AttributedGraph::serializeObjects(const semrel::ShapeMap& objects)
    {
        for (auto v : vertices())
        {
            if (auto find = objects.find(v.objectID()); find != objects.end())
            {
                v.attrib().setObject(*find->second);
            }
        }
    }

    ShapeList AttributedGraph::deserializeObjects() const
    {
        ShapeList objects;
        for (auto v : vertices())
        {
            if (ShapePtr object = v.attrib().getObject())
            {
                objects.emplace_back(std::move(object));
            }
        }
        return objects;
    }

    std::string AttributedGraph::getTypeName() const
    {
        return this->attrib().getTypeName();
    }

    void AttributedGraph::setTypeName(const std::string& typeName)
    {
        this->attrib().setTypeName(typeName);
    }

    void AttributedGraphAttributes::setTypeName(const std::string& typeName)
    {
        serial::setTypeName(json, KEY_TYPE_NAME, typeName);
    }

    std::string AttributedGraphAttributes::getTypeName() const
    {
        return json.count(KEY_TYPE_NAME) > 0 ? serial::getTypeName(json, KEY_TYPE_NAME) : "";
    }



}

