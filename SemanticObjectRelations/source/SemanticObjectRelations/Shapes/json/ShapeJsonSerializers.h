#pragma once

#include <functional>
#include <typeinfo>
#include <typeindex>

#include <VirtualRobot/Util/json.h>

#include <SemanticObjectRelations/Shapes.h>

#include "exceptions.h"


namespace semrel
{

    /**
     * @brief
     */
    class ShapeJsonSerializers
    {
    public:

        template <class DerivedShape>
        using ToJsonFn = std::function<void(nlohmann::json& j, const DerivedShape& shape)>;
        template <class DerivedShape>
        using FromJsonFn = std::function<void(const nlohmann::json& j, DerivedShape& shape)>;

        /// JSON key under which demangled type name is stored.
        static const std::string JSON_TYPE_NAME_KEY;


        /// A serializer for a specific derived Shape type.
        struct ShapeJsonSerializer
        {
            template <class DerivedShape>
            ShapeJsonSerializer(ToJsonFn<DerivedShape> to_json, FromJsonFn<DerivedShape> from_json)
            {
                const auto& type_info = typeid(DerivedShape);

                _to_json = [to_json](nlohmann::json& j, const Shape& shape)
                {
                    to_json(j, *dynamic_cast<const DerivedShape*>(&shape));
                    j[JSON_TYPE_NAME_KEY] = demangle(type_info.name());
                };
                _from_json = [this, from_json](const nlohmann::json& j, Shape& shape)
                {
                    from_json(j, *dynamic_cast<DerivedShape*>(&shape));
                };
                _from_json_ptr = [this, from_json](const nlohmann::json& j, ShapePtr& shapePtr)
                {
                    // Referencing this->from_json() here causes a memory access violation.
                    // Therefore we use the from_json argument.
                    shapePtr.reset(new DerivedShape());
                    from_json(j, *dynamic_cast<DerivedShape*>(shapePtr.get()));
                    // this->_from_json(j, *shapePtr));  // Causes memory access violation.
                };
            }

            void to_json(nlohmann::json& j, const Shape& shape);
            void from_json(const nlohmann::json& j, Shape& shape);

            void to_json(nlohmann::json& j, const ShapePtr& shapePtr);
            void from_json(const nlohmann::json& j, ShapePtr& shapePtr);


        public:

            ToJsonFn<Shape> _to_json;
            FromJsonFn<Shape> _from_json;
            FromJsonFn<ShapePtr> _from_json_ptr;

        };


    public:

        /**
         * @brief Register a JSON seralizer for `DerivedShape`.
         *
         * Can be called with raw function pointers with automatic type deduction e.g.:
         *
         * @code
         * namespace my_shape
         * {
         *     // Standard serialization methods.
         *     void to_json(nlohmann::json& j, const MyShape& box);
         *     void from_json(const nlohmann::json& j, MyShape& box);
         * }
         *
         * void register()
         * {
         *     // Register serializer:
         *     registerSerializer<my_shape::MyShape>(&my_shape::to_json, &my_shape::from_json);
         * }
         * @endcode
         */
        template <class DerivedShape>
        static void registerSerializer(void (*to_json)(nlohmann::json& j, const DerivedShape& shape),
                                       void (*from_json)(const nlohmann::json& j, DerivedShape& shape))
        {
            registerSerializer<DerivedShape>(ToJsonFn<DerivedShape>(to_json), FromJsonFn<DerivedShape>(from_json));
        }

        /**
         * @brief Register a JSON seralizer for `DerivedShape`.
         *
         * Can be called with `std::function` objects, e.g. lambdas:
         * @code
         * // Capture `serializer` by reference.
         * registerSerializer<Box>(
         *      [&](nlohmann::json& j, const Box& box) { serializer.to_json(j, box); },
         *      [&](const nlohmann::json& j, Box& box) { serializer.from_json(j, cyl); }
         * );
         * @endcode
         */
        template <class DerivedShape>
        static void registerSerializer(ToJsonFn<DerivedShape> to_json, FromJsonFn<DerivedShape> from_json)
        {
            _instance._registerSerializer<DerivedShape>(to_json, from_json);
        }

        /// Get the registered serializer for `DerivedShape`.
        template <class DerivedShape>
        static ShapeJsonSerializer& getSerializer()
        {
            return getSerializer(typeid(DerivedShape));
        }
        static ShapeJsonSerializer& getSerializer(const std::type_info& type_info);
        static ShapeJsonSerializer& getSerializer(const nlohmann::json& j);
        static ShapeJsonSerializer& getSerializer(const std::string& demangledTypeName);

        /// Get the accepted demangled type names.
        static std::vector<std::string> getAcceptedTypes();


        static void to_json(nlohmann::json& j, const Shape& shape);
        static void from_json(const nlohmann::json& j, Shape& shape);

        static void to_json(nlohmann::json& j, const ShapePtr& shapePtr);
        static void from_json(const nlohmann::json& j, ShapePtr& shapePtr);


    private:


        /// Return the demangled type name of `typeInfo`.
        static std::string getTypeName(const std::type_info& typeInfo);
        /**
         * @brief Get the stored type name in `j`.
         * @throws error::NoTypeNameEntryInJsonObject If `j` does not contain
         *      the key `JSON_TYPE_NAME_KEY`.
         */
        static std::string getTypeName(const nlohmann::json& j);
        /// Return the (dynamic, demangled) type name of `shape`.
        static std::string getTypeName(const Shape& shape);

        /// @see `boost::core::demangle()`
        static std::string demangle(const char* typeName);


        /// The instance, holding the registered serializers.
        static ShapeJsonSerializers _instance;


    private:

        // PRIVATE NON-STATIC INTERFACE

        /**
         * @brief Construct the instance and register built-in types:
         *
         * Registers serializers for the following built-in types:
         * - semrel::Box
         * - semrel::Cylinder
         * - semrel::Sphere
         *
         * Currently not supported:
         * - semrel::MeshShape
         */
        ShapeJsonSerializers();

        template <class DerivedShape>
        void _registerSerializer(ToJsonFn<DerivedShape> to_json, FromJsonFn<DerivedShape> from_json)
        {
            serializers.emplace(getTypeName(typeid(DerivedShape)), ShapeJsonSerializer(to_json, from_json));
        }

        /**
         * @brief Get the serializer for the given demangled type name.
         * @throw error::NoSerializerForType If there is no serializer for the given name.
         */
        ShapeJsonSerializer& _getSerializer(const std::string& demangledTypeName);


        /// The serializers. Map of demangled type name to serializer.
        std::map<std::string, ShapeJsonSerializer> serializers;

    };


}


