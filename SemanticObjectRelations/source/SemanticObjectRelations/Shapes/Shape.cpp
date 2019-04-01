#include "Shape.h"

#include "Sphere.h"


using namespace semrel;


Shape::Shape(ShapeID id) : id(id)
{
}

ShapeID Shape::getID() const
{
    return id;
}

void Shape::setID(ShapeID id)
{
    this->id = id;
}


std::string Shape::name() const
{
    return "Shape";
}

std::string Shape::tagPrefix() const
{
    return name().substr(0, 3);
}

std::string Shape::tag() const
{
    return tagPrefix() + "_" + std::to_string(id);
}

std::string Shape::str() const
{
    return "ID: " + std::to_string(id);
}

std::string Shape::toString(const Eigen::Vector3f& vector)
{
    static const Eigen::IOFormat iof(5, 0, " ", " ", "", "", "(", ")");
    std::stringstream ss;
    ss << vector.format(iof);
    return ss.str();
}

std::string Shape::toString(const Eigen::Quaternionf& quat)
{
    std::stringstream ss;
    ss << "(" << quat.w() << " | " << " " << quat.x() << " " << quat.y() << " " << quat.z() << ")";
    return ss.str();
}

TriMesh Shape::getTriMesh() const
{
    TriMesh mesh = getTriMeshLocal();
    Eigen::Affine3f transform = Eigen::Translation3f(getPosition()) * getOrientation();
    Eigen::Matrix3f normalTransform = transform.linear().inverse().transpose();

    for (std::size_t i = 0; i < mesh.getVertices().size(); ++i)
    {
        mesh.getVertex(i) = transform * mesh.getVertex(i);
    }

    for (std::size_t i = 0; i < mesh.getNormals().size(); ++i)
    {
        mesh.getNormal(i) = (normalTransform * mesh.getNormal(i)).normalized();
    }

    return mesh;
}

Eigen::Matrix<float, 3, 2> Shape::getAABBLocal() const
{
    return getTriMeshLocal().getAABB();
}

Eigen::Matrix<float, 3, 2> Shape::getAABB() const
{
    return getTriMesh().getAABB();
}

Sphere Shape::getBoundingSphereLocal() const
{
    return Sphere({0, 0, 0}, getBoundingSphereRadius(), id);
}

Sphere Shape::getBoundingSphere() const
{
    return Sphere(getPosition(), getBoundingSphereRadius(), id);
}


bool ShapeList::containsShapeID(ShapeID id) const
{
    return findShapeByID(id) != nullptr;
}

Shape* ShapeList::findShapeByID(ShapeID id)
{
    for (auto && shape : *this)
    {
        if (shape->getID() == id)
        {
            return shape.get();
        }
    }
    return nullptr;
}

const Shape* ShapeList::findShapeByID(ShapeID id) const
{
    return const_cast<ShapeList*>(this)->findShapeByID(id);
}

namespace semrel
{
    std::ostream& operator <<(std::ostream& os, const ShapeID& id)
    {
        os << long(id);
        return os;
    }

    std::ostream& operator <<(std::ostream& os, const Shape& s)
    {
        return os << s.str();
    }

    std::ostream& operator <<(std::ostream& os, const ShapeList& shapeList)
    {
        os << "ShapeList [ ";
        for (auto && shape : shapeList)
        {
            os << shape->tag() << " ";
        }
        os << "]";
        return os;
    }
}
