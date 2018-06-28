#include "BulletRigidBody.h"

using namespace semrel;

BulletRigidBody::BulletRigidBody()
{

}

BulletRigidBody::BulletRigidBody(const ShapePtr shape, float margin)
{
    switch (shape->type())
    {
        case ShapeType::BOX:
            initShape(std::static_pointer_cast<Box>(shape), margin);
            break;
        case ShapeType::CYLINDER:
            initShape(std::static_pointer_cast<Cylinder>(shape), margin);
            break;
        case ShapeType::SPHERE:
            initShape(std::static_pointer_cast<Sphere>(shape), margin);
            break;
        case ShapeType::TRIMESH:
            initShape(std::static_pointer_cast<MeshShape>(shape), margin);
            break;
        default:
            // ignore everything else
            break;
    }
}

BulletRigidBody::BulletRigidBody(const BoxPtr box, float margin)
{
    initShape(box, margin);
}

BulletRigidBody::BulletRigidBody(const CylinderPtr cylinder, float margin)
{
    initShape(cylinder, margin);
}

BulletRigidBody::BulletRigidBody(const SpherePtr sphere, float margin)
{
    initShape(sphere, margin);
}

BulletRigidBody::BulletRigidBody(const MeshShapePtr mesh, float margin)
{
    initShape(mesh, margin);
}


void BulletRigidBody::initShape(const BoxPtr box, float margin)
{
    // bullet uses half extents
    Eigen::Vector3f dims = box->getExtents() * 0.5 + margin * Eigen::Vector3f(1, 1, 1);
    bulletShape = std::make_shared<btBoxShape>(eigenToBullet(dims));

    finishRigidBody(box);
}

void BulletRigidBody::initShape(const CylinderPtr cylinder, float margin)
{
    // btCylinderShape is Y-aligned => half extents x and z = radius, half extent y = height/2
    float radius = cylinder->getRadius() + margin;
    float halfHeight = cylinder->getHeight() * 0.5 + margin;
    bulletShape = std::make_shared<btCylinderShape>(btVector3(radius, halfHeight, radius));

    finishRigidBody(cylinder);
}

void BulletRigidBody::initShape(const SpherePtr sphere, float margin)
{
    float radius = sphere->getRadius() + margin;
    bulletShape = std::make_shared<btSphereShape>(radius);

    finishRigidBody(sphere);
}

void BulletRigidBody::initShape(const MeshShapePtr meshShape, float margin)
{
    TriMesh trimesh = meshShape->getTriMesh();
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
   
    bulletShape = std::make_shared<btBvhTriangleMeshShape>(btTrimesh, true);
    finishRigidBody(meshShape);
}


void BulletRigidBody::finishRigidBody(const ShapePtr& shape)
{
    bulletMotionState = std::make_shared<btDefaultMotionState>(
                      btTransform(eigenToBullet(shape->getOrientation()), 
                                  eigenToBullet(shape->getPosition())));
    
    btScalar mass = 1;
    btVector3 inertia(0, 0, 0);
    bulletShape->calculateLocalInertia(mass, inertia);

    btRigidBody::btRigidBodyConstructionInfo ci(
                mass, bulletMotionState.get(), bulletShape.get(), inertia);
    bulletRigidBody = std::make_shared<btRigidBody>(ci);
    setID(shape->getID());
}


btVector3 BulletRigidBody::eigenToBullet(const Eigen::Vector3f& v)
{
    return btVector3(v(0), v(1), v(2));
}

btQuaternion BulletRigidBody::eigenToBullet(const Eigen::Quaternionf& q)
{
    return btQuaternion(q.x(), q.y(), q.z(), q.w());
}


std::shared_ptr<btRigidBody> BulletRigidBody::getRigidBody() const
{
    return bulletRigidBody;
}

void BulletRigidBody::setID(ShapeID id)
{
    this->id = id;
}

ShapeID BulletRigidBody::getID() const
{
    return id;
}

btRigidBody* BulletRigidBody::get()
{
    return bulletRigidBody.get();
}

const btRigidBody* BulletRigidBody::get() const
{
    return bulletRigidBody.get();
}

std::shared_ptr<btMotionState> BulletRigidBody::getMotionState() const
{
    return bulletMotionState;
}

std::shared_ptr<btCollisionShape> BulletRigidBody::getBulletShape() const
{
    return bulletShape;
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
