#include "RegisteredShape.h"

namespace semrel
{

namespace test
{
    const int RegisteredShape::_registration_dummy = []()
    {
        ShapeJsonSerializers::registerSerializer<RegisteredShape>(to_json, from_json);
        return 0;
    }();

    RegisteredShape::RegisteredShape(
            const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation, int customData,
            ShapeID id) :
        Shape(id), position(position), orientation(orientation), customData(customData)
    {
    }
}

    void test::to_json(nlohmann::json& j, const RegisteredShape& rhs)
    {
        detail::to_json_Shape(j, rhs);
        j["customData"] = rhs.customData;
    }

    void test::from_json(const nlohmann::json& j, test::RegisteredShape& rhs)
    {
        detail::from_json_Shape(j, rhs);
        rhs.customData = j.at("customData");
    }


    template <>
    test::RegisteredShape test::makeShape<test::RegisteredShape>()
    {
        return RegisteredShape(Eigen::Vector3f(5, 2, -1),
                               Eigen::Quaternionf(Eigen::AngleAxisf(0.5, Eigen::Vector3f::UnitY())),
                               42, ShapeID(55));
    }

    void test::check_equal_derived(const test::RegisteredShape& lhs, const test::RegisteredShape& rhs)
    {
        BOOST_CHECK_EQUAL(lhs.customData, rhs.customData);
    }

}
