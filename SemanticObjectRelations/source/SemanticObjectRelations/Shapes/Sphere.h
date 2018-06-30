#pragma once

#include "Shape.h"


namespace semrel
{

    /**
     * @brief A sphere in 3D space.
     * 
     * A sphere has a position (its center) and radius, but no orientation. 
     * (getOrientation() always returns Identity, and setOrientation() is ignored.)
     */
    class Sphere : public Shape
    {
    public:

        /// Initialize everything to zero, with optional ID.
        Sphere(ShapeID id = ShapeID(0));
        /// Initialize with position and radius.
        Sphere(Eigen::Vector3f position, float radius);
        /// Initialize with ID, position and radius.
        Sphere(ShapeID id, Eigen::Vector3f position, float radius);

        
        Eigen::Vector3f getPosition() const override;
        void setPosition(const Eigen::Vector3f& position) override;

        Eigen::Quaternionf getOrientation() const override;
        void setOrientation(const Eigen::Quaternionf& orientation) override;

        
        /// Returns the radius.
        float getRadius() const;
        /// Sets the radius.
        void setRadius(float radius);

        
        TriMesh getTriMeshLocal() const override;

        std::string name() const override;
        ShapeType type() const override;

        friend std::ostream& operator<<(std::ostream& os, const Sphere& s);
        std::string str() const override;

        LineIntersectionResult intersectWithLine(const ParametrizedLine3f &line, bool asRay) const override;

    private:
        
        /// The position.
        Eigen::Vector3f position = Eigen::Vector3f::Zero();
        /// The radius.
        float radius = 0;

        // A sphere does not have a meaningful orientation.
    };


    using SpherePtr = std::shared_ptr<Sphere>;

    SpherePtr shapeToSphere(ShapePtr shapePtr);

}

