#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>

namespace semrel
{

/**
 * @brief RGBA color (with color values in [0, 1]).
 */
struct DrawColor
{
    DrawColor();
    DrawColor(float r, float g, float b, float a = 1) : r(r), g(g), b(b), a(a) {}

    float r = 0;
    float g = 0;
    float b = 0;
    float a = 1;
};


struct VisuID
{
    std::string layer;
    std::string id;
};


/**
 * @brief The VisualizerInterface class
 */
class VisualizerInterface
{
    
public:
    
    static VisualizerInterface& get();
    static void setImplementation(std::shared_ptr<VisualizerInterface> implementation);
    
    
public:
    
    /// Constructor.
    VisualizerInterface();
    /// Virtual destructor.
    virtual ~VisualizerInterface();

    /// Short sleep (e.g. 50 ms) for "life visualization".
    virtual void shortSleep();
    /// Long sleep (e.g. 500 ms) for "life visualization".
    virtual void longSleep();

    /// Clear all visualizations on all layers.
    virtual void clearAll();
    /// Clear all visualizations on the given layer.
    virtual void clearLayer(const std::string& layer);

    
    // GEOMETRIC PRIMITIVES
    
    /// Draw a line.
    virtual void drawLine(VisuID id, const Eigen::Vector3f& start, const Eigen::Vector3f& end, float lineWidth, DrawColor color);
    /// Draw an arrow.
    virtual void drawArrow(VisuID id, const Eigen::Vector3f& origin, const Eigen::Vector3f& direction, float length, float width, DrawColor color);
    
    /// Draw a box (cuboid).
    virtual void drawBox(VisuID id, const Box& box, DrawColor color);
    /// Draw a cylinder.
    virtual void drawCylinder(VisuID id, const Cylinder& cylinder, DrawColor color);
    /// Draw a sphere.
    virtual void drawSphere(VisuID id, const Sphere& sphere, DrawColor color);
    
    /// Draw a polygon (color filled, if possible).
    virtual void drawPolygon(VisuID id, const std::vector<Eigen::Vector3f>& polygonPoints,
                             float lineWidth, DrawColor colorInner, DrawColor colorBorder);
    /// Draw a triangle mesh.
    virtual void drawTriMesh(VisuID id, const TriMesh& mesh, DrawColor color);
    
    
    // TEXT
    
    /// Draw text.
    virtual void drawText(VisuID id, const std::string& text, const Eigen::Vector3f& position, float size, DrawColor color);


    // POINT CLOUD

    /// Draw a point cloud.
    virtual void drawPointCloud(VisuID id, const std::vector<Eigen::Vector3f>& cloud, DrawColor color);

    
private:
    
    /// The implementation.
    static std::shared_ptr<VisualizerInterface> implementation;
    
};


class Visualizer
{
    
public:
    
    Visualizer() {}
    virtual ~Visualizer() {}

    virtual void shortSleep() {}
    virtual void longSleep() {}

    virtual void clearAll() {}
    virtual void clearLayer() {}


    // SHAPES AND TEXT

    virtual void drawBox(const Box& box, DrawColor color = DrawColor(0., 0., 0.8, 0.5)) {}
    virtual void drawCylinder(const Cylinder& cylinder, DrawColor color = DrawColor(0., 0.8, 0., 0.5)) {}
    virtual void drawSphere(const Sphere& sphere, DrawColor color = DrawColor(0.8, 0., 0., 0.5)) {}
    virtual void drawMesh(const MeshShape& meshShape, DrawColor color = DrawColor(0.8, 0., 0., 0.5)) {}
    virtual void drawID(const Shape& shape) {}
    virtual void drawText(const std::string& visuName, const std::string& text, const Eigen::Vector3f& at, int size = 20) {}


    // POINT CLOUD

    virtual void drawPointCloud(const std::vector<Eigen::Vector3f>& cloud) {}


    // GEOMETRY

    virtual void drawLine(const ParametrizedLine3f& line, const Eigen::Vector3f& at, std::size_t i) {}
    virtual void drawLine(const ParametrizedLine3f& line, float minT, float maxT, std::size_t i) {}

    virtual void drawPlane(const Hyperplane3f& plane, const Eigen::Vector3f& at,
                           std::size_t i, float planeSize = 750., float normalLength = 400.) {}
    virtual void drawPlanes(const std::vector<Hyperplane3f>& planes, const Eigen::Vector3f& at) {}
    
};

using VisualizerInterfacePtr = std::unique_ptr<VisualizerInterface>;

}
