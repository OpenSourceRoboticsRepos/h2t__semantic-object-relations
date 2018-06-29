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
         * @brief Create a new world (initialized by default).
         * 
         * If init is false, *this will not be initialized.
         * To initialize it afterwards, call reset().
         * @param init if false, no initialization is done
         */
        BulletWorld(bool init = true);

        
        /// Clears all allocated members, including the world.
        /// Before using this instance again, call reset().
        void clear();
        /// Resets the world (free the current world and create a new one).
        /// Afterwards, this BulletWorld will be as if it was freshly constructed.
        void reset();
        
        std::shared_ptr<btDbvtBroadphase> getPairCache() const;
        std::shared_ptr<btDefaultCollisionConfiguration> getCollisionConfiguration() const;
        std::shared_ptr<btCollisionDispatcher> getDispatcher() const;
        std::shared_ptr<btSequentialImpulseConstraintSolver> getSolver() const;
        std::shared_ptr<btDiscreteDynamicsWorld> getWorld() const;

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
        std::shared_ptr<btDbvtBroadphase> pairCache;
        std::shared_ptr<btDefaultCollisionConfiguration> collisionConfiguration;
        std::shared_ptr<btCollisionDispatcher> dispatcher;
        std::shared_ptr<btSequentialImpulseConstraintSolver> solver;

        std::shared_ptr<btDiscreteDynamicsWorld> world;

    };


}


