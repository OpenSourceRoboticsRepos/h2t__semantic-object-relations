#include "shape_containers.h"


semrel::ShapeMap semrel::toShapeMap(const ShapeList& shapes)
{
    ShapeMap map;

    for (std::size_t i = 0; i < shapes.size(); ++i)
    {
        const auto& shape = shapes[i];
        if (!shape)
        {
            throw error::ObjectPointerIsNull::InShapeList(i);
        }
        map[shape->getID()] = shape.get();
    }
    return map;
}


std::ostream& semrel::operator <<(std::ostream& os, const ShapeList& shapeList)
{
    os << "ShapeList [ ";
    for (auto && shape : shapeList)
    {
        os << shape->tag() << " ";
    }
    os << "]";
    return os;
}

std::ostream& semrel::operator <<(std::ostream& os, const ShapeMap& shapeMap)
{
    os << "ShapeMap {";
    for (const auto& [id, shape] : shapeMap)
    {
        os << id << ": " << shape->tag() << ", ";
    }
    os << "}";
    return os;
}
