#pragma once

#include <SemanticObjectRelations/Shapes/exceptions.h>

#include <VirtualRobot/Util/json.h>


namespace semrel::error
{


    class NoSerializerForType : public ShapesError
    {
    public:
        NoSerializerForType(const std::string& typeName);
    };


    class NoTypeNameEntryInJsonObject : public ShapesError
    {
    public:
        NoTypeNameEntryInJsonObject(const std::string& missingKey,
                                    const nlohmann::json& j);
    private:
        static std::string makeMsg(const std::string& missingKey,
                                   const nlohmann::json& j);
    };


    class TypeNameMismatch : public ShapesError
    {
    public:
        TypeNameMismatch(const std::string& typeInJson,
                         const std::string& typeOfObject);
    private:
        static std::string makeMsg(const std::string& typeInJson,
                                   const std::string& typeOfObject);
    };

}
