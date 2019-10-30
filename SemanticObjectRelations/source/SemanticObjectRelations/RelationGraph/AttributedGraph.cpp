#include "AttributedGraph.h"

#include <SemanticObjectRelations/Shapes/json.h>


namespace semrel
{
    const std::string AttributedGraph::OBJECT_KEY = "object";

    void AttributedGraph::serializeObjects(const semrel::ShapeMap& objects)
    {
        for (auto v : vertices())
        {
            if (auto find = objects.find(v.objectID()); find != objects.end())
            {
                v.attrib().attributes[OBJECT_KEY] = find->second;
            }
        }
    }

    ShapeList AttributedGraph::deserializeObjects() const
    {
        ShapeList objects;
        for (auto v : vertices())
        {
            if (v.attrib().attributes.count(OBJECT_KEY) > 0)
            {
                objects.emplace_back(v.attrib().attributes.at(OBJECT_KEY).get<ShapePtr>());
            }
        }
        return objects;
    }
}


