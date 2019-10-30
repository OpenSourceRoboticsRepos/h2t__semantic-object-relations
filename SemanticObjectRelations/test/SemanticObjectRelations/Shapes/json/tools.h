#pragma once

#include <SemanticObjectRelations/Shapes/json.h>

#include "../../ShapeListFixture.h"


namespace std
{
    template <class ValueT>
    std::ostream& operator<<(std::ostream& os, const std::vector<ValueT>& rhs)
    {
        os << "Vector (" << rhs.size() << "):";
        for (const auto& i : rhs)
        {
            os << "\n- " << i;
        }
        return os;
    }
}

namespace semrel::test
{

    template <class ShapeT>
    void test_to_json_from_json()
    {
        ShapeT shapeDerived = makeShape<ShapeT>();
        Shape& shapeIn = shapeDerived;

        BOOST_TEST_CONTEXT("Accepted types: " << ShapeJsonSerializers::getAcceptedTypes())
        {
            nlohmann::json j = shapeIn;

            BOOST_TEST_CONTEXT(j.dump(2))
            {
                BOOST_CHECK(j.is_object());
                ShapeT shapeOut = j.get<ShapeT>();
                test::check_equal(shapeOut, shapeDerived);
            }
        }
    }


    template <class ShapeT>
    void test_to_json_from_json_pointer()
    {
        const std::unique_ptr<Shape> shape = test::makeShapePtr<ShapeT>();

        BOOST_TEST_MESSAGE("Serializing");
        nlohmann::json j;
        j = shape;

        BOOST_TEST_MESSAGE(j.dump(2));

        ShapeJsonSerializers::ShapeJsonSerializer& ser = ShapeJsonSerializers::getSerializer(j);
        BOOST_CHECK(ser._from_json);

        std::unique_ptr<Shape> shapeOut;

        BOOST_TEST_MESSAGE("Deserializing using serializer.from_json(non-ptr)");
        shapeOut.reset(new ShapeT());
        ser._from_json(j, *shapeOut);

        test::check_equal<ShapeT>(shapeOut, shape);


        BOOST_TEST_MESSAGE("Deserializing using serializer.from_json(ptr)");
        shapeOut.reset();
        ser.from_json(j, shapeOut);

        test::check_equal<ShapeT>(shapeOut, shape);


        BOOST_TEST_MESSAGE("Deserializing using j.get<>()");
        shapeOut.reset();
        shapeOut = j.get<std::unique_ptr<Shape>>();

        test::check_equal<ShapeT>(shapeOut, shape);
    }

}

