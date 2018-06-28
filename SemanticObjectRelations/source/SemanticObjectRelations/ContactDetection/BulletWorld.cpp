#include "BulletWorld.h"

using namespace semrel;

BulletWorld::BulletWorld(bool init)
{
    if (init)
    {
        reset();
    }
}

void BulletWorld::clear()
{
    // reverse order of allocation
    world = nullptr;
    solver = nullptr;
    dispatcher = nullptr;
    collisionConfiguration = nullptr;
    pairCache = nullptr;
}

void BulletWorld::reset()
{
    clear();
    pairCache = std::make_shared<btDbvtBroadphase>();
    collisionConfiguration = std::make_shared<btDefaultCollisionConfiguration>();
    dispatcher = std::make_shared<btCollisionDispatcher>(collisionConfiguration.get());
    solver = std::make_shared<btSequentialImpulseConstraintSolver>();
    world = std::make_shared<btDiscreteDynamicsWorld>(
                dispatcher.get(), pairCache.get(), solver.get(), collisionConfiguration.get());
}

std::shared_ptr<btDbvtBroadphase> BulletWorld::getPairCache() const
{
    return pairCache;
}

std::shared_ptr<btDefaultCollisionConfiguration> BulletWorld::getCollisionConfiguration() const
{
    return collisionConfiguration;
}

std::shared_ptr<btCollisionDispatcher> BulletWorld::getDispatcher() const
{
    return dispatcher;
}

std::shared_ptr<btSequentialImpulseConstraintSolver> BulletWorld::getSolver() const
{
    return solver;
}

std::shared_ptr<btDiscreteDynamicsWorld> BulletWorld::getWorld() const
{
    return world;
}

btDiscreteDynamicsWorld& BulletWorld::operator *()
{
    return *world;
}

const btDiscreteDynamicsWorld& BulletWorld::operator *() const
{
    return *world;
}

btDiscreteDynamicsWorld* BulletWorld::operator->()
{
    return world.get();
}

const btDiscreteDynamicsWorld* BulletWorld::operator->() const
{
    return world.get();
}
