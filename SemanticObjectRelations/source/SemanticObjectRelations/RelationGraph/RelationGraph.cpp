#include "RelationGraph.h"

namespace semrel
{

    bool ShapeVertex::hasObjectID(ShapeID id) const
    {
        return (object && object->getID() == id) || objectID == id;
    }

    bool ShapeVertex::isIdConsistent() const
    {
        return (object != nullptr && object->getID() == objectID) || object == nullptr;
    }

}
