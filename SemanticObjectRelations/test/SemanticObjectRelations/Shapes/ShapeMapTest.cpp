
#include <SemanticObjectRelations/Shapes/ShapeMap.h>

#include <iostream>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include "../ShapeListFactory.h"

using namespace semrel;


BOOST_AUTO_TEST_SUITE(ShapeMapTest)


template <class PointerT>
void checkIntegrity(const std::map<semrel::ShapeID, PointerT>& shapeMap)
{
    // Check shapeMap's integrity.
    for (const auto& [id, shape] : shapeMap)
    {
        BOOST_CHECK(shape);
        BOOST_CHECK_EQUAL(id, shape->getID());
    }
}


BOOST_AUTO_TEST_CASE(test_moveToShapePtrMap)
{
    // Prepare test material.
    ShapeList shapeList = test::makeShapeList(5);
    std::vector<Shape*> pointers;
    for (auto& shape : shapeList)
    {
        pointers.push_back(shape.get());
    }
    BOOST_REQUIRE_EQUAL(pointers.size(), shapeList.size());

    // Move to shape map.
    const ShapePtrMap shapeMap = semrel::moveToShapePtrMap(std::move(shapeList));

    // Check that `shapeList` size is empty.
    BOOST_CHECK_EQUAL(shapeList.size(), 0);

    BOOST_CHECK_EQUAL(shapeMap.size(), pointers.size());
    checkIntegrity(shapeMap);

    // Check that pointers are equal.
    for (const auto* shapePtr : pointers)
    {
        BOOST_CHECK(shapePtr);
        BOOST_CHECK_EQUAL(shapeMap.count(shapePtr->getID()), 1);
        BOOST_CHECK_EQUAL(shapeMap.at(shapePtr->getID()).get(), shapePtr);
    }
}


BOOST_AUTO_TEST_CASE(test_toShapeMap)
{
    const ShapeList shapeList = test::makeShapeList(5);
    const ShapeMap shapeMap = semrel::toShapeMap(shapeList);

    BOOST_CHECK_EQUAL(shapeMap.size(), shapeList.size());
    checkIntegrity(shapeMap);

    // Check consistency with shapeList.
    for (const auto& shape : shapeList)
    {
        BOOST_CHECK_EQUAL(shapeMap.count(shape->getID()), 1);
        BOOST_CHECK_EQUAL(shapeMap.at(shape->getID()), shape.get());
    }
}


BOOST_AUTO_TEST_SUITE_END()
