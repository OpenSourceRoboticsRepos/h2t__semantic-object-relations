#include "shape_containers.h"


semrel::ShapeMap semrel::toShapeMap(const ShapeList& shapes)
{
    ShapeMap map;
    for (const auto& shape : shapes)
    {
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
