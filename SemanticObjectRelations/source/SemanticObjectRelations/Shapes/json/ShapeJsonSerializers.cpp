#include "ShapeJsonSerializers.h"

#include <boost/core/demangle.hpp>

#include "builtin.h"
#include "exceptions.h"


namespace semrel
{

    const std::string ShapeJsonSerializers::JSON_TYPE_NAME_KEY = "__type__";

    ShapeJsonSerializers ShapeJsonSerializers::_instance = {};


    void ShapeJsonSerializers::ShapeJsonSerializer::to_json(nlohmann::json& j, const Shape& shape)
    {
        _to_json(j, shape);
    }

    void ShapeJsonSerializers::ShapeJsonSerializer::from_json(const nlohmann::json& j, Shape& shape)
    {
        _from_json(j, shape);
    }

    void ShapeJsonSerializers::ShapeJsonSerializer::to_json(nlohmann::json& j, const ShapePtr& shapePtr)
    {
        _to_json(j, *shapePtr);
    }

    void ShapeJsonSerializers::ShapeJsonSerializer::from_json(const nlohmann::json& j, ShapePtr& shapePtr)
    {
        _from_json_ptr(j, shapePtr);
    }


    ShapeJsonSerializers::ShapeJsonSerializer& ShapeJsonSerializers::getSerializer(const std::type_info& type_info)
    {
        return _instance._getSerializer(getTypeName(type_info));
    }

    ShapeJsonSerializers::ShapeJsonSerializer& ShapeJsonSerializers::getSerializer(const nlohmann::json& j)
    {
        return _instance._getSerializer(getTypeName(j));
    }

    ShapeJsonSerializers::ShapeJsonSerializer& ShapeJsonSerializers::getSerializer(const std::string& demangledTypeName)
    {
        return _instance._getSerializer(demangledTypeName);
    }

    std::vector<std::string> ShapeJsonSerializers::getAcceptedTypes()
    {
        std::vector<std::string> types;
        for (const auto& [typeName, serializer] : _instance.serializers)
        {
            types.push_back(typeName);
        }
        return types;
    }

    void ShapeJsonSerializers::to_json(nlohmann::json& j, const Shape& shape)
    {
        return getSerializer(typeid(shape)).to_json(j, shape);
    }

    void ShapeJsonSerializers::from_json(const nlohmann::json& j, Shape& shape)
    {
        const std::string typeName = getTypeName(j);
        if (typeName != getTypeName(shape))
        {
            throw error::TypeNameMismatch(typeName, getTypeName(shape));
        }
        getSerializer(typeName).from_json(j, shape);
    }

    void ShapeJsonSerializers::to_json(nlohmann::json& j, const ShapePtr& shapePtr)
    {
        to_json(j, *shapePtr);
    }

    void ShapeJsonSerializers::from_json(const nlohmann::json& j, ShapePtr& shapePtr)
    {
        getSerializer(j).from_json(j, shapePtr);
    }

    std::string ShapeJsonSerializers::getTypeName(const std::type_info& typeInfo)
    {
        return demangle(typeInfo.name());
    }

    std::string ShapeJsonSerializers::getTypeName(const nlohmann::json& j)
    {
        try
        {
            return j.at(JSON_TYPE_NAME_KEY);
        }
        catch (const nlohmann::detail::out_of_range&)
        {
            throw error::NoTypeNameEntryInJsonObject(JSON_TYPE_NAME_KEY, j);
        }
        catch (const nlohmann::detail::type_error&)
        {
            throw error::NoTypeNameEntryInJsonObject(JSON_TYPE_NAME_KEY, j);
        }
    }

    std::string ShapeJsonSerializers::getTypeName(const Shape& shape)
    {
        return demangle(typeid(shape).name());
    }

    std::string ShapeJsonSerializers::demangle(const char* typeName)
    {
        return boost::core::demangle(typeName);
    }

    ShapeJsonSerializers::ShapeJsonSerializers()
    {
        registerSerializer<Box>(semrel::to_json, semrel::from_json);
        registerSerializer<Cylinder>(semrel::to_json, semrel::from_json);
        registerSerializer<Sphere>(semrel::to_json, semrel::from_json);
        // registerSerializer<MeshShape>(&semrel::to_json, &semrel::from_json);

        int i = 0;

        const bool lambda = false;
        if (lambda)
        {
            // This would also work.
            registerSerializer<Cylinder>(
                        [i](nlohmann::json& j, const Cylinder& cyl) { (void) i; to_json(j, cyl); },
                        [i](const nlohmann::json& j, Cylinder& cyl) { (void) i; from_json(j, cyl); }
            );
        }
    }


    ShapeJsonSerializers::ShapeJsonSerializer& ShapeJsonSerializers::_getSerializer(
            const std::string& demangledTypeName)
    {
        if (auto find = serializers.find(demangledTypeName); find != serializers.end())
        {
            return find->second;
        }
        else
        {
            throw error::NoSerializerForType(demangledTypeName);
        }
    }
}
