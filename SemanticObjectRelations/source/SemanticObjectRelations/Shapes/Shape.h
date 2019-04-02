#pragma once

#include <iosfwd>
#include <memory>
#include <vector>

#include <Eigen/Geometry>

#include <boost/serialization/strong_typedef.hpp>

#include "EigenTypedefs.h"
#include "TriMesh.h"


// forward declaration of bullet's btCollisionShape
class btCollisionShape;


namespace semrel
{

/// A shape's ID for arbitrary usage.
BOOST_STRONG_TYPEDEF(long, ShapeID)
/// Output stream operator for ShapeID.
std::ostream& operator <<(std::ostream& os, const ShapeID& id);


class Sphere;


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
    
    /// Construct Shape with given ID.
    explicit Shape(ShapeID id = ShapeID(0));

    /// Virtual destructor.
    virtual ~Shape() = default;


    /// Get the ID.
    ShapeID getID() const;
    /// Set the ID.
    void setID(ShapeID id);

    
    // POSE
    
    /// Get the position.
    virtual Eigen::Vector3f getPosition() const = 0;
    /// Set the position.
    virtual void setPosition(const Eigen::Vector3f& position) = 0;
    /// Get the orientation.
    virtual Eigen::Quaternionf getOrientation() const = 0;
    /// Set the orientation.
    virtual void setOrientation(const Eigen::Quaternionf& orientation) = 0;

    
    // TRIANGLE MESH
    
    /**
     * @brief Get a triangle mesh in the local coordinate system (centered
     * around the origin).
     */
    virtual TriMesh getTriMeshLocal() const = 0;
    /**
     * @brief Get a triangle mesh in the global coordinate system.
     *
     * This is the result of applying the transformation specificed by getPosition()
     * and getOrientation() to the local triangle mesh (getTriMeshLocal()).
     */
    TriMesh getTriMesh() const;


    // BOUNDING BOX

    /**
     * @brief Get the axis aligned bounding box (AABB) in the local coordinate system.
     *
     * The returned matrix is structured as follows:
     *    min    max
     * [ min_x  max_x ]  <- x
     * [ min_y  max_y ]  <- y
     * [ min_z  max_z ]  <- z
     */
    virtual Eigen::Matrix<float, 3, 2> getAABBLocal() const;
    /// Get the axis aligned bounding box (AABB) in the global coordinate system.
    /// @return a matrix structured as by getAABBLocal().
    virtual Eigen::Matrix<float, 3, 2> getAABB() const;

    /**
     * @brief Get the radius of the bounding sphere.
     * That is, the radius of the smallest sphere centered at the origin of 
     * the local coordinate system that encompasses the whole shape).
     */
    virtual float getBoundingSphereRadius() const = 0;
    /// Get the bounding sphere in the local coordinate system (with position = 0).
    /// The returned Sphere's ID is the ID of this.
    virtual Sphere getBoundingSphereLocal() const;
    /// Get the bounding sphere in the global coordinate system (with position = this->getPosition()).
    /// The returned Sphere's ID is the ID of this.
    virtual Sphere getBoundingSphere() const;

    
    // MISC

    /// Get the name of the shape type.
    virtual std::string name() const;

    /// @brief Get a short prefix for the tag.
    /// By default, uses the first three letters of `name()`.
    virtual std::string tagPrefix() const;
    
    /// Get a short string "[type]_[id]"
    /// Calls `tagPrefix()` for [type] (by default, the first three letters of `name()`).
    std::string tag() const;

    /// Get a human readable string representation of this Shape.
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

    
    /// Return a bullet BtCollisionShape of this shape.
    virtual std::unique_ptr<btCollisionShape> getBulletCollisionShape(float margin = 0) const = 0;

    /// Increase the shape size by the given margin.
    virtual void addMargin(float margin) = 0;
    
    
protected:
    
    /// Print the vector to a string (helper for str() in derived classes).
    static std::string toString(const Eigen::Vector3f& vector);
    /// Print the quaternion to a string (helper for str() in derived classes).
    static std::string toString(const Eigen::Quaternionf& quaternion);
    
    
private:
    
    /// The shape's ID.
    ShapeID id {0};
    
};


using ShapePtr = std::unique_ptr<Shape>;


/**
 * @brief A list of Shapes.
 * 
 * A container class for Shape instances extended with some utility functions
 * for searching by ShapeID and stream output. Technically, this is a 
 * std::vector of std::unique_ptrs to Shape instances. It is designed to be 
 * the single unique place where Shape instances are kept.
 * 
 * As publicly inheriting from std::vector (and other STL containers)
 * is highly discouraged [1], this class privately inherits from std::vector
 * and forwards most of std::vector's interface.
 * 
 * [1] https://stackoverflow.com/questions/4353203/thou-shalt-not-inherit-from-stdvector
 */
class ShapeList : private std::vector<std::unique_ptr<Shape>>
{
public:
    
    // Inherit constructor.
    using vector::vector;
    // Inherit operator=().
    using vector::operator=;
    
    
    // Forwarding of std::vector's interface.
    using vector::assign;
    using vector::at;
    using vector::back;
    using vector::begin;
    using vector::cbegin;
    using vector::cend;
    using vector::clear;
    using vector::crbegin;
    using vector::crend;
    using vector::emplace;
    using vector::emplace_back;
    using vector::empty;
    using vector::end;
    using vector::erase;
    using vector::front;
    using vector::insert;
    using vector::pop_back;
    using vector::push_back;
    using vector::rbegin;
    using vector::rend;
    using vector::reserve;
    using vector::resize;
    using vector::shrink_to_fit;
    using vector::size;
    using vector::operator[];
    
    
    /// Indicate whether the shape list contains a shape with the given ID.
    bool containsShapeID(ShapeID id) const;
    
    /// Search the list for a shape with the given ID and return a pointer to it.
    /// Returns nullptr if there is no shape with the given ID.
    Shape* findShapeByID(ShapeID id);
    const Shape* findShapeByID(ShapeID id) const;
    
    /// Write a human readable string representation of this ShapeList to os.
    friend std::ostream& operator <<(std::ostream& os, const ShapeList& shapeList);
};




}
