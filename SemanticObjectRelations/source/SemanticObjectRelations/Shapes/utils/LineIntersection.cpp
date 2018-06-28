#include "LineIntersection.h"

#include <set>
#include <iostream>


using namespace semrel;
using namespace Eigen;

LineIntersection::LineIntersection()
{

}

bool LineIntersection::intersect(const Shape& shape, const ParametrizedLine3f& line, bool asRay)
{
    switch (shape.type())
    {
        case ShapeType::BOX:
            return intersect(dynamic_cast<const Box&>(shape), line, asRay);
            break;
        case ShapeType::CYLINDER:
            return intersect(dynamic_cast<const Cylinder&>(shape), line, asRay);
            break;
        case ShapeType::SPHERE:
            return intersect(dynamic_cast<const Sphere&>(shape), line, asRay);
            break;
        case ShapeType::TRIMESH:
            return intersect(dynamic_cast<const MeshShape&>(shape), line, asRay);
            break;
        default:
            std::stringstream ss;
            ss << "Called intersect() with unsupported shape type " << int(shape.type());
            throw std::invalid_argument(ss.str());
            break;
    }
}

bool LineIntersection::intersect(const Box& box, const ParametrizedLine3f& line, bool asRay)
{
    // intersect with the six planes
    std::vector<float> intersections;
    std::vector<Hyperplane3f> faces = box.getFaces();

    Vector3f dimensions = box.getExtents();
    Matrix3f axes = box.getAxes();

    for (unsigned int i = 0; i < faces.size(); ++i)
    {
        Hyperplane3f& face = faces[i];

        int axisNum = i / 2; // 0,1 -> 0 | 2,3 -> 2 | 4,5 -> 3
        std::set<int> otherAxes = {0, 1, 2};
        otherAxes.erase(axisNum);

        // intersect
        float t = line.intersectionParameter(face);
        if (asRay && t < 0)
        {
            continue; // ingore negative values
        }

        // check whether the intersection is inside the face
        Vector3f point = line.pointAt(t);
        Vector3f pointRel = point - box.getPosition();

        // project point onto other axes and check for boundaries
        bool inside = true;
        for (int axisIndex : otherAxes)
        {
            Vector3f axis = axes.col(axisIndex);
            float onAxis = axis.dot(pointRel);
            if (std::abs(onAxis) > dimensions(axisIndex))
            {
                inside = false;
                break;
            }
        }

        if (inside)
        {
            intersections.push_back(t);
        }
    }

    if (intersections.empty())
    {
        return false;
    }

    storeNearestIntersection(intersections, line);

    return true;
}

bool LineIntersection::intersect(const Cylinder& cyl, const ParametrizedLine3f& line, bool asRay)
{
    // intersect with bottom plane
    std::vector<float> intersections;
    float radius = cyl.getRadius();

    auto intersectTopBot = [&](Hyperplane3f plane, Vector3f center)
    {
        float t = line.intersectionParameter(plane);
        if ((line.pointAt(t) - center).squaredNorm() <= radius * radius)
        {
            intersections.push_back(t);
        }
    };

    intersectTopBot(cyl.getTopPlane(), cyl.getTop());
    intersectTopBot(cyl.getBottomPlane(), cyl.getBottom());


    // intersect with mantle

    // rotate line to space where cylinder axis is aligned with y axis and solve quadratic equation
    // (rotation keeps length)

    Quaternionf orientation = cyl.getOrientation(); // rotates y axis to cylinder axis
    Quaternionf toYAligned = orientation.inverse();

    Vector3f origin = toYAligned * line.origin();
    Vector3f dir = toYAligned * line.direction();

    /* Solve equation system for t:
     * Line: p = origin + t * dir
     * Cyl:  x^2 + z^2 = r^2
     *
     * (p = (x,y,z), origin=(ox,oy,oz), dir=(dx,dy,dz))
     *
     * Results in the quadratic equation t^2 * a + t * b + c = 0:
     *
     * t^2 * (dx^2 + dz^2) + t * (2 ox dx + 2 oz dz) + (ox^2 + oz^2 - r^2) = 0
     *
     * Solve with abc-formula:
     *
     * t1/2 = (-b +- sqrt(b^2 - 4ac)) / 2a
     */

    float ox = origin(0), oz = origin(2);
    float dx = dir(0), dz = dir(2);

    float a = dx * dx + dz * dz;
    float b = 2 * (ox * dx + oz * dz);
    float c = ox * ox + oz * oz - radius * radius;

    solveQuadratic(a, b, c, intersections, asRay);

    if (intersections.empty())
    {
        return false;
    }
    else
    {
        storeNearestIntersection(intersections, line);
        return true;
    }
}

