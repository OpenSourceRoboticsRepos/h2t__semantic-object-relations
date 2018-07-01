#include "BulletRigidBody.h"

using namespace semrel;

BulletRigidBody::BulletRigidBody()
{

}

BulletRigidBody::BulletRigidBody(const Shape& shape, float margin)
{
    // @Cleanup: This is not extensible. Should we just use the TriMesh for every object?
    if (auto* box = dynamic_cast<const Box*>(&shape))
    {
        initShape(*box, margin);
    }
    else if (auto* cylinder = dynamic_cast<const Cylinder*>(&shape))
    {
        initShape(*cylinder, margin);
    }
    else if (auto* sphere = dynamic_cast<const Sphere*>(&shape))
    {
        initShape(*sphere, margin);
    }
    else if (auto* mesh = dynamic_cast<const MeshShape*>(&shape))
    {
        initShape(*mesh, margin);
    }
    else
    {
        throw std::runtime_error("Unhandled shape type: " + shape.str());
    }
}

void BulletRigidBody::initShape(const Box& box, float margin)
{
    // bullet uses half extents
    Eigen::Vector3f dims = box.getExtents() * 0.5 + margin * Eigen::Vector3f(1, 1, 1);
    bulletShape.reset(new btBoxShape(eigenToBullet(dims)));

    finishRigidBody(box);
}

void BulletRigidBody::initShape(const Cylinder& cylinder, float margin)
{
    // btCylinderShape is Y-aligned => half extents x and z = radius, half extent y = height/2
    float radius = cylinder.getRadius() + margin;
    float halfHeight = cylinder.getHeight() * 0.5 + margin;
    bulletShape.reset(new btCylinderShape(btVector3(radius, halfHeight, radius)));

    finishRigidBody(cylinder);
}

void BulletRigidBody::initShape(const Sphere& sphere, float margin)
{
    float radius = sphere.getRadius() + margin;
    bulletShape.reset(new btSphereShape(radius));

    finishRigidBody(sphere);
}

void BulletRigidBody::initShape(const MeshShape& meshShape, float margin)
{
    TriMesh trimesh = meshShape.getTriMesh();
    btTriangleMesh* btTrimesh = new btTriangleMesh();
    
    // add margin to all vertices
    for (Eigen::Vector3f& vertex : trimesh.getVertices())
    {
        vertex += margin * vertex.normalized();
    }
    
    for (const TriMesh::Triangle& tri : trimesh.getTriangles())
    {
        btTrimesh->addTriangle(eigenToBullet(trimesh.getVertex(tri.v0)),
                               eigenToBullet(trimesh.getVertex(tri.v1)),
                               eigenToBullet(trimesh.getVertex(tri.v2)));
    }

    bulletShape.reset(new btBvhTriangleMeshShape(btTrimesh, true));
    finishRigidBody(meshShape);
}


void BulletRigidBody::finishRigidBody(const Shape& shape)
{
    bulletMotionState.reset(new btDefaultMotionState(
                btTransform(eigenToBullet(shape.getOrientation()),
                            eigenToBullet(shape.getPosition()))));
    
    btScalar mass = 1;
    btVector3 inertia(0, 0, 0);
    bulletShape->calculateLocalInertia(mass, inertia);

    btRigidBody::btRigidBodyConstructionInfo ci(
                mass, bulletMotionState.get(), bulletShape.get(), inertia);
    bulletRigidBody.reset(new btRigidBody(ci));
    this->shape = &shape;
}


btVector3 BulletRigidBody::eigenToBullet(const Eigen::Vector3f& v)
{
    return btVector3(v(0), v(1), v(2));
}

btQuaternion BulletRigidBody::eigenToBullet(const Eigen::Quaternionf& q)
{
    return btQuaternion(q.x(), q.y(), q.z(), q.w());
}


const btRigidBody& BulletRigidBody::getRigidBody() const
{
    return *bulletRigidBody;
}

const Shape* BulletRigidBody::getShape() const
{
    return shape;
}

btRigidBody* BulletRigidBody::get()
{
    return bulletRigidBody.get();
}

const btRigidBody* BulletRigidBody::get() const
{
    return bulletRigidBody.get();
}

const btMotionState& BulletRigidBody::getMotionState() const
{
    return *bulletMotionState;
}

const btCollisionShape& BulletRigidBody::getBulletShape() const
{
    return *bulletShape;
}

btRigidBody& BulletRigidBody::operator *()
{
    return *bulletRigidBody;
}

const btRigidBody& BulletRigidBody::operator *() const
{
    return *bulletRigidBody;
}

btRigidBody* BulletRigidBody::operator->()
{
    return bulletRigidBody.get();
}

const btRigidBody* BulletRigidBody::operator->() const
{
    return bulletRigidBody.get();
}
