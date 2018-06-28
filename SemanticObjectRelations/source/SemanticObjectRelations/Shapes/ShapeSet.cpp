#include "ShapeSet.h"

using namespace semrel;


std::pair<ShapeSet::Super::iterator, bool> ShapeSet::insert(ShapePtr shape)
{
    if (!shape)
    {
        throw std::invalid_argument("nullptr passed to ShapeSet::insert() (nullptr prohibited).");
    }
    return Super::insert(shape);
}

ShapePtr ShapeSet::findID(ShapeID id) const
{
    for (const ShapePtr shape : *this)
    {
        if (shape->getID() == id)
        {
            return shape;
        }
    }
    std::stringstream ss;
    ss << "No shape with ID " << id << " found in " << *this;
    throw std::out_of_range(ss.str());
}

namespace semrel
{
    std::ostream& operator <<(std::ostream& os, const ShapeSet& shapeList)
    {
        os << "ShapeSet { ";
        for (const ShapePtr& shape : shapeList)
        {
            os << shape->tag() << " ";
        }
        os << "}";
        return os;
    }
    
}