bool LineIntersection::intersect(const Sphere& sph, const ParametrizedLine3f& line, bool asRay)
{
    Vector3f originRel = line.origin() - sph.getPosition();
    Vector3f dir = line.direction();
    float radius = sph.getRadius();

    /* Solve equation system:
     * Sphere: x^2 + y^2 + z^2 = r^2
     * Line:   (x y z) = o + t * d
     *
     * t^2 * a + t * b + c = 0 with:
     *
     * a = dx^2 + dy^2 + dz^2 = d.squaredNorm()
     * b = 2 * (ox*dx + oy*dy + oz*dz) = o.dot(d)
     * c = ox^2 + oy^2 + oz^2 - r^2 = o.squaredNorm() - r^2
     */

    float a = dir.squaredNorm();
    float b = originRel.dot(dir);
    float c = originRel.squaredNorm() - radius * radius;

    std::vector<float> intersections;
    solveQuadratic(a, b, c, intersections, asRay);
    if (intersections.empty())
    {
        return false;
    }
    else
    {
        storeNearestIntersection(intersections, line);
        return true;
    }
}

bool LineIntersection::intersect(const MeshShape& shape, const ParametrizedLine3f& line, bool asRay)
{
    TriMesh mesh = shape.getTriMesh();
    
    const Vector3f& origin = line.origin();
    const Vector3f& dir = line.direction();
    
    bool hit = false;
    
    float tMin = std::numeric_limits<float>::max();
    
    for (TriMesh::Triangle& triangle : mesh.getTriangles())
    {
        // from: http://fileadmin.cs.lth.se/cs/Personal/Tomas_Akenine-Moller/raytri/
        
        Vector3f& v0 = mesh.getVertex(triangle.v0);
        Vector3f& v1 = mesh.getVertex(triangle.v1);
        Vector3f& v2 = mesh.getVertex(triangle.v2);
        
        Vector3f edge1 = v1 - v0;
        Vector3f edge2 = v2 - v0;
        
        Vector3f pvec = dir.cross(edge2);
        
        float det = edge1.dot(pvec);
        
        // if determinant is near zero, the ray lies in plane of triangle
        if (std::abs(det) < 1e-6)
        {
            continue;
        }
        
        float detInv = 1.0 / det;
        
        // calculate distance from v0 to origin
        Vector3f tvec = origin - v0;
        
        // calculate U parameter and test bounds
        float u = tvec.dot(pvec) * detInv;
        if (u < 0.0 || u > 1.0)
        {
            continue;
        }
        
        // prepare to test V parameter
        Vector3f qvec = tvec.cross(edge1);
        
        // calculate V parameter and test bounds
        float v = dir.dot(qvec) * detInv;
        if (v < 0.0 || u + v > 1.0)
        {
            continue;
        }
        
        // calculate t, ray intersects triangle
        float t = edge2.dot(qvec) * detInv;
        
        if (t < 0 && asRay)
        {
            continue;
        }
        
        hit = true;
        if (std::abs(t) < std::abs(tMin))
        {
            tMin = t;
        }
    }
    
    if (hit)
    {
        storeIntersection(tMin, line);
    }
    
    return hit;
}

void LineIntersection::solveQuadratic(float a, float b, float c,
                                       std::vector<float>& intersections, bool asRay)
{
    float discriminant = b * b - 4 * a * c;
    if (discriminant < 0)
    {
        // do nothing
    }
    else if (discriminant == 0)
    {
        float t = -b / 2 * a;
        if (!asRay || t >= 0)
        {
            intersections.push_back(-b / 2 * a);
        }
    }
    else
    {
        float t1 = (-b + std::sqrt(discriminant)) / 2 * a;
        float t2 = (-b - std::sqrt(discriminant)) / 2 * a;

        if (!asRay || t1 >= 0)
        {
            intersections.push_back(t1);
        }
        if (!asRay || t2 >= 0)
        {
            intersections.push_back(t2);
        }
    }
}

void LineIntersection::storeNearestIntersection(const std::vector<float>& intersections, 
                                                const ParametrizedLine3f& line)
{
    // find intersection nearest line origin
    auto absComp = [](float t, float s)
    {
        return std::abs(t) < std::abs(s);
    };
    float param = *std::min_element(intersections.begin(), intersections.end(), absComp);
    storeIntersection(param, line);
}

void LineIntersection::storeIntersection(float parameter, const ParametrizedLine3f& line)
{
    intersectionLineParameter = parameter;
    intersectionPoint = line.pointAt(parameter);
}

float LineIntersection::getIntersectionLineParameter()
{
    return intersectionLineParameter;
}

Eigen::Vector3f LineIntersection::getIntersectionPoint() const
{
    return intersectionPoint;
}
