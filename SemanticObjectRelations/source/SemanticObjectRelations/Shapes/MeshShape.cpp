#include "MeshShape.h"

#include <btBulletDynamicsCommon.h>


namespace semrel
{

MeshShape::MeshShape(ShapeID id) : 
    Shape(id)
{}

MeshShape::MeshShape(const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation, 
                     ShapeID id) :
    Shape(id), position(position), orientation(orientation)
{}

MeshShape::MeshShape(const TriMesh& mesh, ShapeID id) :
    Shape(id), _mesh(new TriMesh(mesh))
{}

MeshShape::MeshShape(const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation,
                     const TriMesh& mesh, ShapeID id) : 
    Shape(id), position(position), orientation(orientation), _mesh(new TriMesh(mesh))
{}

MeshShape::MeshShape(const MeshShape& other) : 
    Shape(other.getID()),
    position(other.position), orientation(other.orientation), _mesh(new TriMesh(*other._mesh))
{}

MeshShape::MeshShape(MeshShape&& other) : 
    Shape(other.getID()),
    position(other.position), orientation(other.orientation), _mesh(std::move(other._mesh))
{}

Eigen::Vector3f MeshShape::getPosition() const
{
    return position;
}

void MeshShape::setPosition(const Eigen::Vector3f& position)
{
    this->position = position;
}

Eigen::Quaternionf MeshShape::getOrientation() const
{
    return orientation;
}

void MeshShape::setOrientation(const Eigen::Quaternionf& orientation)
{
    this->orientation = orientation;
}

TriMesh& MeshShape::mesh()
{
    return *_mesh;
}

const TriMesh& MeshShape::mesh() const
{
    return *_mesh;
}

MeshShape& MeshShape::operator=(const MeshShape& other)
{
    if (this != &other)
    {
        this->position = other.position;
        this->orientation = other.orientation;
        this->_mesh.reset(new TriMesh(*other._mesh));
    }
    return *this;
}

MeshShape& MeshShape::operator=(MeshShape&& other)
{
    if (this != &other)
    {
        this->position = other.position;
        this->orientation = other.orientation;
        this->_mesh = std::move(other._mesh);
    }
    return *this;
}

TriMesh MeshShape::getTriMeshLocal() const
{
    return *_mesh;
}

float MeshShape::getBoundingSphereRadius() const
{
    float radiusSquared = 0;
    
    for (const auto& v : _mesh->getVertices())
    {
        radiusSquared = std::max(radiusSquared, v.squaredNorm());
    }
    
    return std::sqrt(radiusSquared);
}

std::string MeshShape::name() const
{
    return "MeshShape";
}

std::string MeshShape::str() const
{
    std::stringstream ss;
    ss << name() << " ["
       << "pos: (" << position(0) << " " << position(1) << " " << position(2) << ")"
       << ", ori: (" << orientation.w() << " | " << " " << orientation.x() << " "
       << orientation.y() << " " << orientation.z() << ")"
       << ", " << *_mesh
       << ", " << this->Shape::str()
       << "]";
    return ss.str();
}

LineIntersectionResult MeshShape::intersectWithLine(const ParametrizedLine3f& line, bool asRay) const
{
    TriMesh const& mesh = this->mesh();
    
    const Eigen::Vector3f& origin = line.origin();
    const Eigen::Vector3f& dir = line.direction();
    
    bool hit = false;
    
    float tMin = std::numeric_limits<float>::max();
    
    for (const TriMesh::Triangle& triangle : mesh.getTriangles())
    {
        // from: http://fileadmin.cs.lth.se/cs/Personal/Tomas_Akenine-Moller/raytri/
        
        const Eigen::Vector3f& v0 = mesh.getVertex(triangle.v0);
        const Eigen::Vector3f& v1 = mesh.getVertex(triangle.v1);
        const Eigen::Vector3f& v2 = mesh.getVertex(triangle.v2);
        
        Eigen::Vector3f edge2 = v2 - v0;
        Eigen::Vector3f edge1 = v1 - v0;
        
        Eigen::Vector3f pvec = dir.cross(edge2);
        
        float det = edge1.dot(pvec);
        
        // if determinant is near zero, the ray lies in plane of triangle
        if (std::abs(det) < 1e-6f)
        {
            continue;
        }
        
        float detInv = 1.f / det;
        
        // calculate distance from v0 to origin
        Eigen::Vector3f tvec = origin - v0;
        
        // calculate U parameter and test bounds
        float u = tvec.dot(pvec) * detInv;
        if (u < 0.f || u > 1.f)
        {
            continue;
        }
        
        // prepare to test V parameter
        Eigen::Vector3f qvec = tvec.cross(edge1);
        
        // calculate V parameter and test bounds
        float v = dir.dot(qvec) * detInv;
        if (v < 0.f || u + v > 1.f)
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
    
    LineIntersectionResult result;
    result.found = hit;
    if (result.found)
    {
        result.parameter = tMin;
        result.point = line.pointAt(tMin);
    }
    return result;
}

std::unique_ptr<btCollisionShape> MeshShape::getBulletCollisionShape(float margin) const
{
    TriMesh trimesh = getTriMesh();
    btTriangleMesh* btTrimesh = new btTriangleMesh();
    
    // add margin to all vertices
    for (Eigen::Vector3f& vertex : trimesh.getVertices())
    {
        vertex += margin * vertex.normalized();
    }
    
    auto eigenToBullet = [](const Eigen::Vector3f& v)
    {
        auto vc = v.cast<btScalar>();
        return btVector3(vc(0), vc(1), vc(2));
    };
    
    for (const TriMesh::Triangle& tri : trimesh.getTriangles())
    {
        btTrimesh->addTriangle(eigenToBullet(trimesh.getVertex(tri.v0)),
                               eigenToBullet(trimesh.getVertex(tri.v1)),
                               eigenToBullet(trimesh.getVertex(tri.v2)));
    }

    return std::unique_ptr<btCollisionShape>(new btBvhTriangleMeshShape(btTrimesh, true));
}

void MeshShape::addMargin(float margin)
{
    // add margin to all vertices
    for (Eigen::Vector3f& vertex : _mesh->getVertices())
    {
        vertex += margin * vertex.normalized();
    }
}

}
