#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>

#include <btBulletDynamicsCommon.h>
#include <memory>

namespace semrel
{

/**
 * @brief Wrapper for bullet's btRigidBody. Takes care of allocating and
 * keeping the necessary arguments.
 *
 * On construction from a Shape object, the object size is increased by
 * the given margin.
 */
class BulletRigidBody
{
public:

    /// No initialization constructor.
    BulletRigidBody();

    /// Construct from a Shape. Delegates to the respective constructors.
    BulletRigidBody(const Shape& shape, float margin = 0.0);


    const btCollisionShape& getBulletShape() const;
    const btMotionState& getMotionState() const;
    const btRigidBody& getRigidBody() const;

    /// Get the object ID (bullet user index).
    ShapeID getID() const;
    /// Set the object ID (bullet user index).
    void setID(ShapeID id);

    /// Get the btRigidBody raw pointer.
    btRigidBody* get();
    /// Get the btRigidBody raw pointer.
    const btRigidBody* get() const;

    /// Access the rigid body.
    btRigidBody& operator *();
    /// Access the rigid body.
    const btRigidBody& operator *() const;

    /// Access the rigid body's members.
    btRigidBody* operator->();
    /// Access the rigid body's members (const).
    const btRigidBody* operator->() const;


private:

    static btVector3 eigenToBullet(const Eigen::Vector3f& v);
    static btQuaternion eigenToBullet(const Eigen::Quaternionf& q);

    // Construct bulletShape from the respective Shape object.
    void initShape(const Box& box, float margin);
    void initShape(const Cylinder& cylinder, float margin);
    void initShape(const Sphere& sphere, float margin);
    void initShape(const MeshShape& mesh, float margin);

    /// Builds bulletMotionState and bulletRigidBody after shape has been set.
    void finishRigidBody(const Shape& shape);


    std::unique_ptr<btCollisionShape> bulletShape;
    std::unique_ptr<btMotionState> bulletMotionState;
    std::unique_ptr<btRigidBody> bulletRigidBody;
    Shape* shape;

    ShapeID id;

};

}

