
#include <SemanticObjectRelations/Shapes/Shapes.h>
#include <SemanticObjectRelations/Shapes/ShapeList.h>

#include <iostream>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;


BOOST_AUTO_TEST_SUITE(ShapeListTest)


BOOST_AUTO_TEST_CASE(TestShapeList)
{
    ShapeList shapeList;

    ShapeID id0 {0};
    ShapeID id1 {1};

    const Shape* null = nullptr;
    BOOST_CHECK_EQUAL(shapeList.findShapeByID(id0), null);
    BOOST_CHECK_EQUAL(shapeList.findShapeByID(id1), null);

    BOOST_CHECK_EQUAL(shapeList.size(), 0);
    // We no longer check for nullptr inserts. Is this a problem?
    //    BOOST_CHECK_THROW(shapeList.insert(nullptr), std::invalid_argument);
    //    BOOST_CHECK_EQUAL(shapeList.size(), 0);


    Box box(id1);
    box.setPosition(Eigen::Vector3f(1, 1, 1));
    Box* box1 = new Box(box);
    shapeList.emplace_back(box1);

    BOOST_CHECK_EQUAL(shapeList.findShapeByID(id0), null);
    BOOST_CHECK_EQUAL(shapeList.findShapeByID(id1), box1);

    BOOST_CHECK_EQUAL(shapeList.findShapeByID(id1)->getPosition()(0), 1.0);


    BOOST_CHECK_EQUAL(shapeList.size(), 1);

    //    BOOST_CHECK_THROW(shapeList.insert(nullptr), std::invalid_argument);
    //    BOOST_CHECK_EQUAL(shapeList.size(), 1);

    shapeList.emplace_back(new Cylinder(ShapeID(3)));
    shapeList.emplace_back(new Sphere(ShapeID(6)));
    shapeList.emplace_back(new MeshShape(ShapeID(10)));

    BOOST_CHECK_EQUAL(shapeList.size(), 4);
    //    BOOST_CHECK_THROW(shapeList.insert(nullptr), std::invalid_argument);
    //    BOOST_CHECK_EQUAL(shapeList.size(), 4);

}

BOOST_AUTO_TEST_SUITE_END()
