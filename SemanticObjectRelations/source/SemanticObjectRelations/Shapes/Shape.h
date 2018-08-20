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

std::ostream& operator <<(std::ostream& os, const ShapeID& id);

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


    /**
     * @brief Returns a short string "[type]_[id]"
     * Uses the first three letters of Shape::name().
     */
    std::string tag() const;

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

    
    /// Return a bullet BtCollisionShape of this shape.
    virtual std::unique_ptr<btCollisionShape> getBulletCollisionShape(float margin = 0) const = 0;

    /// Increase the shape size by the given margin.
    virtual void addMargin(float margin) = 0;
    
    
private:
    
    /// The shape's ID.
    ShapeID id {0};
    
};


class ShapeList : public std::vector<std::unique_ptr<Shape>>
{
public:
    
    using std::vector<std::unique_ptr<Shape>>::vector;
    
    /// Indicates whether the shape list containts a shape with the fiven ID.
    bool containsShapeID(ShapeID id) const;
    /// Searches the list for a shape with the givden ID and returns a pointer to it.
    /// Returns nullptr if there is no shape with the given ID.
    Shape* findShapeByID(ShapeID id);
    const Shape* findShapeByID(ShapeID id) const;
    
    /// Writes a human readable string representation of this Shape to os.
    friend std::ostream& operator <<(std::ostream& os, const ShapeList& shapeList);
};




}
