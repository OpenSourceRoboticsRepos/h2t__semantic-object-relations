#pragma once

#include <sstream>
#include <stdexcept>

#include <SemanticObjectRelations/exceptions.h>
#include <SemanticObjectRelations/Shapes/Shape.h>


namespace semrel::error
{

    /// Base class for all exceptions thrown by module `Shapes`.
    class ShapesError : public SemanticObjectRelationsError
    {
    public:
        ShapesError(const std::string& msg);
    };


    /// Indicates that an object pointer was null.
    class ObjectPointerIsNull : public ShapesError
    {
    public:
        ObjectPointerIsNull(const std::string& msg);

        static ObjectPointerIsNull InShapeList(std::size_t index);
        static ObjectPointerIsNull InShapeMap(ShapeID id);

    private:
        static std::string makeMsg(const std::string& msg);
    };

}
