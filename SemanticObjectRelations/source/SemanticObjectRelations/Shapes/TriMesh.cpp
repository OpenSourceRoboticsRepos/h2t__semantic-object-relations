#include "TriMesh.h"

using namespace semrel;


TriMesh::TriMesh()
{
    
}

void TriMesh::addVertex(const Eigen::Vector3f& vertex)
{
    vertices.push_back(vertex);
}

void TriMesh::addNormal(const Eigen::Vector3f& normal)
{
    vertices.push_back(normal);
}

void TriMesh::addTriangle(const TriMesh::Triangle& triangle)
{
    triangles.push_back(triangle);
}

void TriMesh::addTriangle(int v0, int v1, int v2, int n0, int n1, int n2)
{
    triangles.push_back(Triangle(v0, v1, v2, n0, n1, n2));
}

void TriMesh::addTriangle(int v0, int v1, int v2, int n)
{
    triangles.push_back(Triangle(v0, v1, v2, n));
}

void TriMesh::addTriangle(int v0, int v1, int v2)
{
    triangles.push_back(Triangle(v0, v1, v2));
}

Eigen::Vector3f&TriMesh::getVertex(int index)
{
    return vertices[index];
}

const Eigen::Vector3f&TriMesh::getVertex(int index) const
{
    return vertices[index];
}

Eigen::Vector3f&TriMesh::getNormal(int index)
{
    return normals[index];
}

const Eigen::Vector3f&TriMesh::getNormal(int index) const
{
    return normals[index];
}

std::vector<Eigen::Vector3f>& TriMesh::getVertices()
{
    return vertices;
}

const std::vector<Eigen::Vector3f>& TriMesh::getVertices() const
{
    return vertices;
}

std::vector<Eigen::Vector3f>& TriMesh::getNormals()
{
    return normals;
}

const std::vector<Eigen::Vector3f>& TriMesh::getNormals() const
{
    return normals;
}

std::vector<TriMesh::Triangle>& TriMesh::getTriangles()
{
    return triangles;
}

const std::vector<TriMesh::Triangle>& TriMesh::getTriangles() const
{
    return triangles;
}

std::string TriMesh::str() const
{
    std::stringstream ss;
    ss << *this;
    return ss.str();
}

TriMesh::Triangle::Triangle() : Triangle(0, 0, 0, 0)
{
}

TriMesh::Triangle::Triangle(int v0, int v1, int v2) : Triangle(v0, v1, v2, 0)
{
}

TriMesh::Triangle::Triangle(int v0, int v1, int v2, int n0, int n1, int n2) :
    v0(v0), v1(v1), v2(v2), n0(n0), n1(n1), n2(n2)
{
}

TriMesh::Triangle::Triangle(int v0, int v1, int v2, int n) :
    v0(v0), v1(v1), v2(2), n0(n), n1(n), n2(n)
{
}


namespace semrel
{
    std::ostream& operator<<(std::ostream& os, const TriMesh& m)
    {
        os << "TriMesh (" << m.getTriangles().size() << " triangles, "
           << m.getVertices().size() << " vertices"
           << ")";
        return os;
    }
}

