#include "BulletRigidBody.h"

using namespace semrel;

BulletRigidBody::BulletRigidBody()
{

}

BulletRigidBody::BulletRigidBody(const Shape& shape, float margin)
{
    // get bullet collision shape depending on shape type
    bulletShape = std::move(shape.getBulletCollisionShape(margin));
    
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
