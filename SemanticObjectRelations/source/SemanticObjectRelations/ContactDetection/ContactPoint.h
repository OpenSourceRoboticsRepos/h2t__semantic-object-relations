#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include <Eigen/Eigen>

namespace semrel
{

    /**
     * @brief Models one point of contact between two objects A and B.
     * 
     * A and B are referenced via shared pointers. A contact point consists 
     * of the position of contact (between A and B) and the contact normal. 
     * The "normal on A" points from A to B, and "the normal on B" points 
     * from B to A). Both normals are identical except their sign (nA = -nB).
     */
    class ContactPoint
    {
    public:

        /// No initialization constructor.
        ContactPoint();
        
        /**
         * Construct from given parameters (with normal on B).
         * @param normal    The normal (on A or B, as specified by normalOnB).
         * @param normalOnB True if given normal is on B, false if it is on A.
         */
        ContactPoint(ShapeID idA, ShapeID idB, 
                     const Eigen::Vector3f& position, 
                     const Eigen::Vector3f& normal, 
                     bool normalOnB = true);

        
        /// Get object A.
        ShapeID getIdA() const;
        /// Set object A.
        void setIdA(ShapeID id);

        /// Get object B.
        ShapeID getIdB() const;
        /// Set object B.
        void setIdB(ShapeID id);
        
        
        /// Get the position of contact.
        Eigen::Vector3f getPosition() const;
        /// Set the position of contact.
        void setPosition(const Eigen::Vector3f& value);

        /// Get the normal on A.
        Eigen::Vector3f getNormalOnA() const;
        /// Set the normal on A (getNormalOnB() will return `-value`).
        void setNormalOnA(const Eigen::Vector3f& value);
        
        /// Get the normal on B.
        Eigen::Vector3f getNormalOnB() const;
        /// Set the normal on B (getNormalOnA() will return `-value`).
        void setNormalOnB(const Eigen::Vector3f& value);

        
        friend std::ostream& operator<<(std::ostream& os, const ContactPoint& cp);

        
    private:

        /// The first object.
        ShapeID idA {-1};
        /// The second object.
        ShapeID idB {-1};

        /// The point of contact.
        Eigen::Vector3f position = Eigen::Vector3f::Zero();

        /// The normal on object B.
        Eigen::Vector3f normalOnB = Eigen::Vector3f::Zero();

    };

    
    /// Vector of ContactPoints.
    using ContactPointList = std::vector<ContactPoint>;

}

