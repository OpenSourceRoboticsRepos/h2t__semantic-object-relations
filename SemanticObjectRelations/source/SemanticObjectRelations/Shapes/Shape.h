#pragma once

#include <memory>

#include <boost/strong_typedef.hpp>

#include <Eigen/Eigen>

#include "EigenTypedefs.h"
#include "TriMesh.h"


namespace semrel
{

    /// A shape's ID for arbitrary usage.
    BOOST_STRONG_TYPEDEF(long, ShapeID)

    std::ostream& operator <<(std::ostream& os, const ShapeID& id);

    
    /// Possible shape types.
    enum class ShapeType 
    {
        BOX, CYLINDER, SPHERE, TRIMESH
    };

    struct LineIntersectionResult
    {
        /// True if an intersection has been found, false otherwise.
        bool found;
        /// The intersection line parameter if found.
        float parameter;
        /// The intersection point if found.
        Eigen::Vector3f point;
    };

    
    /**
     * @brief A geometric shape in 3D space.
     * 
     * A shape has a position and an orientation in its parent coordinate frame.
     * Every shape has a numeric ID whose use is up to the user.
     * Every shape is representable by a triangle mesh (which may be only approximate).
     */
    class Shape
    {
        
    public:
        
        /// No initialization constructor.
        Shape();
        /// Construct Shape with given ID.
        Shape(ShapeID id);
        
        /// Virtual destructor.
        virtual ~Shape();

        
        /// Returns the ID.
        ShapeID getID() const;
        /// Sets the ID.
        void setID(ShapeID id);

        /// Returns the position.
        virtual Eigen::Vector3f getPosition() const = 0;
        /// Sets the position.
        virtual void setPosition(const Eigen::Vector3f& position) = 0;
        /// Returns the orientation.
        virtual Eigen::Quaternionf getOrientation() const = 0;
        /// Sets the orientation.
        virtual void setOrientation(const Eigen::Quaternionf& orientation) = 0;
        
        /**
         * @brief Returns a triangle mesh in the local coordinate system (centered 
         * around the origin).
         */
        virtual TriMesh getTriMeshLocal() const = 0;
        /**
         * @brief Returns a triangle mesh in the global coordinate system.
         * 
         * This is the result of applying the transformation specificed by getPosition() 
         * and getOrientation() to the local triangle mesh (getTriMeshLocal()).
         */
        TriMesh getTriMesh() const;

        
        /// Return the name of the shape type.
        virtual std::string name() const;

        /// Return the shape's type.
        virtual ShapeType type() const = 0;

        /**
         * @brief Returns a short string "[type]_[id]"
         * Uses the first three letters of Shape::name().
         */
        std::string tag() const;

        
        /// Writes a human readable string representation of this Shape to os.
        friend std::ostream& operator<<(std::ostream& os, const Shape& s);
        /// Returns a human readable string representation of this Shape.
        virtual std::string str() const;

        /**
         * @brief Computes the intersection between this shape and a line or ray.
         *
         * This method computes the point of intersection between a parametrized line and a
         * shape object which is closest to the line's origin.
         * If asRay is true (default), only intersections in the positive direction of the
         * line are considered. If asRay is false, the point of intersection with the smallest
         * absolute distance to the line's origin is kept.
         */
        virtual LineIntersectionResult intersectWithLine(const ParametrizedLine3f& line, bool asRay = true) const = 0;

        
    private:
        
        /// The shape's ID.
        ShapeID id {0};

    };


    using ShapePtr = std::shared_ptr<Shape>;
    
}
