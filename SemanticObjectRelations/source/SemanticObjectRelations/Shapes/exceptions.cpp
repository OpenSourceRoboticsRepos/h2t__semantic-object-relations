#include "exceptions.h"

namespace semrel::error
{

template <typename T>
std::string str(const T& t)
{
    return std::to_string(t);
}


ShapesError::ShapesError(const std::string& msg) : SemanticObjectRelationsError (msg)
{
}


ObjectPointerIsNull::ObjectPointerIsNull(const std::string& msg) :
    ShapesError(makeMsg(msg))
{}

ObjectPointerIsNull ObjectPointerIsNull::InShapeList(std::size_t index)
{
    return ObjectPointerIsNull("In ShapeList at index " + std::to_string(index) + ".");
}

ObjectPointerIsNull ObjectPointerIsNull::InShapeMap(ShapeID id)
{
    return ObjectPointerIsNull("In ShapeMap at key " + std::to_string(id) + ".");
}

std::string ObjectPointerIsNull::makeMsg(const std::string& msg)
{
    std::stringstream ss;
    ss << "Object pointer is null. \n" << msg;
    return ss.str();
}


}
