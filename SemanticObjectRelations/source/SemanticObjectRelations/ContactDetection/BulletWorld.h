#pragma once

#include <btBulletDynamicsCommon.h>
#include <memory>


namespace semrel
{

/**
     * @brief Wrapper for bullet's btDiscreteDynamicsWorld that takes care of allocating
     * and keeping the necessary members.
     */
class BulletWorld
{

public:

    /**
     * @brief Create a new bullet world.
     */
    BulletWorld();

    const btDbvtBroadphase& getPairCache() const;
    const btDefaultCollisionConfiguration& getCollisionConfiguration() const;
    const btCollisionDispatcher& getDispatcher() const;
    const btSequentialImpulseConstraintSolver& getSolver() const;
    const btDiscreteDynamicsWorld& getWorld() const;

    /// Access the world.
    btDiscreteDynamicsWorld& operator *();
    /// Access the world (const).
    const btDiscreteDynamicsWorld& operator *() const;

    /// Access the world's members.
    btDiscreteDynamicsWorld* operator->();
    /// Access the world's members (const).
    const btDiscreteDynamicsWorld* operator->() const;

private:

    // Allocation should happen in this order.
    std::unique_ptr<btDbvtBroadphase> pairCache;
    std::unique_ptr<btDefaultCollisionConfiguration> collisionConfiguration;
    std::unique_ptr<btCollisionDispatcher> dispatcher;
    std::unique_ptr<btSequentialImpulseConstraintSolver> solver;

    std::unique_ptr<btDiscreteDynamicsWorld> world;

};


}


