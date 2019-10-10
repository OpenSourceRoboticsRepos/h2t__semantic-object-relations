#include "ShapeMap.h"

#include "ShapeList.h"


namespace semrel
{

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

    template<>
    Shape* get_ptr<std::unique_ptr<Shape>>(std::unique_ptr<Shape>& ptr)
    {
        return ptr.get();
    }

    template<>
    const Shape* get_ptr<std::unique_ptr<Shape>>(const std::unique_ptr<Shape>& ptr)
    {
        return ptr.get();
    }

}
