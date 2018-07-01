
#include <SemanticObjectRelations/Shapes/Shapes.h>

#include <iostream>

#define BOOST_TEST_MODULE ShapeSetTest
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;

BOOST_AUTO_TEST_CASE(TestShapeSet)
{
    ShapeList shapeSet;
    
    ShapeID id0 {0};
    ShapeID id1 {1};

    const Shape* null = nullptr;
    BOOST_CHECK_EQUAL(findShapeByID(shapeSet, id0), null);
    BOOST_CHECK_EQUAL(findShapeByID(shapeSet, id1), null);
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 0);
    // We no longer check for nullptr inserts. Is this a problem?
//    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
//    BOOST_CHECK_EQUAL(shapeSet.size(), 0);
    
    
    Box box(id1);
    box.setPosition(Eigen::Vector3f(1, 1, 1));
    Box* box1 = new Box(box);
    shapeSet.emplace_back(box1);
    
    BOOST_CHECK_EQUAL(findShapeByID(shapeSet, id0), null);
    BOOST_CHECK_EQUAL(findShapeByID(shapeSet, id1), box1);
    
    BOOST_CHECK_EQUAL(findShapeByID(shapeSet, id1)->getPosition()(0), 1.0);
    
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 1);
    
//    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
//    BOOST_CHECK_EQUAL(shapeSet.size(), 1);

    shapeSet.emplace_back(new Cylinder(ShapeID(3)));
    shapeSet.emplace_back(new Sphere(ShapeID(6)));
    shapeSet.emplace_back(new MeshShape(ShapeID(10)));
    
    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
//    BOOST_CHECK_THROW(shapeSet.insert(nullptr), std::invalid_argument);
//    BOOST_CHECK_EQUAL(shapeSet.size(), 4);

    
    // add another box with ID 1 => should not overwrite other box
    // @Cleanup: This feature is no longer supported. However, adding a second shape with
    //           the same ID was silently ignored. This does not sound too good.
//    box.setPosition(Eigen::Vector3f(2, 2, 2));
    
//    shapeSet.emplace_back(std::make_shared<Box>(box));
//    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
//    BOOST_CHECK_EQUAL(shapeSet.findID(id1)->getPosition()(0), 1.0);
     
    // a shape of another type with the same ID should also overwrite it
    
//    shapeSet.insert(std::make_shared<Cylinder>(id1));
//    BOOST_CHECK_EQUAL(shapeSet.size(), 4);
//    BOOST_CHECK_EQUAL(shapeSet.findID(id1)->getPosition()(0), 1.0);
    
}
