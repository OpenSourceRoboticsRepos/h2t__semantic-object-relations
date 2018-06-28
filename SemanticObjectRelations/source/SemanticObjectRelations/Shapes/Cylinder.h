#pragma once

#include "Shape.h"


namespace semrel
{

    /**
     * @brief A cylinder in 3D space.
     * 
     * A cylinder has a position (its center) and a direction of its central axis
     * (axis of rotational symmetry), along with a radius and height (distance from top 
     * to bottom). 
     * The standard orientation of a cylinder corresponds to a central axis aligned with the Y-axis.
     * The central axis can be represented by a parametrized line (with origin and direction).
     */
    class Cylinder : public Shape
    {
    public:

        /// Inizialize everything with zero with optional ID.
        Cylinder(ShapeID id = ShapeID(0));

        /// Construct a cylinder from position and direction, radius and height.
        Cylinder(const Eigen::Vector3f& position, const Eigen::Vector3f& direction,
                 float radius, float height = 0);

        /// Construct a cylinder from a ParametrizedLine (position and direction), radius and height.
        Cylinder(const Eigen::ParametrizedLine3f& centralAxis,
                 float radius, float height = 0);

        
        virtual Eigen::Vector3f getPosition() const override;
        virtual void setPosition(const Eigen::Vector3f& position) override;

        /// Return the axis direction (normalized).
        Eigen::Vector3f getAxisDirection() const;
        /**
         * @brief Sets the axis direction.
         * If the given vector is not normalized, this function takes care of normalizing.
         */
        void setAxisDirection(const Eigen::Vector3f& direction);

        
        /// Returns the orientation (w.r.t. a central axis aligned with the Y-axis).
        virtual Eigen::Quaternionf getOrientation() const override;
        /// Sets the orientation (w.r.t. a central axis aligned with the Y-axis).
        virtual void setOrientation(const Eigen::Quaternionf& orientation) override;

        /// Return the central axis as parametrized line.
        Eigen::ParametrizedLine3f getAxis() const;
        /// Set the central axis as parametrized line.
        void setAxis(const Eigen::ParametrizedLine3f& value);
        /// Set the central axis by position and direction.
        void setAxis(const Eigen::Vector3f& position, Eigen::Vector3f& direction);

        /// Returns the radius.
        float getRadius() const;
        /// Sets the radius.
        void setRadius(float value);

        /// Returns the height.
        float getHeight() const;
        /// Sets the height.
        void setHeight(float value);

        /// Indicates whether this cylinder's height is set (i.e. is not zero).
        bool hasHeight() const;

        /// Returns the top point of the cylinder (center of top circle).
        Eigen::Vector3f getTop() const;
        /// Returns the bottom point of the cylidner (center of bottom circle).
        Eigen::Vector3f getBottom() const;

        /// Returns the plane of the top circle, with the normal pointing outwards.
        Eigen::Hyperplane3f getTopPlane() const;
        /// Returns the plane of the bottom circle, with the normal pointing outwards.
        Eigen::Hyperplane3f getBottomPlane() const;

        
        virtual TriMesh getTriMeshLocal() const override;

        virtual std::string name() const override;
        virtual ShapeType type() const override;

        friend std::ostream& operator<<(std::ostream& os, const Cylinder& cyl);
        virtual std::string str() const override;


    private:

        /// The central axis (origin = cylinder center = position).
        Eigen::ParametrizedLine3f axis = Eigen::ParametrizedLine3f(
                    Eigen::Vector3f::Zero(), Eigen::Vector3f::UnitY());

        /// The radius.
        float radius = 0;
        /// The height (distance from top to bottom).
        float height = 0;

    };


    using CylinderPtr = std::shared_ptr<Cylinder>;

    CylinderPtr shapeToCylinder(ShapePtr shapePtr);

}
