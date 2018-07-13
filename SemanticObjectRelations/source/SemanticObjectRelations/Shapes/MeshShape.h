#pragma once

#include "Shape.h"

namespace semrel
{

/**
     * @brief A shape represented by a triangle mesh.
     *
     * A mesh shape has a position and orientation w.r.t. its parent coordinate frame,
     * as well a triangle mesh (TriMesh) located in the local coordinate frame.
     */
class MeshShape : public Shape
{
public:
    
    /// Initialize with zero position and orientation and empty mesh, with optional ID.
    explicit MeshShape(ShapeID id = ShapeID(0));
    /// Initialize with given position, orientation, optional ID, and empty mesh.
    MeshShape(const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation,
              ShapeID id = ShapeID(0));
    /// Initialize with zero position and orientation and given mesh, and optional ID.
    explicit MeshShape(const TriMesh& mesh, ShapeID id = ShapeID(0));
    /// Initialize with given position, orientation, mesh, and optional ID.
    MeshShape(const Eigen::Vector3f& position, const Eigen::Quaternionf& orientation,
              const TriMesh& mesh, ShapeID id = ShapeID(0));
    
    
    // Shape interface
    Eigen::Vector3f getPosition() const override;
    void setPosition(const Eigen::Vector3f& position) override;
    
    Eigen::Quaternionf getOrientation() const override;
    void setOrientation(const Eigen::Quaternionf& orientation) override;
    
    TriMesh getTriMeshLocal() const override;
    
    std::string name() const override;
    
    std::string str() const override;
    
    LineIntersectionResult intersectWithLine(const ParametrizedLine3f& line, bool asRay) const override;
    std::unique_ptr<btCollisionShape> getBulletCollisionShape(float margin = 0) const override;
    
    // MeshShape interface
    
    /// Returns a reference to the triangle mesh.
    TriMesh& mesh();
    const TriMesh& mesh() const;
    
private:
    
    /// The position.
    Eigen::Vector3f position = Eigen::Vector3f::Zero();
    /// The orientation.
    Eigen::Quaternionf orientation = Eigen::Quaternionf::Identity();
    /// The triangle mesh (in local frame).
    TriMesh mesh_;
    
};

}
