#pragma once

#include <memory>
#include <btBulletDynamicsCommon.h>

#include <SemanticObjectRelations/Shapes/Shapes.h>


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
        BulletRigidBody(const ShapePtr shape, float margin = 0.0);
        /// Construct a box.
        BulletRigidBody(const BoxPtr box, float margin = 0.0);
        /// Construct a cylinder.
        BulletRigidBody(const CylinderPtr cylinder, float margin = 0.0);
        /// Construct a sphere.
        BulletRigidBody(const SpherePtr sphere, float margin = 0.0);
        /// Construct a triangle mesh.
        BulletRigidBody(const MeshShapePtr mesh, float margin = 0.0);

        
        std::shared_ptr<btCollisionShape> getBulletShape() const;
        std::shared_ptr<btMotionState> getMotionState() const;
        std::shared_ptr<btRigidBody> getRigidBody() const;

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
        void initShape(const BoxPtr box, float margin);
        void initShape(const CylinderPtr cylinder, float margin);
        void initShape(const SpherePtr sphere, float margin);
        void initShape(const MeshShapePtr mesh, float margin);

        /// Builds bulletMotionState and bulletRigidBody after shape has been set.
        void finishRigidBody(const ShapePtr& shape);


        std::shared_ptr<btCollisionShape> bulletShape;
        std::shared_ptr<btMotionState> bulletMotionState;
        std::shared_ptr<btRigidBody> bulletRigidBody;

        ShapeID id;
        
    };
}

