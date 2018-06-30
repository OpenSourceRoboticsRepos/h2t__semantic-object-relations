#include "BulletWorld.h"

namespace semrel
{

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
    world.reset(nullptr);
    solver.reset(nullptr);
    dispatcher.reset(nullptr);
    collisionConfiguration.reset(nullptr);
    pairCache.reset(nullptr);
}

void BulletWorld::reset()
{
    clear();
    pairCache.reset(new btDbvtBroadphase());
    collisionConfiguration.reset(new btDefaultCollisionConfiguration());
    dispatcher.reset(new btCollisionDispatcher(collisionConfiguration.get()));
    solver.reset(new btSequentialImpulseConstraintSolver());
    world.reset(new btDiscreteDynamicsWorld(
                dispatcher.get(), pairCache.get(), solver.get(), collisionConfiguration.get()));
}

const btDbvtBroadphase& BulletWorld::getPairCache() const
{
    return *pairCache;
}

const btDefaultCollisionConfiguration& BulletWorld::getCollisionConfiguration() const
{
    return *collisionConfiguration;
}

const btCollisionDispatcher& BulletWorld::getDispatcher() const
{
    return *dispatcher;
}

const btSequentialImpulseConstraintSolver& BulletWorld::getSolver() const
{
    return *solver;
}

const btDiscreteDynamicsWorld& BulletWorld::getWorld() const
{
    return *world;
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

}
