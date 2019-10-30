#include "exceptions.h"

#include <sstream>

#include <boost/algorithm/string/join.hpp>


namespace semrel::error
{
    NoSerializerForType::NoSerializerForType(const std::string& typeName) :
        ShapesError("No registered serializer for type '" + typeName + "'.")
    {}

    SerializerAlreadyRegisteredForType::SerializerAlreadyRegisteredForType(
            const std::string& typeName, const std::vector<std::string>& acceptedTypes) :
        ShapesError(makeMsg(typeName, acceptedTypes))
    {}

    std::string SerializerAlreadyRegisteredForType::makeMsg(
            const std::string& typeName, const std::vector<std::string>& acceptedTypes)
    {
        std::stringstream ss;
        ss << "There is already a registered serializer for type '" + typeName + "'.";
        if (!acceptedTypes.empty())
        {
            ss << "\nAccepted types:\n" + boost::join(acceptedTypes, "\n- ");
        }
        return ss.str();
    }

    NoTypeNameEntryInJsonObject::NoTypeNameEntryInJsonObject(
            const std::string& missingKey, const nlohmann::json& j) :
        ShapesError(makeMsg(missingKey, j))
    {
    }

    std::string NoTypeNameEntryInJsonObject::makeMsg(const std::string& missingKey, const nlohmann::json& j)
    {
        std::stringstream ss;
        ss << "No type name entry with key '" << missingKey << "' in JSON object.";
        if (j.is_object())
        {
            ss << "\nAvailable keys:";
            for (const auto& item : j.items())
            {
                ss << "\n- " << item.key();
            }
        }
        else
        {
            ss << "\nJSON document is not an object, but a " << j.type_name() << ".";
        }
        return ss.str();
    }

    TypeNameMismatch::TypeNameMismatch(const std::string& typeInJson, const std::string& typeOfObject) :
        ShapesError (makeMsg(typeInJson, typeOfObject))
    {
    }

    std::string TypeNameMismatch::makeMsg(const std::string& typeInJson, const std::string& typeOfObject)
    {
        std::stringstream ss;
        ss << "Type stored JSON (" << typeInJson << ") does not match the type of passed object ("
           << typeOfObject << ").";
        return ss.str();
    }



}

