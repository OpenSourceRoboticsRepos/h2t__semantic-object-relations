#include "ShapeMap.h"

#include "ShapeList.h"


namespace semrel
{

    template <class ShapePtrT>
    std::ostream& ostream_operator(std::ostream& os, const std::map<ShapeID, ShapePtrT>& shapeMap)
    {
        os << "ShapeMap {";
        for (const auto& [id, shape] : shapeMap)
        {
            os << id << ": " << shape->tag() << ", ";
        }
        os << "}";
        return os;
    }


    std::ostream& operator <<(std::ostream& os, const ShapePtrMap& shapeMap)
    {
        return ostream_operator(os, shapeMap);
    }

    std::ostream& operator <<(std::ostream& os, const ShapeMap& shapeMap)
    {
        return ostream_operator(os, shapeMap);
    }

    ShapePtrMap moveToShapePtrMap(ShapeList&& shapes)
    {
        ShapePtrMap map;
        for (auto&& shape : shapes)
        {
            const ShapeID id = shape->getID();
            map[id] = std::move(shape);
        }
        shapes.clear();
        return map;
    }

    ShapeMap toShapeMap(const ShapeList& shapes)
    {
        ShapeMap map;
        for (const auto& shape : shapes)
        {
            map[shape->getID()] = shape.get();
        }
        return map;
    }

    ShapeMap toShapeMap(const ShapePtrMap& shapes)
    {
        ShapeMap map;
        for (const auto& [id, shape] : shapes)
        {
            map[id] = shape.get();
        }
        return map;
    }

}
