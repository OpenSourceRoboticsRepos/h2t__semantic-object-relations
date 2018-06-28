#include "Shape.h"


using namespace semrel;


Shape::Shape() 
{
}

Shape::Shape(ShapeID id) : id(id)
{
}

Shape::~Shape()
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

std::string Shape::tag() const
{
    std::stringstream ss;
    ss << name().substr(0, 3) << "_" << id;
    return ss.str();
}

std::string Shape::str() const
{
    std::stringstream ss;
    ss << *this;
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


namespace semrel
{
    std::ostream& operator <<(std::ostream& os, const ShapeID& id)
    {
        os << long(id);
        return os;
    }
    
    std::ostream& operator <<(std::ostream& os, const Shape& s)
    {
        os << "ID: " << s.id;
        return os;
    }
}
