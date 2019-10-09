#include "ShapeList.h"

namespace semrel
{

    bool ShapeList::containsShapeID(ShapeID id) const
    {
        return findShapeByID(id) != nullptr;
    }


    Shape* ShapeList::findShapeByID(ShapeID id)
    {
        for (auto && shape : *this)
        {
            if (shape->getID() == id)
            {
                return shape.get();
            }
        }
        return nullptr;
    }


    const Shape* ShapeList::findShapeByID(ShapeID id) const
    {
        return const_cast<ShapeList*>(this)->findShapeByID(id);
    }


    std::ostream& operator <<(std::ostream& os, const ShapeList& shapeList)
    {
        os << "ShapeList [ ";
        for (auto && shape : shapeList)
        {
            os << shape->tag() << " ";
        }
        os << "]";
        return os;
    }
}
