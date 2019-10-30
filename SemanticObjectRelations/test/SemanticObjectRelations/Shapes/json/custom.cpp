
#include <SemanticObjectRelations/Shapes/json.h>

#include <iostream>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include "../../ShapeListFixture.h"

#include "tools.h"
#include "RegisteredShape.h"


using namespace semrel;
using namespace semrel::test;


class UnregisteredShape : public Shape
{
public:

    using Shape::Shape;

    // Shape interface
    Eigen::Vector3f getPosition() const override { return Eigen::Vector3f::Zero(); }
    void setPosition(const Eigen::Vector3f&) override { }
    Eigen::Quaternionf getOrientation() const override { return Eigen::Quaternionf(); }
    void setOrientation(const Eigen::Quaternionf&) override { }
    TriMesh getTriMeshLocal() const override { return {}; }
    float getBoundingSphereRadius() const override { return 1; }
    std::shared_ptr<btCollisionShape> getBulletCollisionShape(float) const override { return nullptr; }
    void addMargin(float) override { }
};

void to_json(nlohmann::json& j, const UnregisteredShape& rhs)
{
    (void) rhs;
    j["done"] = true;
}
void from_json(const nlohmann::json& j, UnregisteredShape& rhs)
{
    (void) rhs;
    BOOST_CHECK(j.at("done").get<bool>());
}





BOOST_AUTO_TEST_SUITE(Shape_Json_Custom)


BOOST_AUTO_TEST_CASE(test_to_json_Unregistered_throws_exception)
{
    std::unique_ptr<Shape> shapeIn = std::make_unique<UnregisteredShape>();

    BOOST_TEST_CONTEXT("Accepted types: " << ShapeJsonSerializers::getAcceptedTypes())
    {
        BOOST_CHECK_THROW(nlohmann::json j = shapeIn, error::NoSerializerForType);
    }
}


BOOST_AUTO_TEST_CASE(test_to_json_Unregistered_throws_no_exception_after_registration)
{
    semrel::ShapeJsonSerializers::registerSerializer<UnregisteredShape>(::to_json, ::from_json);

    std::unique_ptr<Shape> shapeIn = std::make_unique<UnregisteredShape>();
    BOOST_TEST_CONTEXT("Accepted types: " << ShapeJsonSerializers::getAcceptedTypes())
    {
        nlohmann::json j;
        BOOST_CHECK_NO_THROW(j = shapeIn);

        UnregisteredShape derived;
        Shape& shape = derived;
        BOOST_CHECK_NO_THROW(from_json(j, shape));
    }
}


BOOST_AUTO_TEST_CASE(test_to_json_Registered)
{
    RegisteredShape shapeIn = makeShape<RegisteredShape>();

    BOOST_TEST_CONTEXT("Accepted types: " << ShapeJsonSerializers::getAcceptedTypes())
    {
        nlohmann::json j = shapeIn;

        BOOST_TEST_CONTEXT(j.dump(2))
        {
            BOOST_CHECK(j.is_object());
        }
    }
}

BOOST_AUTO_TEST_CASE(test_to_json_from_json_ShapePtr_Registered)
{
    test_to_json_from_json_pointer<RegisteredShape>();
}


BOOST_AUTO_TEST_SUITE_END()
