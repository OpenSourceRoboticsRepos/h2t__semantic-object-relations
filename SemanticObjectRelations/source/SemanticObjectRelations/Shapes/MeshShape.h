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
        friend std::ostream& operator<<(std::ostream& os, const MeshShape& m);
    public:
        
        /// Initialize with zero position and orientation and empty mesh, with optional ID.
        MeshShape(ShapeID id = ShapeID(0));
        /// Initialize with given position and orientation and empty mesh.
        MeshShape(const Eigen::Vector3f& position, Eigen::Quaternionf& orientation);
        /// Inizialize with zero position and orientation and given mesh.
        MeshShape(const TriMesh& mesh);
        /// Inizialize with given position, orientation and mesh.
        MeshShape(const Eigen::Vector3f& position, Eigen::Quaternionf& orientation,
                  const TriMesh& mesh);
        
        
        Eigen::Vector3f getPosition() const override;
        void setPosition(const Eigen::Vector3f& position) override;
        
        Eigen::Quaternionf getOrientation() const override;
        void setOrientation(const Eigen::Quaternionf& orientation) override;

        /// Returns a reference to the triangle mesh.
        TriMesh& mesh();
        const TriMesh& mesh() const;
        TriMesh getTriMeshLocal() const override;
        
        std::string name() const override;
        ShapeType type() const override;
        
        std::string str() const override;
        
        LineIntersectionResult intersectWithLine(const ParametrizedLine3f &line, bool asRay) const override;
        
    private:
        
        /// The position.
        Eigen::Vector3f position = Eigen::Vector3f::Zero();
        /// The orientation.
        Eigen::Quaternionf orientation = Eigen::Quaternionf::Identity();
        /// The triangle mesh (in local frame).
        TriMesh mesh_;
    };
    
    
    using MeshShapePtr = std::shared_ptr<MeshShape>;
    
    MeshShapePtr shapeToMeshShape(ShapePtr shapePtr);

}
