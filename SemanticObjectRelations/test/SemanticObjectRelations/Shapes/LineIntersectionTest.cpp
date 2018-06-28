
#include <SemanticObjectRelations/Shapes/utils/LineIntersection.h>

#define BOOST_TEST_MODULE TestLineIntersection
#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

using namespace semrel;
using namespace Eigen;

IOFormat iof = IOFormat(4, 0, " ", "", "", "", "[", "]");

#define LOG_T_P \
    << "\n\tt = " << intersection.getIntersectionLineParameter() << ", " \
    << "P = " << intersection.getIntersectionPoint().format(iof)

BOOST_AUTO_TEST_CASE(TestLineIntersectionTriangle)
{
    // build line
    Vector3f origin(0, 1, 1);
    Vector3f direction(0, 0, 1);
    ParametrizedLine3f line(origin, direction);
    
    
    // build TriMesh
    MeshShape shape;
    TriMesh& mesh = shape.mesh();
    
    mesh.addVertex(Vector3f(1, 0, 0));
    mesh.addVertex(Vector3f(0, 2, 0));
    mesh.addVertex(Vector3f(-1, 0, 0));
    
    mesh.addVertex(Vector3f(1, 0, 3));
    mesh.addVertex(Vector3f(0, 2, 3));
    mesh.addVertex(Vector3f(-1, 0, 3));
    
    // add a triangle behind origin
    mesh.addTriangle(0, 1, 2);
    
    
    LineIntersection intersection;
    
    bool hit;
    hit = intersection.intersect(shape, line, true);
    BOOST_CHECK_MESSAGE(!hit, "Hit a triangle behind ray although asRay=true. " LOG_T_P);
    
    hit = intersection.intersect(shape, line, false);
    BOOST_CHECK_MESSAGE(hit, "Missed a triangle behind ray although asRay=false." LOG_T_P);
    
    // add a triangle in front of 
    mesh.addTriangle(3, 4, 5);

    hit = intersection.intersect(shape, line, true);
    BOOST_CHECK_MESSAGE(hit, "Did not intersect a triangle in front of ray." LOG_T_P);
    BOOST_CHECK_GT(intersection.getIntersectionLineParameter(), 0);
    
    hit = intersection.intersect(shape, line, false);
    BOOST_CHECK_MESSAGE(hit, "Did not intersect a triangle in front of ray." LOG_T_P);
    BOOST_CHECK_LT(intersection.getIntersectionLineParameter(), 0);
    
}
