#pragma once

#include <Eigen/Eigen>

namespace semrel {

    /**
     * @brief A triangle mesh.
     * 
     * A triangle mesh consists of a number of triangles, each of which is comprised of
     * three vertices and corresponding normals.
     * A TriMesh instance holds separate containers (std::vector) for all occuring vertices 
     * and normals. Each triangle stores the indices of its vertices and normals w.r.t. the 
     * corresponding containers.
     */
    class TriMesh
    {
    public:
        
        /// A single triangle with 3 vertex indices and 3 normal indices.
        class Triangle
        {
        public:
            /// Initialize to zero.
            Triangle();
            /// Initialize with vertex indices, set normal indices to zero.
            Triangle(int v0, int v1, int v2);
            /// Full initialization constructor.
            Triangle(int v0, int v1, int v2, int n0, int n1, int n2);
            /// Initialize with one normal index for all vertices.
            Triangle(int v0, int v1, int v2, int n);
            
            /// Vertex indices (indices into the vertex container)
            int v0, v1, v2; 
            /// Normal indices (indices into the normal container)
            int n0, n1, n2;
        };
          
        
    public:
        
        /// Initializes an empty TriMesh.
        TriMesh();
        
        /// Add a vertex to the vertex container.
        void addVertex(const Eigen::Vector3f& vertex);
        /// Add a normal to the normal container.
        void addNormal(const Eigen::Vector3f& normal);
        
        /// Add a triangle.
        void addTriangle(const Triangle& triangle);
        /// Add a triangle with the given vertex and normal indices.
        void addTriangle(int v0, int v1, int v2, int n0, int n1, int n2);
        /// Add a triangle with the given vertex indices and a single normal.
        void addTriangle(int v0, int v1, int v2, int n);
        /// Add a triangle with the given vertex indices and no normals.
        void addTriangle(int v0, int v1, int v2);
        
        
        /// Returns a reference to the vertex at given index.
        Eigen::Vector3f& getVertex(int index);
        /// Returns a the vertex at given index.
        const Eigen::Vector3f& getVertex(int index) const;
        
        /// Returns a reference to the normal at given index.
        Eigen::Vector3f& getNormal(int index);
        /// Returns a the normal at given index.
        const Eigen::Vector3f& getNormal(int index) const;
        
        /// Returns the vertex vector.
        std::vector<Eigen::Vector3f>& getVertices();
        /// Returns the vertex vector (const).
        const std::vector<Eigen::Vector3f>& getVertices() const;
        
        /// Returns the normal vector.
        std::vector<Eigen::Vector3f>& getNormals();
        /// Returns the normal vector (const).
        const std::vector<Eigen::Vector3f>& getNormals() const;
        
        /// Returns the triangles.
        std::vector<Triangle>& getTriangles();
        /// Returns the triangles (const).
        const std::vector<Triangle>& getTriangles() const;
        
        
        /// Writes a human readable string representation of this TriMesh to os.        
        friend std::ostream& operator<<(std::ostream& os, const TriMesh& m);
        /// Returns a human readable string representation of this TriMesh.
        std::string str() const;
        
    private:
        
        /// The vertex container.
        std::vector<Eigen::Vector3f> vertices;
        /// The normal container.
        std::vector<Eigen::Vector3f> normals;
        /// The triangles.
        std::vector<Triangle> triangles;
        
    };

}

