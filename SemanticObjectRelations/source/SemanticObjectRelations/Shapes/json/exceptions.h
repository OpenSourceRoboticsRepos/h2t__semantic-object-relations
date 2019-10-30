#pragma once

#include <SemanticObjectRelations/Serialization/json.h>
#include <SemanticObjectRelations/Shapes/exceptions.h>


namespace semrel::error
{

    /// Indicates that there was no registered serializer for a type.
    class NoSerializerForType : public ShapesError
    {
    public:
        NoSerializerForType(const std::string& typeName);
    };


    /**
     * @brief Indicates that there already was a serializer registered for
     * a type when trying to register a serializer.
     */
    class SerializerAlreadyRegisteredForType : public ShapesError
    {
    public:
        SerializerAlreadyRegisteredForType(const std::string& typeName,
                                           const std::vector<std::string>& acceptedTypes = {});
    private:
        static std::string makeMsg(const std::string& typeName, const std::vector<std::string>& acceptedTypes);
    };


    /**
     * @brief Indicates that a JSON document did not contain the type name.
     */
    class NoTypeNameEntryInJsonObject : public ShapesError
    {
    public:
        NoTypeNameEntryInJsonObject(const std::string& missingKey,
                                    const nlohmann::json& j);
    private:
        static std::string makeMsg(const std::string& missingKey,
                                   const nlohmann::json& j);
    };


    /**
     * @brief Indicates that the type name in a JSON object did not match
     * the type of the passed `Shape` object.
     */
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
