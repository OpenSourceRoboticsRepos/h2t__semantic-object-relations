#pragma once

#include <functional>

#include <ArmarXCore/observers/AbstractObjectSerializer.h>

namespace armarx
{

    template<class Variant>
    using ItemSerializer = std::function<void(AbstractObjectSerializerPtr, const Variant&)>;

    template<class Variant>
    using ItemDeserializer = std::function<Variant(AbstractObjectSerializerPtr)>;


    template<class Variant>
    void serializeVariantList(const std::vector<Variant>& list, const std::string& key,
                              const ObjectSerializerBasePtr& serializer,
                              ItemSerializer<Variant> itemSerializer)
    {
        armarx::AbstractObjectSerializerPtr obj = armarx::AbstractObjectSerializerPtr::dynamicCast(serializer);

        armarx::AbstractObjectSerializerPtr array = obj->createElement();
        array->setElementType(armarx::ElementTypes::eArray);
        for (const Variant& item : list)
        {
            armarx::AbstractObjectSerializerPtr obj = array->createElement();
            obj->setElementType(armarx::ElementTypes::eObject);
            itemSerializer(obj, item); // item->serialize(o);
            array->append(obj);
        }
        obj->setElement(key, array);
    }

    template<class Variant>
    std::vector<Variant> deserializeVariantList(const std::string& key,
            const armarx::ObjectSerializerBasePtr& serializer,
            ItemDeserializer<Variant> itemDeserializer)
    {
        armarx::AbstractObjectSerializerPtr obj = armarx::AbstractObjectSerializerPtr::dynamicCast(serializer);

        armarx::AbstractObjectSerializerPtr array = obj->getElement(key);
        std::vector<Variant> list(array->size());
        for (std::size_t i = 0; i < array->size(); ++i)
        {
            list[i] = itemDeserializer(array->getElement(i));
        }
        return list;
    }

}
