#include "MeshShape.h"

using namespace semrel;
using namespace Eigen;

MeshShape::MeshShape(ShapeID id) : Shape(id)
{
}

MeshShape::MeshShape(const Vector3f& position, Quaternionf& orientation) :
    position(position), orientation(orientation)
{
}

MeshShape::MeshShape(const TriMesh& mesh) : mesh_(mesh)
{
}

MeshShape::MeshShape(const Vector3f& position, Quaternionf& orientation, const TriMesh& mesh) :
    position(position), orientation(orientation), mesh_(mesh)
{
}

Vector3f MeshShape::getPosition() const
{
    return position;
}

void MeshShape::setPosition(const Vector3f& position)
{
    this->position = position;
}

Quaternionf MeshShape::getOrientation() const
{
    return orientation;
}

void MeshShape::setOrientation(const Quaternionf& orientation)
{
    this->orientation = orientation;
}

TriMesh&MeshShape::mesh()
{
    return mesh_;
}

TriMesh MeshShape::getTriMeshLocal() const
{
    return mesh_;
}

std::string MeshShape::name() const
{
    return "TriMesh";
}

ShapeType MeshShape::type() const
{
    return ShapeType::TRIMESH;
}

std::string MeshShape::str() const
{
    std::stringstream ss;
    ss << *this;
    return ss.str();
}



namespace semrel {

    std::ostream& operator<<(std::ostream& os, const MeshShape& m)
    {
        os << m.name() << " ["
           << "pos: (" << m.position(0) << " " << m.position(1) << " " << m.position(2) << ")"
           << ", ori: (" << m.orientation.w() << " | " << " " << m.orientation.x() << " "
           << m.orientation.y() << " " << m.orientation.z() << ")"
           << ", " << m.mesh_
           << ", " << static_cast<const Shape&>(m)
           << "]";
        return os;
    }


    MeshShapePtr shapeToMeshShape(ShapePtr shapePtr)
    {
        if (shapePtr->type() == ShapeType::TRIMESH)
        {
            return std::static_pointer_cast<MeshShape>(shapePtr);
        }
        else
        {
            throw std::invalid_argument("Given ShapePtr is not a MeshShape.");
        }
    }
}

