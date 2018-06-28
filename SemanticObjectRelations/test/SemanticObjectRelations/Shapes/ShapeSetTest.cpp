
#include <SemanticObjectRelations/Shapes/Shapes.h>

#include <iostream>

#define BOOST_TEST_MODULE ShapeSetTest
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;

BOOST_AUTO_TEST_CASE(TestShapeSet)
{
    ShapeSet shapeSet;
    
    ShapeID id0 {0};
    ShapeID id1 {1};

    BOOST_CHECK_THROW(shapeSet.findID(id0), std::out_of_range);
    BOOST_CHECK_THROW(shapeSet.findID(id1), std::out_of_range);
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 0);
    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
    BOOST_CHECK_EQUAL(shapeSet.size(), 0);
    
    
    Box box(id1);
    box.setPosition(Eigen::Vector3f(1, 1, 1));
    shapeSet.insert(std::make_shared<Box>(box));
    
    BOOST_CHECK_THROW(shapeSet.findID(id0), std::out_of_range);
    BOOST_CHECK_NO_THROW(shapeSet.findID(id1));
    
    BOOST_CHECK_EQUAL(shapeSet.findID(id1)->getPosition()(0), 1.0);
    
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 1);
    
    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
    BOOST_CHECK_EQUAL(shapeSet.size(), 1);

    shapeSet.insert(std::make_shared<Cylinder>(ShapeID(3)));
    shapeSet.insert(std::make_shared<Sphere>(ShapeID(6)));
    shapeSet.insert(std::make_shared<MeshShape>(ShapeID(10)));
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
    BOOST_CHECK_EQUAL(shapeSet.size(), 4);

    
    // add another box with ID 1 => should not overwrite other box
    box.setPosition(Eigen::Vector3f(2, 2, 2));
    
    shapeSet.insert(std::make_shared<Box>(box));
    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
    BOOST_CHECK_EQUAL(shapeSet.findID(id1)->getPosition()(0), 1.0);
    
    
    // a shape of another type with the same ID should also overwrite it
    
    shapeSet.insert(std::make_shared<Cylinder>(id1));
    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
    BOOST_CHECK_EQUAL(shapeSet.findID(id1)->getPosition()(0), 1.0);
    
}
