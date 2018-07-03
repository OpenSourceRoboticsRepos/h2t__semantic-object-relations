#include "BulletRigidBody.h"

#include <SemanticObjectRelations/Shapes/Shape.h>

namespace semrel
{

BulletRigidBody::BulletRigidBody(const Shape& shape, float margin)
{
    // get bullet collision shape depending on shape type
    bulletShape = shape.getBulletCollisionShape(margin);
    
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

}
